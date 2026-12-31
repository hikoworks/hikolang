#include "module_list.hpp"
#include "repository.hpp"
#include <algorithm>
#include <functional>
#include <map>
#include <unordered_map>

namespace hk {

void module_list::clear()
{
    _sources.clear();
#ifndef _NDEBUG
    _deduplicated = true;
    _marked_used = true;
#endif
}

void module_list::add(hk::source& source)
{
    if (to_bool(source.enabled())) {
        _sources.push_back(&source);
#ifndef _NDEBUG
        _deduplicated = false;
        _marked_used = false;
#endif
    }
}

source* module_list::find(fqname const& name) const
{
    assert(name.is_absolute());
    for (auto* source : _sources) {
        if (source->kind() == source::kind_type::module and source->module_name() == name) {
            return source;
        }
    }
    return nullptr;
}

void module_list::deduplicate()
{
    std::sort(_sources.begin(), _sources.end(), [](source const* a, source const* b) {
        if (a->kind() != b->kind()) {
            return a->kind() < b->kind();
        }
        if (a->kind() == source::kind_type::module and a->module_name() != b->module_name()) {
            return a->module_name() < b->module_name();
        }
        return a->path() < b->path();
    });

    auto anchors = std::map<fqname, source*>{};
    for (auto* source : _sources) {
        if (source->kind() != source::kind_type::module or not source->version()) {
            continue;
        }
        auto [it, inserted] = anchors.emplace(source->module_name(), source);
        if (not inserted) {
            auto* previous = it->second;
            if (&previous->repository() == &source->repository()) {
                if (previous->enabled() == logic::_ and source->enabled() == logic::T) {
                    it->second = source;
                } else if (previous->enabled() == source->enabled()) {
                    source->file_declaration().error("Duplicate module.", "Enable only one module with this name in the repository.");
                }
            } else if (previous->version() < source->version() or
                (previous->version() == source->version() and source->repository().path < previous->repository().path)) {
                it->second = source;
            }
        }
    }

    auto selected = std::map<fqname, source*>{};
    for (auto* source : _sources) {
        if (source->kind() != source::kind_type::module) {
            continue;
        }
        hk::source* anchor = nullptr;
        for (auto const& [name, candidate] : anchors) {
            if (is_child_of(source->module_name(), name) and
                (anchor == nullptr or name.string().size() > anchor->module_name().string().size())) {
                anchor = candidate;
            }
        }
        if (anchor != nullptr and
            (&anchor->repository() != &source->repository() or (source->version() and source != anchor))) {
            continue;
        }
        auto [it, inserted] = selected.emplace(source->module_name(), source);
        if (not inserted) {
            auto* previous = it->second;
            if (previous->enabled() == logic::_ and source->enabled() == logic::T) {
                it->second = source;
            } else if (previous->enabled() == source->enabled()) {
                source->file_declaration().error("Duplicate module.", "Enable only one module with this name in the repository.");
            }
        }
    }
    std::erase_if(_sources, [&](source* source) {
        if (source->kind() != source::kind_type::module) {
            return false;
        }
        auto it = selected.find(source->module_name());
        return it == selected.end() or it->second != source;
    });
#ifndef _NDEBUG
    _deduplicated = true;
#endif
}

bool module_list::compilation_order(std::vector<source*> const& roots, std::vector<source*>& order)
{
    for (auto* source : _sources) {
        source->set_used(false);
    }
    order.clear();
    auto state = std::unordered_map<source*, int>{};
    auto graph = std::unordered_map<source*, std::vector<source*>>{};
    auto failed = false;
    std::function<void(source*)> visit = [&](source* current) {
        if (state[current] == 2) {
            return;
        }
        state[current] = 1;
        current->set_used(true);
        if (current->kind() == source::kind_type::module and
            not std::ranges::any_of(_sources, [&](source* candidate) {
                return candidate->kind() == source::kind_type::module and candidate->version() and
                    &candidate->repository() == &current->repository() and
                    is_child_of(current->module_name(), candidate->module_name());
            })) {
            current->file_declaration().error("Missing anchor module.", "Declare a package for this module.");
            failed = true;
        }
        auto dependencies = std::vector<source*>{};
        for (auto* import : current->imported_modules()) {
            auto name = import->name;
            source* target = nullptr;
            if (name.is_relative() and current->kind() == source::kind_type::module) {
                auto local = name.lexically_absolute(current->module_name());
                if (local.is_absolute()) {
                    target = find(local);
                }
            }
            if (target == nullptr) {
                auto absolute = name.lexically_absolute(fqname{"."});
                if (absolute.is_absolute()) {
                    target = find(absolute);
                }
            }
            if (target == nullptr) {
                import->error("Imported module was not found.", "Check the module name and ensure the module is available in the project.");
                failed = true;
                continue;
            }
            dependencies.push_back(target);
            if (target->version() and
                (current->kind() != source::kind_type::module or not is_child_of(current->module_name(), target->module_name()))) {
                for (auto* candidate : _sources) {
                    if (candidate->kind() == source::kind_type::module and candidate != target and
                        is_child_of(candidate->module_name(), target->module_name())) {
                        dependencies.push_back(candidate);
                    }
                }
            }
        }
        std::sort(dependencies.begin(), dependencies.end(), [](source const* a, source const* b) {
            return a->module_name() < b->module_name();
        });
        dependencies.erase(std::unique(dependencies.begin(), dependencies.end()), dependencies.end());
        graph.emplace(current, dependencies);
        for (auto* dependency : dependencies) {
            if (state[dependency] == 1) {
                current->file_declaration().error("Cyclic module dependency.", "Remove the cycle between module imports.");
                failed = true;
            } else {
                visit(dependency);
            }
        }
        state[current] = 2;
    };
    auto sorted_roots = roots;
    std::sort(sorted_roots.begin(), sorted_roots.end(), [](source const* a, source const* b) {
        return a->name() != b->name() ? a->name() < b->name() : a->path() < b->path();
    });
    for (auto* root : sorted_roots) {
        if (state[root] == 0) {
            visit(root);
        }
    }
    if (failed) {
        return false;
    }

    auto remaining = std::vector<source*>{};
    for (auto* source : _sources) {
        if (graph.contains(source)) {
            remaining.push_back(source);
        }
    }
    std::sort(remaining.begin(), remaining.end(), [](source const* a, source const* b) {
        if (a->kind() == source::kind_type::module and b->kind() != source::kind_type::module) {
            return true;
        }
        if (a->kind() != source::kind_type::module and b->kind() == source::kind_type::module) {
            return false;
        }
        return a->name() != b->name() ? a->name() < b->name() : a->path() < b->path();
    });
    auto completed = std::unordered_map<source*, bool>{};
    while (not remaining.empty()) {
        auto it = std::find_if(remaining.begin(), remaining.end(), [&](source* source) {
            return std::ranges::all_of(graph.at(source), [&](hk::source* dependency) { return completed.contains(dependency); });
        });
        assert(it != remaining.end());
        completed.emplace(*it, true);
        order.push_back(*it);
        remaining.erase(it);
    }
#ifndef _NDEBUG
    _marked_used = true;
#endif
    return not failed;
}

void module_list::mark_used(std::vector<source*> todo)
{
    auto order = std::vector<source*>{};
    static_cast<void>(compilation_order(todo, order));
}

} // namespace hk
