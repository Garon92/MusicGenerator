#pragma once
// How every genre behaves when it visits a piece of another one, see manners.inc.

namespace mg {

struct Habit { int chan = -1; char letter = 'b'; float weight = 0; };
struct Manner { const char* id; char theme, solo; bool sings, beat; Habit habit[3]; float lead, band, kit; };
const Manner& mannerOf(int genre);

}  // namespace mg
