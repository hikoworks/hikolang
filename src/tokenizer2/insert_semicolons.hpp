

#pragma once

#include <vector>
#include "token.hpp"

namespace hk2 {

/** Automatic semicolon insertion.
 *
 * This function replaces the line_feed tokens with semicolons where
 * appropriate.
 *
 * Expressions can only be continued across a line feed if it is grouped within
 * parentheses or brackets.
 *
 * Empty statements ';' are allowed, so semicolons will be inserted after '}'
 * tokens as well. Since the language has control-flow expressions that end in a
 * '}' and may be followed by an operator.
 *
 * Semicolons are not inserted when:
 *  - On the first token
 *  - When the line feed is preceded by:
 *    - An opening parenthesis '('
 *    - An opening bracket '['
 *    - An opening brace '{'
 *    - A comma ','
 *    - A semicolon ';'
 *    - A line feed token itself
 *  - When the top of the bracket stack is:
 *    - An opening parenthesis '('
 *    - An opening bracket '['
 *
 * @param tokens The vector of tokens to process.
 */
void tokenize_insert_semicolons(std::vector<token> &tokens);

}
