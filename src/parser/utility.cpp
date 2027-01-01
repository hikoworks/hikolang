
#include "utility.hpp"

namespace hk {

void consume_statement_after_error(token_iterator& it)
{
    while (true) {
        if (*it == '\0') {
            // If we reach the end of the input, we stop consuming.
            return;
        } else if (*it == ';') {
            // Consume the semicolon and stop.
            ++it;
            return;
        }
        ++it;
    }
}

}