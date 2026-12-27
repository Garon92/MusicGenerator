#include "idiom.h"

namespace mg {

// Keep the pattern and Roman numeral parser shared with the original book.
std::vector<Style> readIdioms(const char* text);

const std::vector<Style>& idioms() {
    static const char* const text =
#include "../data/idioms.inc"
        ;
    static const std::vector<Style> book = readIdioms(text);
    return book;
}

}  // namespace mg
