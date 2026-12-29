#include "idiom.h"

namespace mg {

// Keep the pattern and Roman numeral parser shared with the original book.
std::vector<Style> readIdioms(const char* text);

const std::vector<Style>& idioms() {
    static const char* const text =
#include "../data/idioms.inc"
#include "../data/beats-idioms.inc"
#include "../data/bands-idioms.inc"
#include "../data/world-idioms.inc"
#include "../data/songs-idioms.inc"
        ;
    static const std::vector<Style> book = readIdioms(text);
    return book;
}

// Cache the production choices alongside the score. Loading, the live
// composer and the offline renderer must resolve the same instruments.
const std::vector<Style>& genres() {
    static const std::vector<Style> book = [] {
        auto result = idioms();
        clubBook(result);
        electronicBook(result);
        songBook(result);
        bandBook(result);
        recitalBook(result);
        rootsBook(result);
        guitarBook(result);
        return result;
    }();
    return book;
}

// The same players with a new score. Recordings made before it keep the
// instruments, tempos and progressions of the book above.
const std::vector<Style>& scenes() {
    static const std::vector<Style> book = [] {
        auto result = genres();
        sceneBook(result);
        return result;
    }();
    return book;
}

}  // namespace mg
