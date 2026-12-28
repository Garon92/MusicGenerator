// Solo instrumentation is chosen in the same lottery used to preload
// the bank. Guests in a blend keep the original ensemble choices.
static bool islandPalette(const Style& source, Role r, auto&& add) {
    if (source.id == "dancehall") {
        switch (r) {
        case RLead:
            add("brass_stab", 4); add("vocal_cut", 3); add("organ_stab", 2);
            return true;
        case RComp:
            add("organ_stab", 4); add("gtr_funk", 2); add("synth_stab", 2);
            return true;
        case RArp:
            add("clav", 3); add("gtr_funk", 1); add("organ_stab", 1);
            return true;
        case RBass:
            add("bass_moog", 3); add("bass_sub", 3); add("bass_fm", 2);
            return true;
        default: break;
        }
    } else if (source.id == "reggaeton") {
        switch (r) {
        case RLead:
            add("vocal_cut", 4); add("saw_pluck", 3); add("gtr_nylon", 2);
            return true;
        case RComp:
            add("synth_stab", 4); add("organ_stab", 2); add("gtr_funk", 1);
            return true;
        case RArp:
            add("saw_pluck", 3); add("gtr_nylon", 2); add("clav", 1);
            return true;
        default: break;
        }
    }
    return false;
}
