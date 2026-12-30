
#include "insert_semicolons.hpp"

namespace hk {


void tokenize_insert_semicolons(std::vector<token> &tokens)
{
    std::vector<char> bracket_stack;
    auto suppress_semicolon = true;

    for (auto &current : tokens) {
        if (current == token::kind_type::deleted) {
            continue;

        } else if (current == '\0') {
            if (not bracket_stack.empty()) {
                if (bracket_stack.back() == '(') {
                    current.set_kind(token::kind_type::mismatched_closing_paren_error);
                    return;
                }
                if (bracket_stack.back() == '[') {
                    current.set_kind(token::kind_type::mismatched_closing_bracket_error);
                    return;
                }
                if (bracket_stack.back() == '{') {
                    current.set_kind(token::kind_type::mismatched_closing_brace_error);
                    return;
                }
            }
            if (suppress_semicolon) {
                continue;
            }
            current.set_kind(';');
            suppress_semicolon = true;
            continue;

        } else if (current == '\n') {
            // After semicolon insertion, there are no line feeds needed anymore.
            current.set_kind(token::kind_type::deleted);

            if (suppress_semicolon) {
                continue;
            }
            if (not bracket_stack.empty() and (bracket_stack.back() == '(' or bracket_stack.back() == '[')) {
                continue;
            }

            current.set_kind(';');
            suppress_semicolon = true;
            continue;

        } else if (current == ';' or current == ',') {
            suppress_semicolon = true;
            continue;

        } else if (current == '(') {
            bracket_stack.push_back('(');
            suppress_semicolon = true;
            continue;

        } else if (current == '[') {
            bracket_stack.push_back('[');
            suppress_semicolon = true;
            continue;

        } else if (current == '{') {
            bracket_stack.push_back('{');
            suppress_semicolon = true;
            continue;

        } else if (current == ')') {
            if (bracket_stack.empty() or bracket_stack.back() != '(') {
                current.set_kind(token::kind_type::mismatched_closing_paren_error);
                return;
            }
            bracket_stack.pop_back();

        } else if (current == ']') {
            if (bracket_stack.empty() or bracket_stack.back() != '[') {
                current.set_kind(token::kind_type::mismatched_closing_bracket_error);
                return;
            }
            bracket_stack.pop_back();

        } else if (current == '}') {
            if (bracket_stack.empty() or bracket_stack.back() != '{') {
                current.set_kind(token::kind_type::mismatched_closing_brace_error);
                return;
            }
            bracket_stack.pop_back();
            
        }

        suppress_semicolon = false;
    }
}

}
