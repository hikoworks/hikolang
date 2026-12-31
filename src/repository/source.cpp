
#include "source.hpp"
#include "repository.hpp"
#include "utility/read_file.hpp"
#include "parser/parse_top.hpp"
#include "parser/parse_context.hpp"
#include "tokenizer/tokenizer.hpp"
#include "ast/module_declaration_node.hpp"
#include "ast/program_declaration_node.hpp"
#include "ast/library_declaration_node.hpp"
#include <cassert>

namespace hk {

source::source(hk::repository &parent, std::filesystem::path path) :
    _parent(gsl::make_not_null(&parent)), _source_filename(std::move(path))
{
    assert(std::filesystem::canonical(this->path()) == this->path());
}

source::source(hk::repository &parent, fqname generating_module, size_t lineno) :
    _parent(gsl::make_not_null(&parent)), _source_filename(std::pair{std::move(generating_module), lineno})
{

}

[[nodiscard]] bool source::is_generated() const noexcept
{
    return not std::holds_alternative<std::filesystem::path>(_source_filename);
}

[[nodiscard]] source::kind_type source::kind() const noexcept
{
    switch (_name.index()) {
    case 0:
        return kind_type::unknown;
    case 1:
        return kind_type::module;
    case 2:
        return kind_type::program;
    case 3:
        return kind_type::library;
    default:
        std::unreachable();
    }
}

[[nodiscard]] std::filesystem::path const& source::path() const
{
    assert(std::holds_alternative<std::filesystem::path>(_source_filename));
    return std::get<std::filesystem::path>(_source_filename);
}

[[nodiscard]] ast::top_declaration_node& source::file_declaration() const
{
    return top().declaration();
}

[[nodiscard]] std::expected<bool, std::error_code> source::load()
{
    auto modified = false;

    if (is_generated()) {
        return modified;
    }

    // Loop until we read the file until the file hasn't changed on the disk.
    while (true) {
        auto ec = std::error_code{};
        auto const write_time = std::filesystem::last_write_time(path(), ec);
        if (ec) {
            return std::unexpected{ec};
        }

        if (write_time == _source_code_time) {
            // The file was loaded and it wasn't changed on disk.
            return modified;
        }

        _source_code.clear();
        _lines.reset();
        _errors.clear();
        modified = true;

        if (auto optional_text = read_file(path()); not optional_text) {
            return std::unexpected{std::make_error_code(std::errc::io_error)};

        } else {
            _source_code = std::move(optional_text).value();
            _source_code_time = write_time;
        }
    }
}

std::expected<bool, std::error_code> source::parse_prologue()
{
    if (auto optional_modified = load(); not optional_modified) {
        return std::unexpected{optional_modified.error()};
    } else if (not *optional_modified) {
        return false;
    }

    _prologue_ast = nullptr;
    _name = std::monostate{};
    _version = {};

    auto [tokens, lines] = hk::tokenizer(_source_code);
    _lines = std::move(lines);
    auto ctx = parse_context(_source_code, path(), this->lines(), _errors, _parent->warnings);
    ctx.operators = make_prologue_operator_table();
    ctx.print_diagnostics = _parent->print_diagnostics;
    auto it = tokens.cbegin();
    if (auto optional_ast = parse_top(it, ctx, true)) {
        _prologue_ast = std::move(optional_ast).value();
        _prologue_ast->fixup_top(this);
        auto& declaration = _prologue_ast->declaration();
        if (auto const* module = dynamic_cast<ast::module_declaration_node const*>(&declaration)) {
            _name.emplace<1>(module->name);
            _version = module->version;
        } else if (auto const* program = dynamic_cast<ast::program_declaration_node const*>(&declaration)) {
            _name.emplace<2>(program->filename_stem);
        } else if (auto const* library = dynamic_cast<ast::library_declaration_node const*>(&declaration)) {
            _name.emplace<3>(library->filename_stem);
        }
    } else if (optional_ast.has_failure()) {
        return std::unexpected{std::make_error_code(std::errc::invalid_argument)};
    } else {
        std::unreachable();
    }

    _ast = nullptr;
    return true;
}

std::expected<void, std::error_code> source::parse(operator_table& operators)
{
    auto [tokens, lines] = hk::tokenizer(_source_code);
    auto ctx = parse_context{_source_code, path(), lines, _errors, _parent->warnings};
    ctx.print_diagnostics = _parent->print_diagnostics;
    ctx.operators = operators;
    auto it = tokens.cbegin();
    auto result = parse_top(it, ctx, false);
    if (not result or ctx.has_errors()) {
        return std::unexpected{std::make_error_code(std::errc::invalid_argument)};
    }
    operators = std::move(ctx.operators);
    _ast = std::move(result).value();
    _ast->fixup_top(this);
    return {};
}

bool source::evaluate_build_guard(datum_namespace const& ctx)
{
    auto failed = false;

    if (_prologue_ast != nullptr) {
        if (auto r = _prologue_ast->evaluate_build_guard(ctx); not r) {
            failed = true;
        }
    }

    if (_ast != nullptr) {
        if (auto r = _ast->evaluate_build_guard(ctx); not r) {
            failed = true;
        }
    }
    
    return not failed;
}

[[nodiscard]] generator<ast::import_repository_declaration_node *> source::remote_repositories() const
{
    if (_prologue_ast == nullptr) {
        // The prologue failed to parse. 
        co_return;
    }

    for (auto &node : _prologue_ast->remote_repositories) {
        if (to_bool(node->enabled())) {
            co_yield node.get();
        }
    }
}

[[nodiscard]] generator<ast::import_module_declaration_node*> source::imported_modules() const
{
    if (_prologue_ast != nullptr) {
        for (auto& node : _prologue_ast->module_imports) {
            if (to_bool(node->enabled())) {
                co_yield node.get();
            }
        }
    }
}

[[nodiscard]] std::strong_ordering cmp_sources(source const& lhs, source const& rhs) noexcept
{
    if (auto r = lhs.source_filename().index() <=> rhs.source_filename().index(); r != std::strong_ordering::equal) {
        return r;
    } else if (lhs.source_filename().index() == 0) {
        return std::get<std::filesystem::path>(lhs.source_filename()) <=> std::get<std::filesystem::path>(rhs.source_filename());
    } else {
        return std::get<std::pair<fqname, size_t>>(lhs.source_filename()) <=> std::get<std::pair<fqname, size_t>>(rhs.source_filename());
    }
}

[[nodiscard]] std::partial_ordering cmp_names(source const& lhs, source const& rhs) noexcept
{
    if (lhs.name().index() == 0 or rhs.name().index() == 0) {
        return std::partial_ordering::unordered;
    } else if (auto _ = lhs.name().index() <=> rhs.name().index(); _ != std::strong_ordering::equal) {
        return _;
    } else {
        switch (lhs.name().index()) {
        case 0:
            std::unreachable();
        case 1:
            if (auto _ = std::get<1>(lhs.name()) <=> std::get<1>(rhs.name()); _ == std::strong_ordering::equal) {
                return lhs.repository().path <=> rhs.repository().path;
            } else {
                return _;
            }
        case 2:
            if (auto _ = std::get<2>(lhs.name()) <=> std::get<2>(rhs.name()); _ == std::strong_ordering::equal) {
                return lhs.repository().path <=> rhs.repository().path;
            } else {
                return _;
            }
        case 3:
            if (auto _ = std::get<3>(lhs.name()) <=> std::get<3>(rhs.name()); _ == std::strong_ordering::equal) {
                return lhs.repository().path <=> rhs.repository().path;
            } else {
                return _;
            }
        default:
            std::unreachable();
        }
    }
}

[[nodiscard]] std::strong_ordering cmp_versions(source const& lhs, source const& rhs) noexcept
{
    if (auto _ = lhs.kind() <=> rhs.kind(); _ != std::strong_ordering::equal) {
        return _;
    }

    if (auto _ = lhs.version() <=> rhs.version(); _ == std::strong_ordering::equal) {
        return lhs.repository().path <=> rhs.repository().path;
    } else {
        return _;
    }
}

[[nodiscard]] bool is_child_of(source const& child, source const& parent) noexcept
{
    return is_child_of(child.module_name(), parent.module_name());
}

} // namespace hk
