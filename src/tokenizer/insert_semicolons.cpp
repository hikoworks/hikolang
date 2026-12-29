
#include "insert_semicolons.hpp"

namespace hk {


void tokenize_insert_semicolons(std::vector<token> &tokens)
{
    std::vector<char> bracket_stack;
    auto suppress_semicolon = true;

    for (auto it = tokens.begin(); it != tokens.end(); ++it) {
        if (*it == token::kind_type::deleted) {
            continue;

        } else if (*it == '\0') {
            if (not bracket_stack.empty()) {
                if (bracket_stack.back() == '(') {
                    it->set_kind(token::kind_type::mismatched_closing_paren_error);
                    return;
                }
                if (bracket_stack.back() == '[') {
                    it->set_kind(token::kind_type::mismatched_closing_bracket_error);
                    return;
                }
                if (bracket_stack.back() == '{') {
                    it->set_kind(token::kind_type::mismatched_closing_brace_error);
                    return;
                }
            }
            if (suppress_semicolon) {
                continue;
            }
            it->set_kind(';');
            suppress_semicolon = true;
            continue;

        } else if (*it == '\n') {
            // After semicolon insertion, there are no line feeds needed anymore.
            it->set_kind(token::kind_type::deleted);

            if (suppress_semicolon) {
                continue;
            }
            if (not bracket_stack.empty() and (bracket_stack.back() == '(' or bracket_stack.back() == '[')) {
                continue;
            }

            it->set_kind(';');
            suppress_semicolon = true;
            continue;

        } else if (*it == ';') {
            suppress_semicolon = true;
            continue;

        } else if (*it == ',') {
            suppress_semicolon = true;
            continue;

        } else if (*it == '(') {
            bracket_stack.push_back('(');
            suppress_semicolon = true;
            continue;

        } else if (*it == '[') {
            bracket_stack.push_back('[');
            suppress_semicolon = true;
            continue;

        } else if (*it == '{') {
            bracket_stack.push_back('{');
            suppress_semicolon = true;
            continue;

        } else if (*it == ')') {
            if (bracket_stack.empty() or bracket_stack.back() != '(') {
                it->set_kind(token::kind_type::mismatched_closing_paren_error);
                return;
            }
            bracket_stack.pop_back();

        } else if (*it == ']') {
            if (bracket_stack.empty() or bracket_stack.back() != '[') {
                it->set_kind(token::kind_type::mismatched_closing_bracket_error);
                return;
            }
            bracket_stack.pop_back();

        } else if (*it == '}') {
            if (bracket_stack.empty() or bracket_stack.back() != '{') {
                it->set_kind(token::kind_type::mismatched_closing_brace_error);
                return;
            }
            bracket_stack.pop_back();
            
        }

        suppress_semicolon = false;
    }
}

}
