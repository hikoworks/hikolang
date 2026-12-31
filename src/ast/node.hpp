
#pragma once

#include "utility/generator.hpp"
#include "utility/datum_namespace.hpp"
#include <string>
#include <memory>
#include <variant>
#include <cassert>
#include <format>
#include <optional>

namespace hk {
class source;
}

namespace hk::ast {

class node {
public:
    /** The location in the file where the first character of a node is located.
     */
    char const* first = nullptr;

    /** One position after the location of the last character of the node.
     */
    char const* last = nullptr;

    /** Description of the node.
     */
    std::string description = {};

    virtual ~node() = default;

    constexpr node(char const* first, char const* last = nullptr) noexcept :
        first(first), last(last)
    {
    }

    [[nodiscard]] node& parent() const noexcept
    {
        assert(_parent != nullptr);
        return *_parent;
    }

    node& set_parent(node &parent) noexcept
    {
        _parent = &parent;
        return *this;
    }

    [[nodiscard]] node& top() const noexcept
    {
        return _parent ? _parent->top() : *const_cast<node *>(this);
    }

    [[nodiscard]] virtual hk::source& source() const
    {
        return top().source();
    }

    // Both methods record a diagnostic even when their return value is ignored.
    // NOLINTNEXTLINE(modernize-use-nodiscard)
    std::nullopt_t error(std::string message, std::string explanation, std::string debug_information = {}) const;
    // NOLINTNEXTLINE(modernize-use-nodiscard)
    bool warning(std::string warning_keyword, std::string message, std::string explanation, std::string debug_information = {}) const;

    [[nodiscard]] virtual generator<node *> children() const
    {
        co_return;
    }

    /** A pretty printed representation of this node and its descendants.
     *
     * Each node is on its own line, children are indented by two spaces.
     *
     * @return The tree, each line terminated by a newline.
     * @note Meant for debugging and testing.
     */
    [[nodiscard]] std::string repr() const;

    /** The single line describing this node, without its children.
     *
     * @return The type of the node followed by its attributes.
     */
    [[nodiscard]] virtual std::string repr_header() const = 0;

    /** The children in the order that they are shown by repr().
     */
    [[nodiscard]] virtual generator<node *> repr_children() const
    {
        return children();
    }

    /** Evaluate conditional compilation expressions.
     * 
     * @param ctx The namespace used by the compilation expressions.
     */
    virtual bool evaluate_build_guard(datum_namespace const& ctx);

    virtual char const *fixup(node *parent)
    {
        char const *child_last = nullptr;

        for (auto &node : children()) {
            assert(node != nullptr);
            if (auto p = node->fixup(this)) {
                child_last = p;
            }
        }

        _parent = parent;
        if (last == nullptr) {
            last = child_last;
        }
        return last;
    }

protected:
    node *_parent = nullptr;

private:
    void append_repr(std::string& out, std::size_t depth) const;
};

using node_ptr = std::unique_ptr<node>;

} // namespace hk::ast
