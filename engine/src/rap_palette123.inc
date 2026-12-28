// Separate the pitched sample from the foreground answers. A sustained
// string cut and a piano hit can share the same syncopated voicing.
static bool rapPalette(const Style& source, Role r, auto&& add) {
    const auto& id=source.id;
    if (id=="gangsterrap") {
        if (r==RComp) { add("strings",5); add("wurli",2); }
        else if (r==RStab) { add("brass_synth",5); add("strings_spic",1); }
        else if (r==RPad) add("pad_dark",1);
        else if (r==RLead) { add("piano",3); add("strings_spic",2); add("lead_saw",1); }
        else return false;
    } else if (id=="rap") {
        if (r==RComp) { add("piano_bright",4); add("strings",4); }
        else if (r==RLead) { add("lead_square",2); add("strings_pizz",3); add("piano_bright",2); }
        else return false;
    } else if (id=="modernhiphop") {
        if (r==RComp) { add("rhodes_dark",4); add("piano_soft",1); }
        else if (r==RArp) add("pluck_soft",1);
        else if (r==RPad) add("pad_dark",1);
        else if (r==RLead) { add("gtr_clean",5); add("piano_soft",2); add("lead_soft",1); }
        else return false;
    } else if (id=="poprap") {
        if (r==RComp) { add("rhodes",6); add("piano_bright",1); }
        else if (r==RLead) { add("gtr_clean",5); add("piano_bright",2); add("lead_soft",2); }
        else if (r==RArp) { add("gtr_clean",2); add("pluck_soft",2); }
        else return false;
    } else return false;
    return true;
}
