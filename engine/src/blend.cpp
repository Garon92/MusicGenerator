// Mixing of styles: which style lends which part, what the numbers become, which instruments play.
#include "compose.h"
#include "singers.h"

namespace mg {

const std::vector<const char*>& familyNames() {
    static const std::vector<const char*> n = {"piano", "keys", "organ", "guitar", "bass", "strings", "brass", "sax", "wind", "mallet", "folk", "synth", "voice", "drums", "perc"};
    return n;
}
static uint32_t familyBit(const Patch& p) {
    auto& n = familyNames();
    for (size_t i = 0; i < n.size(); i++) if (std::string_view(n[i]) == p.fam) return 1u << i;
    return 0;
}

struct MoodShape { float valence, energy, reverb, bright, tempo, density; const char* love; };
static const MoodShape kMoods[MoodCount] = {
    {0.90f, 0.06f, 0.00f, 0.10f, 1.03f, 0.04f, "piano_bright marimba glock flute gtr_steel brass_stab clarinet steelpan pluck_soft"},
    {0.72f, -0.06f, 0.05f, -0.05f, 0.97f, 0.00f, "rhodes strings gtr_nylon sax_tenor cello organ_soft bass_upright pad_warm voice_ooh"},
    {0.28f, -0.10f, 0.10f, -0.08f, 0.95f, -0.05f, "piano piano_soft cello violin strings oboe rhodes_dark harp"},
    {0.08f, 0.02f, 0.10f, -0.12f, 0.97f, 0.00f, "pad_dark choir contrabass bass_reese gtr_dist strings_low horns synth_stab trumpet_mute"},
    {0.60f, -0.12f, 0.28f, -0.02f, 0.96f, -0.04f, "pad_glass fm_bell harp glock choir pluck_soft kalimba flute lead_soft voice_ooh vibes"},
    {0.40f, 0.18f, 0.20f, 0.08f, 1.02f, 0.12f, "horns brass strings strings_spic choir supersaw timpani trumpet pad_saw"},
    {0.62f, -0.25f, 0.18f, -0.10f, 0.90f, -0.15f, "piano_soft gtr_nylon pad_warm flute harp rhodes_dark strings vibes kalimba"},
    {0.15f, 0.10f, 0.05f, 0.04f, 1.03f, 0.04f, "strings_spic bass_acid synth_stab piano bass_saw arp_saw violin gtr_crunch"}};

static float fold(float r) { return r > 1.42f ? 0.5f : (r < 0.70f ? 2.f : 1.f); }

bool supportsBandPart(const Style& style, BandPart part) {
    if (part < 0 || part >= BandCount) return false;
    for (int r = 0; r < RoleCount; r++) if (roleBand[r] == part && style.has((Role)r)) return true;
    return false;
}

static void legacyMix(Spec& o, const std::vector<float>& w, float sum, const std::vector<float>& rate, uint64_t seed) {
    auto& st = styles();
    // Every part goes to one style. The heavier a style, the more parts; each gets the ones it is known by first.
    static const float weight[RoleCount] = {1.0f, 0.8f, 0.8f, 0.55f, 1.2f, 1.2f, 0.6f, 0.6f, 0.6f, 1.2f, 0.4f, 0.2f, 1.1f, 0.4f};
    std::vector<float> left(w.size(), 0.f);
    float all = 0;
    for (float x : weight) all += x;
    for (size_t i = 0; i < w.size(); i++) left[i] = w[i] / sum * all;
    bool done[RoleCount]{};
    for (int& x : o.src) x = -1;
    for (int k = 0; k < RoleCount; k++) {
        float best = -1;
        int br = -1, bs = -1;
        for (int r = 0; r < RoleCount; r++) {
            if (done[r]) continue;
            for (size_t i = 0; i < w.size(); i++) {
                if (w[i] <= 0) continue;
                Rng luck(combine(combine(seed, (uint64_t)r * 131), i * 7 + 5));
                bool has = st[i].has((Role)r);
                float sig = has ? 0.15f + st[i].sig[r] : 0.22f;
                float pay = clampf(left[i] / weight[r], 0.02f, 1.1f);
                float score = sig * pay * (0.75f + 0.5f * luck.f());
                if (r == RSnare && done[RKick] && o.src[RKick] == (int)i) score *= 1.25f;
                if (r == RHats && done[RKick] && o.src[RKick] == (int)i) score *= 1.1f;
                if (score > best) best = score, br = r, bs = (int)i;
            }
        }
        if (br < 0) break;
        done[br] = true;
        left[(size_t)bs] -= weight[br];
        o.src[br] = st[(size_t)bs].has((Role)br) ? bs : -1;
        o.stretch[br] = rate[(size_t)bs];
    }
    // Dance floors need a kick, everything needs harmony.
    if (o.src[RKick] < 0 && o.traits[Dance] > 0.45f) for (size_t i = 0; i < w.size(); i++) if (w[i] > 0 && st[i].has(RKick) && (o.src[RKick] < 0 || w[i] > w[(size_t)o.src[RKick]])) { o.src[RKick] = (int)i; o.stretch[RKick] = rate[i]; }
    if (o.src[RComp] < 0 && o.src[RPad] < 0 && o.src[RArp] < 0) for (int r : {RComp, RPad}) for (size_t i = 0; i < w.size(); i++) if (w[i] > 0 && st[i].has((Role)r)) { o.src[r] = (int)i; o.stretch[r] = rate[i]; }
}

// Treat a style as a player with a vocabulary. Select the rhythm section,
// tune and accompaniment before considering any extra colour. Changing the
// seed changes their parts and timbres, never which players know the tune.
static void arrangeMix(Spec& o, const std::vector<float>& w, float sum, const std::vector<float>& rate) {
    auto& st = styles();
    std::vector<int> active;
    for (size_t i = 0; i < w.size(); ++i) if (w[i] > 0) active.push_back((int)i);
    auto assign = [&](Role r, int i) {
        o.src[r] = i >= 0 && st[i].has(r) ? i : -1;
        // The rhythm section can play half/double time. Chord patterns
        // still follow the written bar (a lone offbeat must not vanish).
        o.stretch[r] = i >= 0 && roleBand[r] != BandBacking ? rate[i] : 1.f;
    };
    for (int r = 0; r < RoleCount; ++r) assign((Role)r, -1);
    if (active.empty()) return;
    o.blend = active.size() > 1;
    const int piano = styleIndex("piano"), pop = styleIndex("pop");
    o.pianoShare = w[piano] / sum;
    o.pianoPop = active.size() == 2 && w[piano] > 0 && w[pop] > 0;
    if (!o.blend || o.pianoPop) {
        const int song = o.pianoPop ? pop : o.lead;
        for (int r = 0; r < RoleCount; ++r) assign((Role)r, song);
        if (o.pianoShare > 0) {
            // Pop supplies the song. Let the pianist play it alone, or
            // with a rhythm section as the pop share takes the foreground.
            assign(RLead, piano);
            assign(RComp, piano);
            for (Role r : {RComp2, RPad, RArp, RStab, RPerc}) assign(r, -1);
            if (o.pianoShare >= 0.5f)
                for (Role r : {RKick, RSnare, RHats, RBass}) assign(r, -1);
            o.rise = o.crash = 0;
            o.mix[MSide] = 0;
            o.mix[MDly] *= 0.2f;
        }
        return;
    }

    // Give each substantial contributor a job before doubling up.
    // Ignore traces left over from a fading style during live edits.
    auto absent = [&](int i) {
        return w[i] >= w[o.lead] * 0.15f && std::find(o.src, o.src + RoleCount, i) == o.src + RoleCount;
    };
    auto best = [&](int jobs, auto score) {
        bool reserve = jobs && std::count_if(active.begin(), active.end(), absent) >= jobs;
        int winner = -1;
        float high = 0;
        for (int i : active) {
            float s = score(i) * std::sqrt(w[i] / sum);
            if (reserve && !absent(i)) s *= 0.05f;
            if (s > high) winner = i, high = s;
        }
        return winner;
    };
    // A single kit, including its ghost notes, accents and fills.
    int kit = best(5, [&](int i) {
        auto& s = st[i];
        if (s.grooves.empty()) return 0.f;
        return s.sig[RKick] + s.sig[RSnare] + s.sig[RHats];
    });
    for (Role r : {RKick, RSnare, RHats}) assign(r, kit);
    int bass = best(4, [&](int i) {
        return st[i].has(RBass) ? st[i].sig[RBass] * (i == kit ? 1.32f : 1.f) : 0.f;
    });
    assign(RBass, bass);
    // Favour a complementary voice once the groove is accounted for.
    int lead = best(3, [&](int i) {
        return st[i].sig[RLead] * (i == kit || i == bass ? 0.7f : 1.f);
    });
    assign(RLead, lead);
    int comp = best(2, [&](int i) {
        float taken = (i == kit ? 0.4f : 0.f) + (i == bass ? 0.35f : 0.f) + (i == lead ? 0.8f : 0.f);
        return st[i].sig[RComp] / (1.f + taken);
    });
    if (active.size() == 2) {
        for (int i : active) if (i != lead && i != kit && i != bass) comp = i;
    }
    assign(RComp, comp);
    // The changes and section lengths must agree (e.g. twelve-bar blues).
    int song = best(1, [&](int i) {
        return (st[i].sig[RHarm] + st[i].sig[RForm]) * (i == lead ? 1.1f : 1.f);
    });
    assign(RForm, song);
    assign(RHarm, song);

    // Keep characteristic parts such as a clave or trance ostinato.
    // Generic additional layers belong to the existing accompanist.
    for (Role r : {RPerc, RComp2, RPad, RArp, RStab, RTex}) {
        int owner = r == RPerc ? kit : comp;
        int source = best(0, [&](int i) {
            auto& s = st[i];
            if (i == piano || !s.has(r)) return 0.f;
            if (i != owner && s.sig[r] < 0.7f && r != RTex) return 0.f;
            return s.sig[r] * (i != kit && i != bass && i != lead && i != comp ? 1.5f : 1.f);
        });
        assign(r, source);
    }
    // A guest drummer in a mostly drumless style sits behind the tune.
    float pulse = 0;
    for (int i : active) if (!st[i].grooves.empty()) pulse += w[i] / sum;
    if (kit >= 0) {
        o.mix[MKick] *= std::sqrt(std::max(0.01f, pulse));
        o.crash *= pulse;
    }
}

Spec Composer::preview(const Settings& s, int version) {
    std::vector<float> w(styles().size(), 0.f);
    for (auto& [i, x] : s.styles) if (i >= 0 && i < (int)w.size()) w[(size_t)i] += x;
    if (version >= GuestGeneration && std::all_of(std::begin(s.band), std::end(s.band), [](int i) { return i < 0; })) {
        // Whoever leads most often speaks for the mix.
        const auto best = std::max_element(w.begin(), w.end());
        if (best != w.end() && *best > 0) { const auto lead = best - w.begin(); std::fill(w.begin(), w.end(), 0.f); w[(size_t)lead] = 1; }
    }
    return resolve(s, w, 1, version, true);
}

// The adventure cue uses longer instrumental answers at a lower tempo.
// When it lends a part, keep the original short arcade articulation and
// pace. The shared arranger plays the guest part continuously.
static const Style& ensemblePart(const Style& player, bool blend) {
    if (blend && player.id == "videogamemusic") return idioms()[styleIndex(player.id)];
    return player;
}

Spec Composer::resolve(const Settings& s, const std::vector<float>& w, uint64_t seed, int generation, bool plain) {
    auto& st = generation >= SceneGeneration ? mg::scenes() : generation >= GenreGeneration ? genres() :
               generation >= StyleGeneration ? idioms() : styles();
    Spec o;
    o.currentBook = generation >= StyleGeneration;
    o.produced = generation >= GenreGeneration;
    o.scenes = generation >= SceneGeneration;
    o.bold = generation >= LineUpGeneration;
    float sum = 0;
    for (size_t i = 0; i < w.size(); i++) { sum += w[i]; if (w[i] > w[(size_t)o.lead]) o.lead = (int)i; }
    if (sum <= 0) sum = 1;
    const bool multiple = o.produced && !w.empty() && w[o.lead] < sum;
    auto player = [&](size_t i) -> const Style& { return ensemblePart(st[i], multiple); };
    auto avg = [&](auto f) { float a = 0; for (size_t i = 0; i < w.size(); i++) if (w[i] > 0) a += w[i] / sum * f(player(i)); return a; };
    for (int t = 0; t < TraitCount; t++) o.traits[t] = avg([&](const Style& x) { return x.traits[t]; });
    for (int m = 0; m < MixCount; m++) o.mix[m] = avg([&](const Style& x) { return x.mix[m]; });
    o.s8 = avg([](const Style& x) { return x.s8; });
    o.s16 = avg([](const Style& x) { return x.s16; });
    o.hum = avg([](const Style& x) { return x.hum; });
    o.lay = avg([](const Style& x) { return x.lay; });
    o.crash = avg([](const Style& x) { return x.crash; });
    o.rise = avg([](const Style& x) { return x.rise; });
    o.vinyl = avg([](const Style& x) { return x.vinyl; });
    o.air = avg([](const Style& x) { return x.air; });

    if (generation >= MixGeneration) {
        // Only one subdivision can swing. A faint eighth-note shuffle
        // must not erase a stronger sixteenth-note feel.
        if (o.s16 > o.s8) o.s8 = 0;
        else o.s16 = 0;
    }

    // Tempo: a mean on the musical scale, where double time counts as the same speed.
    const Style& lead = player(o.lead);
    Rng tr(combine(seed, 11));
    float lg = 0;
    std::vector<float> rate(w.size(), 1.f);
    for (size_t i = 0; i < w.size(); i++) if (w[i] > 0) {
        const Style& source = player(i);
        float ratio = source.bpm / lead.bpm;
        // A ballad and midtempo pop share a pulse. Reserve double time
        // for styles near a real 2:1 relation, e.g. hip hop and DnB.
        if (!o.currentBook && (generation < MixGeneration || ratio >= 1.75f || ratio <= 1.f / 1.75f))
            rate[i] = fold(ratio);
        lg += w[i] / sum * std::log2(source.bpm * rate[i]);
    }
    float u = plain ? 0.f : tr.gauss() * (o.bold ? 0.6f : 0.33f);
    o.bpm = std::exp2(lg);
    float span = u > 0 ? lead.bpmHi / lead.bpm : lead.bpm / lead.bpmLo;
    if (o.currentBook && sum > 0 && !w.empty()) {
        // Vary the whole mix by the same draw. Crossing the halfway mark
        // cannot change the reference octave or the random tempo spread.
        span = std::exp(avg([&](const Style& x) {
            return std::log(u > 0 ? x.bpmHi / x.bpm : x.bpm / x.bpmLo);
        }));
    }
    o.bpm *= std::pow(span, clampf(u, -1, 1) * 0.85f);

    const MoodShape* m = s.mood >= 0 ? &kMoods[s.mood] : nullptr;
    if (m) {
        o.traits[Valence] = lerp(o.traits[Valence], m->valence, 0.85f);
        o.traits[Energy] = clamp01(o.traits[Energy] + m->energy);
        o.traits[Density] = clamp01(o.traits[Density] + m->density);
        o.mix[MRev] = clamp01(o.mix[MRev] + m->reverb);
        o.mix[MBright] = clamp01(o.mix[MBright] + m->bright);
        o.bpm *= m->tempo;
    }
    if (s.traits[Energy] >= 0) o.bpm *= std::exp2(0.16f * (s.traits[Energy] - o.traits[Energy]));
    for (int t = 0; t < TraitCount; t++) if (s.traits[t] >= 0) o.traits[t] = s.traits[t];
    if (s.bpm > 0) o.bpm = s.bpm;
    if (s.reverb >= 0) { o.mix[MRev] = s.reverb; o.mix[MDec] *= lerp(0.6f, 1.5f, s.reverb); }
    if (s.bass >= 0) o.mix[MBass] = lerp(0.55f, 1.45f, s.bass);
    if (s.swing >= 0) { o.s8 = o.s8 > 0.3f || o.s16 < 0.05f ? s.swing : 0.f; o.s16 = o.s8 > 0 ? 0.f : s.swing; }
    if (s.rhythm == Swinging && s.swing < 0) { if (o.s8 < 0.6f) { o.s8 = o.bpm > 100 ? 0.8f : 0.f; o.s16 = o.bpm > 100 ? 0.f : 0.65f; } }
    if (s.rhythm == Steady && s.swing < 0) { o.s8 *= 0.4f; o.s16 *= 0.4f; }
    if (o.s8 > 0.45f) o.s16 = 0;                                  // two swings at once would stumble
    o.variety = s.variety >= 0 ? s.variety : 0.45f;
    o.surprise = s.surprise >= 0 ? s.surprise : 0.25f;
    o.bright = o.mix[MBright];

    if (o.currentBook) arrangeStyles(o, w, sum);
    else if (generation >= MixGeneration) arrangeMix(o, w, sum, rate);
    else legacyMix(o, w, sum, rate, seed);
    if (o.produced && o.blend && !o.pianoPop && s.bpm <= 0 && o.src[RKick] >= 0) {
        // A genuine break, half-time beat or four-on-the-floor groove has
        // a fairly narrow tempo window. Pull the ensemble into that window
        // in proportion to the drummer's weight, including the random drift.
        int kit = o.src[RKick];
        const Style& pulse = player(kit);
        bool tight = pulse.tight();
        float focus = tight ? 0.97f : pulse.family == "electronic" ? 0.79f : 0.48f;
        float pull = clamp01((w[kit] / sum - 0.19f) / 0.26f);
        // Even a small share can provide the whole rhythm section in
        // a piano arrangement. Slow breaks lose their double-time feel.
        if (tight && kit == o.src[RForm] && kit == o.src[RBass])
            pull = std::max(pull, pulse.pulse == Pulse::Breaks ? 0.965f : 0.86f);
        focus *= pull;
        float width = u > 0 ? pulse.bpmHi / pulse.bpm : pulse.bpm / pulse.bpmLo;
        float target = pulse.bpm * std::pow(width, clampf(u, -1, 1) * 0.85f);
        o.bpm *= std::pow(target / o.bpm, focus);
    }
    // A guest style lends a whole part without voting on the mix, tempo or form.
    // Missing layers stay silent, including those the automatic fallbacks filled.
    for (int part = 0; part < BandCount; part++) {
        int i = s.band[part];
        if (i < 0 || i >= (int)st.size() || !supportsBandPart(st[(size_t)i], (BandPart)part)) continue;
        const Style& guest = st[(size_t)i];
        o.locked[part] = true;
        for (int r = 0; r < RoleCount; r++) if (roleBand[r] == part) {
            bool oldStrings = generation >= MixGeneration && guest.id == "piano" && r == RPad;
            o.src[r] = !oldStrings && guest.has((Role)r) ? i : -1;
            o.stretch[r] = generation >= MixGeneration && w[i] > 0 ? rate[i] : fold(guest.bpm / lead.bpm);
        }
    }
    if (s.rhythm == HalfTime) for (int r : {RKick, RSnare}) o.stretch[r] = std::min(2.f, o.stretch[r] * 2.f);
    return o;
}

#include "islandpalette123.inc"
#include "rap_palette123.inc"

// A guest keeps the palette of the common book. A standalone band may
// choose a different player. Use the same choices for lookahead and play.
const std::vector<PatchWeight>& soloPatches(int genre, Role part) {
    static const auto choices=[] {
        std::map<std::pair<int,int>,std::vector<PatchWeight>> overrides;
        for (int i=0; i<(int)genres().size(); ++i) {
            const auto& source=genres()[i];
            for (int j=0; j<RoleCount; ++j) {
                const auto role=static_cast<Role>(j);
                if (!source.has(role)) continue;
                auto add=[&](const char* id,float weight) {
                    overrides[{i,j}].push_back({patchIndex(id),weight});
                };
                if (islandPalette(source,role,add) || rapPalette(source,role,add)) continue;
                if (role==RLead && source.id=="gospel") {
                    add("organ",6); add("piano_bright",3);
                }
            }
        }
        return overrides;
    }();
    const auto it=choices.find({genre,part});
    return it==choices.end() ? genres()[genre].part[part].patches : it->second;
}

int Composer::choosePatch(const Settings& s, const Spec& sp, Role r, uint64_t seed, int avoid, std::string* bank) {
    auto& P = patches();
    if (sp.pianoShare > 0 && sp.src[r] == styleIndex("piano") && (!s.families || (s.families & 1))) {
        if (bank) *bank = "piano";
        return patchIndex("piano");
    }
    if (sp.pianoPop && r == RBass && sp.src[r] >= 0 && !sp.locked[BandBass] && !s.families) {
        if (bank) *bank = P[(size_t)patchIndex("bass_finger")].bank;
        return patchIndex("bass_finger");
    }
    Lottery lot(combine(seed, 1000 + (uint64_t)r));
    std::vector<int> ids;
    const char* love = s.mood >= 0 ? kMoods[s.mood].love : "";
    float ac = s.traits[Acoustic];
    auto add = [&](int patch, float w, uint64_t salt) {
        const Patch& p = P[(size_t)patch];
        if (s.families && !(s.families & familyBit(p)) && r != RKick) w *= 0.0004f;
        if (ac >= 0) { float d = (p.acoustic - ac) / 0.33f; w *= std::exp(-d * d) + 0.0002f; }
        if (std::strstr(love, p.id)) w *= 2.2f;
        if (patch == avoid) w *= 0.12f;
        ids.push_back(patch);
        lot.add(combine(hashStr(p.id), salt), w);
    };
    if (sp.src[r] >= 0) {
        const auto& source = (sp.scenes ? mg::scenes() : sp.produced ? genres() : sp.currentBook ? idioms() : styles())[sp.src[r]];
        const bool solo = sp.produced && !sp.blend && !s.families && s.rhythm==RhythmAuto &&
            std::none_of(std::begin(sp.locked), std::end(sp.locked), [](bool x){return x;});
        const auto& options = sp.scenes && source.scene ? source.part[r].patches :
                              solo ? soloPatches(sp.src[r],r)
                                   : ensemblePart(source,sp.produced && sp.blend).part[r].patches;
        const bool alone = solo && sp.scenes;
        const auto worth = [&](int patch) { return alone ? source.worthOf(P[(size_t)patch].id) : 1.f; };
        for (const auto& x : options)
            add(x.patch, x.w * worth(x.patch), (uint64_t)sp.src[r]);
        if (alone && kVisitors) for (const auto& x : source.guests[r])
            add(x.patch, x.w * (sp.bold ? 2.f : 1.f) * worth(x.patch), (uint64_t)sp.src[r]);
    }
    // When the user asks for other instruments than the style knows, these stand in.
    struct Alt { Role r; const char* ids; };
    static const Alt alts[] = {
        {RBass, "bass_upright bass_finger bass_flat contrabass bass_moog bass_saw bass_sub bass_fm"},
        {RComp, "piano gtr_steel gtr_nylon rhodes wurli synth_stab fm_piano organ accordion harpsi vibes gtr_clean brass strings_pizz marimba choir supersaw"},
        {RComp2, "gtr_nylon piano rhodes pluck_soft organ marimba strings_pizz gtr_clean choir"},
        {RPad, "strings pad_warm pad_glass choir organ_soft horns accordion strings_synth"},
        {RArp, "harp gtr_nylon piano marimba pluck_soft arp_square strings_pizz kalimba arp_saw"},
        {RLead, "violin flute clarinet trumpet sax_tenor piano gtr_clean vibes voice_ooh lead_soft lead_saw harmonica accordion marimba organ"},
        {RStab, "brass_stab strings_spic synth_stab piano organ choir"}};
    if ((s.families || (!sp.produced && ac >= 0)) && sp.src[r] >= 0) for (auto& a : alts) if (a.r == r) {
        std::string_view v(a.ids);
        while (!v.empty()) { size_t e = v.find(' '); int i = patchIndex(v.substr(0, e)); if (i >= 0) add(i, 0.05f, 9999); v = e == v.npos ? "" : v.substr(e + 1); }
    }
    if (lot.winner < 0) return -1;
    int p = ids[(size_t)lot.winner];
    if (kVisitors && sp.scenes && !sp.blend && sp.src[r] >= 0) if (const auto& swaps = mg::scenes()[(size_t)sp.src[r]].swaps; !swaps.empty()) {
        Lottery own(combine(seed, hashStr("own instrument")));
        own.add(1, 1);
        for (auto& x : swaps) own.add(hashStr(P[(size_t)x.to].id), x.w);
        if (own.winner > 0 && swaps[(size_t)own.winner - 1].from == p) p = swaps[(size_t)own.winner - 1].to;
    }
    if (bank) *bank = P[(size_t)p].bank ? P[(size_t)p].bank : "";
    return p;
}

static std::string chooseKit(const Settings& s, const Style& style, uint64_t seed, const char* salt, bool spare, bool bold) {
    Lottery lot(combine(seed, hashStr(salt)));
    std::vector<std::string> ids;
    auto add = [&](const std::string& id, float w) {
        float a = id.rfind("kit_", 0) == 0 ? 1.f : 0.f;
        if (s.traits[Acoustic] >= 0) { float d = (a - s.traits[Acoustic]) / 0.45f; w *= std::exp(-d * d) + 0.0002f; }
        ids.push_back(id);
        lot.add(hashStr(id), w);
    };
    for (auto& k : style.kits) add(k.id, spare ? k.w * style.worthOf(k.id) : k.w);
    if (spare && kVisitors) for (auto& k : style.spareKits) add(k.id, k.w * (bold ? 2.f : 1.f) * style.worthOf(k.id));
    if (s.traits[Acoustic] >= 0) { add("kit_rock", 0.05f); add("909", 0.05f); }
    std::string id = lot.winner < 0 ? "kit_rock" : ids[(size_t)lot.winner];
    // Specialise after the lottery so a shared palette keeps its original
    // probabilities and seed. Preload and playback both go through here.
    if (id == "garage" && style.id == "garage") id = "two_step";
    if (id == "breaks" && style.id == "dnb") id = "roller";
    return id.rfind("kit_", 0) == 0 ? id : "syn:" + id + ":" + std::to_string(seed % 997 + 1);
}

void Composer::setSlot(BarOut& o, int chan, int patch, const std::string& bank, float gainDb) {
    Slot& s = slots[chan];
    s.planned = patch;  // the score is independent of how fast the sample bank becomes available
    gainDb += kTweak[chan];
    if (generation >= EnsembleGeneration && !spec.produced) {
        // A loud backbeat can bury the tune, especially over electronic kits.
        float drive = clamp01((spec.traits[Energy] + spec.traits[Dance] - 0.8f) * 1.4f);
        if (chan == CKick || chan == CSnare) gainDb -= 2.5f * drive;
        if (chan == CLead) gainDb += 1.5f * drive + (bank.empty() && patch == patchIndex("voice_ooh") ? 1.5f : 0.f);
    }
    if (spec.produced && !spec.pianoPop) {
        if (chan == CLead && spec.src[RLead] == styleIndex("pop")) gainDb += 3.6f;
        if (chan == CBass && spec.src[RBass] == styleIndex("pop")) gainDb -= 2.8f;
        if (chan == CSnare && spec.src[RSnare] == styleIndex("pop")) gainDb -= 2.f;
    }
    if (spec.produced && chan == CSnare) {
        if (bank.starts_with("syn:")) gainDb -= bank.starts_with("syn:warehouse:") ? 5.3f :
            (bank.starts_with("syn:breaks:") || bank.starts_with("syn:roller:")) ? 5.6f : bank.starts_with("syn:factory:") ? 4.5f : 4.7f;
        if (bank == "kit_rock") gainDb -= 4.3f;
        if (bank == "kit_jazz") gainDb -= 2.7f;
        if (spec.src[RSnare] == styleIndex("hiphop")) gainDb -= 2.1f;
        if (spec.src[RSnare] == styleIndex("dnb")) gainDb += spec.blend ? 1.65f : 0.8f;
        if (spec.src[RSnare] == styleIndex("country")) gainDb -= 1.2f;
        if (spec.src[RSnare] == styleIndex("synthpop") || spec.src[RSnare] == styleIndex("synthwave"))
            gainDb -= 1.4f;
    }
    if (spec.produced && (chan == CCym || chan == CHats) && bank == "kit_rock") {
        gainDb -= chan == CCym ? 1.8f : 1.2f;
        if (spec.src[RHats] == styleIndex("punk")) gainDb -= 1.5f;
    }
    if (spec.produced && chan == CBass && patch == patchIndex("bass_pick")) gainDb -= 2.4f;
    if (spec.produced && spec.src[RComp] == styleIndex("tango")) {
        // The clipped upper reeds leave room for the piano attacks and
        // the bass that carries the tresillo underneath a sustained bow.
        if (chan == CComp && bank == "accordion") gainDb -= 2.7f;
        if (chan == CBass && spec.src[RBass] == styleIndex("tango")) gainDb -= 1.15f;
        if (chan == CComp2 && spec.src[RComp2] == styleIndex("tango")) gainDb += 1.65f;
    }
    if (spec.produced && chan == CLead) {
        if (bank == "violin") gainDb -= 2.3f;
        if (bank == "trumpet" || bank == "trumpet_mute") gainDb -= 2.8f;
        if (bank == "oboe" || bank == "clarinet") gainDb -= 1.6f;
        if (patch == patchIndex("gtr_twang")) gainDb -= 2.1f;
        if (bank == "sax_alto" || bank == "sax_tenor") gainDb -= 0.9f;
    }
    if (spec.produced && bank.starts_with("syn:chip:"))
        gainDb -= chan == CKick ? 6.f : chan == CSnare ? 3.f : 2.f;
    if (spec.produced && chan == CHats && bank.starts_with("syn:warehouse:"))
        gainDb -= 1.5f;
    if (spec.produced && chan == CHats && (bank.starts_with("syn:trap:") || bank.starts_with("syn:garage:") || bank.starts_with("syn:two_step:")))
        gainDb += 3.7f;
    if (spec.produced && chan == CSnare && (bank.starts_with("syn:garage:") || bank.starts_with("syn:two_step:") || bank.starts_with("syn:trap:")))
        gainDb -= 2.f;
    if (spec.produced && bank.starts_with("syn:two_step:")) {
        // Keep the delayed clap and the rim audible through the shuffled
        // hats, without adding gain to the weight of the kick.
        if (chan == CSnare) gainDb += 3.35f;
        if (chan == CHats) gainDb -= 1.25f;
        if (chan == CCym) gainDb += 1.35f;
    }
    if (spec.produced && chan == CComp && spec.src[RComp] == styleIndex("garage")) gainDb += 1.6f;
    if (spec.produced && chan == CBass && spec.src[RBass] == styleIndex("garage"))
        gainDb += patch == patchIndex("bass_reese") ? 1.95f : .6f;
    if (spec.produced && bank.starts_with("syn:factory:"))
        gainDb += chan == CCym ? 1.8f : chan == CSnare ? -0.5f : 0.f;
    if (spec.produced && chan == CComp && spec.src[RComp] == styleIndex("industrial") && bank == "gtr_di")
        gainDb += 9.f;
    // Give exposed piano the level formerly supplied by the string bed.
    if (spec.pianoShare && bank == "piano" && spec.src[RBass] < 0 && spec.src[RKick] < 0)
        gainDb += 3.f;
    if (spec.blend) {
        // Leave headroom for a quieter soloist over an amplified band.
        bool piano = spec.pianoShare > 0 && spec.src[RLead] == styleIndex("piano");
        if (chan <= CPerc && !spec.locked[BandDrums])
            gainDb -= spec.pianoPop ? 6.f + 12.f * spec.pianoShare : piano ? 6.f : 2.f;
        if (spec.pianoPop && chan == CSnare && !spec.locked[BandDrums]) gainDb -= 2.f;
        if (chan == CBass && !spec.locked[BandBass])
            gainDb -= spec.pianoPop ? 5.f + 8.f * spec.pianoShare : piano ? 4.5f : 1.f;
        if (chan >= CComp && chan <= CStab && chan != CLead &&
            spec.src[RComp] != spec.src[RLead] && !spec.locked[BandBacking])
            gainDb -= piano ? 5.f : 1.5f;
        if (piano && chan == CArp) gainDb -= 3.f;
        if (chan == CLead) gainDb += piano && !spec.pianoPop ? 5.f : 1.5f;
        if (spec.produced && chan == CLead && !piano) {
            if (patch == patchIndex("lead_super") || patch == patchIndex("lead_saw")) gainDb -= 4.5f;
            if (bank == "gtr_steel" || bank == "gtr_di" || bank == "accordion") gainDb -= 1.8f;
        }
    }
    if (spec.currentBook && spec.blend) {
        // Keep weak contributors behind the principal players. Smooth
        // changes use the channel fader rather than a new sample attack.
        if ((chan <= CPerc && !spec.locked[BandDrums]) || (chan == CBass && !spec.locked[BandBass]))
            gainDb += 20.f * std::log10(std::max(0.01f, spec.rhythmLevel));
        for (auto [role, channel] : {std::pair{RComp, CComp}, {RLead, CLead}, {RComp2, CComp2},
                 {RPad, CPad}, {RArp, CArp}, {RStab, CStab}, {RPerc, CPerc}}) {
            if (channel != chan || spec.locked[roleBand[role]]) continue;
            float accent = clamp01((0.38f - spec.share[role]) / 0.38f);
            gainDb -= 8.f * accent;
            if (spec.produced && spec.src[role] >= 0 && spec.src[RKick] >= 0 && spec.src[RLead] != styleIndex("piano")) {
                const auto& guest = book()[spec.src[role]];
                const auto& drums = book()[spec.src[RKick]];
                // A quiet real orchestra needs presence above a compressed
                // kit. Small guitar parts enter less often, at playing level.
                if (guest.family == "orchestral" && (drums.family == "electronic" || drums.id == "metal")) {
                    if (role == RLead) gainDb += 1.8f;
                    else if (role == RPerc) gainDb -= 2.4f;
                    else gainDb += role == RPad ? 2.2f : role == RArp ? 0.7f : 1.5f;
                }
                if (guest.id == "metal" && drums.id != "metal" && role == RComp)
                    gainDb += 1.5f + 7.f * accent;
                if (guest.id == "folk" && drums.family == "electronic" && role == RComp)
                    gainDb += 2.8f;
            }
        }
    }
    // The production can rebalance the setup after the instruments are
    // chosen. A solo style and its blends can share a patch but differ
    // by several dB. Reopen it once when that profile changes.
    if (spec.scenes)
        if (int who = producerOf(chan); who >= 0) gainDb += book()[who].fader[chan] + book()[who].seat[chan] + book()[who].levelOf(chan, chan <= CCym ? kitName(bank) : patch >= 0 ? patches()[(size_t)patch].id : "");
    const int profile = !spec.produced ? -1 : spec.blend ? -3 - producerOf(chan) : spec.lead;
    const int owner = chan == CKick ? spec.src[RKick] : chan == CSnare ? spec.src[RSnare] : chan == CHats ? spec.src[RHats] : -1;
    const int strokes = spec.scenes && patch >= 0 && owner >= 0 ? strokesFor(book()[owner].id, bank) : -1;
    if (spec.scenes) gainDb += session.fader[chan];
    if (patch >= 0 && s.on && s.patch == patch && s.bank == bank && s.profile == profile && s.strokes == strokes && s.session == session.seed) {
        if (std::fabs(gainDb - s.gain) > 0.6f) { s.gain = gainDb; o.autos.push_back({0, chan, AutoKind::Gain, gainDb, 4}); }
        return;
    }
    // Never let an unavailable sample give a part to a different
    // instrument. The renderer attaches the requested bank when ready.
    if (patch >= 0 && !bank.empty() && ready && !ready(bank) && s.on && !spec.produced) return;
    s.on = patch >= 0;
    if (!s.on) { s.patch = -1; s.bank.clear(); return; }       // a previous kit must not affect clap routing
    s.side ^= 1;
    s.profile = profile;
    s.strokes = strokes;
    s.session = session.seed;
    s.gain = gainDb;
    s.patch = patch;
    s.bank = bank;
    const Patch& p = patches()[(size_t)patch];
    static const float pan[ChanCount] = {0, 0, 0.22f, -0.2f, 0.42f, 0, -0.34f, 0.5f, 0, 0.42f, 0.04f, -0.45f, 0.25f, 0, 0, 0, -0.15f};
    static const float room[ChanCount] = {0.01f, 0.10f, 0.04f, 0.10f, 0.14f, 0, 0.10f, 0.12f, 0.12f, 0.14f, 0.14f, 0.2f, 0.12f, 0, 0.1f, 0.2f, 0.2f, 0.035f};
    ChannelSet c{chan * 2 + s.side, patch, bank, gainDb, pan[chan] * spec.mix[MWide] * 1.25f, p.rev + room[chan], p.dly};
    if (spec.scenes)
        if (int who = producerOf(chan); who >= 0) {
            c.low = book()[who].weight[chan] + session.weight[chan];
            c.high = book()[who].shine[chan] + session.shine[chan];
            c.tune = session.tune[chan];
            if (chan == CKick) c.tune += book()[who].drop;
            if (chan == CBass) c.under = book()[who].under;
            if (chan == CBass && c.high != 0) c.corner = 300;
        }
    c.strokes = strokes;
    if (chan == CPad && bank == "strings") c.pan = 0;
    if (spec.pianoShare > 0 && bank == "piano") c.pan = chan == CComp ? -0.07f : 0.07f;
    if (spec.currentBook && bank == "piano") {
        c.rev *= 0.75f;
        c.dly = 0;
    }
    o.sets.push_back(c);
    lastVoicing[chan].clear();
}

float kSession = 1;
bool kVisitors = true;
int kLineUp = 0;

// Sixteen line-ups of every genre in a circle, found by listening: each of them hits the genre, and neighbours are as far
// apart as the genre allows. The pieces of a listening go round it. Where fewer than sixteen were good enough, the best ones
// stand in the circle twice, on opposite sides.
struct Round { const char* id; uint8_t of[16]; };
static constexpr Round rounds[] = {
#include "lineups.inc"
};
uint64_t Composer::lineUp(int genre) const {
    if (generation < LineUpGeneration || genre < 0) return pieceSeed;
    static const auto table = [] {
        std::vector<const Round*> t(styles().size());
        for (auto& x : rounds) if (const int i = styleIndex(x.id); i >= 0) t[(size_t)i] = &x;
        return t;
    }();
    const std::string& id = styles()[(size_t)genre].id;
    const uint64_t home = combine(hashStr("line-up"), hashStr(id));
    if (kLineUp > 0) return combine(home, (uint64_t)kLineUp);
    const Round* round = table[(size_t)genre];
    if (!round) return combine(home, combine(pieceSeed, 1));
    // Those who join a piece go round their own circle in other steps, so that the same two bands do not meet again and again.
    const uint64_t place = (pieceSeed & kDeals) * (joins ? 3 : 1) + (pieceSeed >> kRoundAt) + (joins ? 5 : 0);
    return combine(home, round->of[place & kRound]);
}

// The choices of a score go round like cards: nothing comes again before everything has been played, and the first card of
// a new deal is not the last one of the deal before.
int Composer::card(int n, uint64_t salt) const {
    constexpr int most = 16;
    if (n < 2) return 0;
    const uint64_t place = pieceSeed & kDeals, pack = combine(pieceSeed >> kPackAt & kPack, salt);
    if (n > most) return Rng(combine(pack, combine(pieceSeed, 2))).i(n);
    auto deal = [&](uint64_t round) {
        std::array<int, most> cards{};
        for (int i = 0; i < n; ++i) cards[(size_t)i] = i;
        Rng r(combine(pack, round));
        for (int i = n; i > 1; --i) std::swap(cards[(size_t)i - 1], cards[(size_t)r.i(i)]);
        return cards;
    };
    const uint64_t round = place / (uint64_t)n;
    auto cards = deal(round);
    if (n > 2 && round && deal(round - 1)[(size_t)n - 1] == cards[0]) std::swap(cards[0], cards[1]);
    return cards[place % (uint64_t)n];
}

Session Session::of(uint64_t seed, bool bold) {
    Rng r(combine(seed, hashStr("session")));
    // Two dice make a hill: small departures are common, large ones rare, none leaves the genre.
    const float wide = kSession * (bold ? 1.5f : 1.f);
    const auto off = [&](float most) { return wide * most * (r.f() + r.f() - 1); };
    // Some records are darker than others, and a few are brighter. A lot brighter is only sharp, and loud speakers show it.
    const auto calm = [](float db) { return db > 0 ? .5f * db : db; };
    Session s;
    s.seed = seed;
    s.low = off(3.2f);
    if (bold && s.low < 0) s.low *= .5f;                       // a thin record is only a poor one
    s.presence = off(2.6f), s.air = calm(off(4.2f)), s.spread = off(.4f);
    s.room = off(.13f), s.glue = off(.2f), off(1);             // a die that decides nothing any more, the others must fall as before
    const float kit = off(2.2f), band = off(2), shine = calm(off(4.4f)), weight = off(3.4f), top = calm(off(4));
    const float shell = off(2.6f), brass = off(1.6f);
    for (int c = 0; c < ChanCount; ++c) {
        const bool drums = c <= CPerc || (c >= CRiser && c != CVoice), tune = c == CLead || c == CCounter || c == CVoice;
        s.fader[c] = c == CVoice ? off(1.2f) : drums ? .6f * kit + off(2.4f) : c == CBass ? off(2.6f) : tune ? off(2.2f) : band + off(bold ? 4.5f : 3.f);
        s.shine[c] = drums ? shine : c == CBass ? 0 : tune ? .6f * top : top;
        s.weight[c] = drums ? weight : 0;
        s.tune[c] = c == CKick ? .6f * shell + off(.8f) : c == CSnare ? shell + off(1) : c == CHats || c == CCym ? brass : c == CPerc ? off(1.2f) : 0;
    }
    return s;
}

// Loudness of the parts against each other; the instruments themselves are levelled by their trim.
float kTweak[ChanCount]{};                                   // tools only: tries another balance
static const float kLevel[ChanCount] = {-3.0f, -4.5f, -12.5f, -12.0f, -12.0f, -7.0f, -7.5f, -11.0f, -13.0f, -12.0f, -5.0f, -13.0f, -9.0f, -30.0f, -13.0f, -9.0f, -9.0f, -6.0f};

void Composer::pickInstruments(BarOut& o, bool all) {
    (void)all;
    if (const uint64_t day = generation >= SceneGeneration ? lineUp(spec.lead) | 1 : 0; session.seed != day) session = day ? Session::of(day, spec.bold) : Session{};
    auto& P = patches();
    auto kitFor = [&](Role r, const char* salt) {
        if (spec.src[r] < 0) return std::string();
        if (spec.pianoPop && !spec.locked[BandDrums]) return std::string("kit_rock");
        return chooseKit(have, ensemblePart(book()[spec.src[r]], spec.produced && spec.blend), lineUp(spec.src[r]), salt, spec.scenes && !spec.blend, spec.bold);
    };
    int drumsPatch = patchIndex("drums"), percPatch = patchIndex("perc");
    std::string k = kitFor(RKick, "kit"), sn = kitFor(RSnare, spec.src[RSnare] == spec.src[RKick] ? "kit" : "snare"), h = kitFor(RHats, spec.src[RHats] == spec.src[RKick] ? "kit" : "hats");
    setSlot(o, CKick, k.empty() ? -1 : drumsPatch, k, kLevel[CKick] + 20 * std::log10(spec.mix[MKick]));
    setSlot(o, CSnare, sn.empty() ? -1 : drumsPatch, sn, kLevel[CSnare] + 14 * std::log10(spec.mix[MKick]));
    setSlot(o, CHats, h.empty() ? -1 : drumsPatch, h, kLevel[CHats] + 14 * std::log10(spec.mix[MKick]));
    std::string cy = !k.empty() ? k : (!h.empty() ? h : "kit_jazz");
    if (spec.produced && spec.blend && spec.src[RPerc] == styleIndex("industrial"))
        cy = kitFor(RPerc, "kit");
    const bool solo = spec.pianoShare > 0 && k.empty() && h.empty() && sn.empty();
    setSlot(o, CCym, solo ? -1 : drumsPatch, cy, kLevel[CCym]);
    if (spec.src[RPerc] >= 0) { bool orch = styles()[(size_t)spec.src[RPerc]].percKit == "orch_perc"; setSlot(o, CPerc, orch ? patchIndex("orch_perc") : percPatch, orch ? "orch_perc" : "perc", kLevel[CPerc] + (orch ? 7.f : 0.f)); }
    else setSlot(o, CPerc, solo ? -1 : percPatch, "perc", kLevel[CPerc]);
    std::string b;
    int comp = -1;
    static const std::pair<Role, int> map[] = {{RBass, CBass}, {RComp, CComp}, {RComp2, CComp2}, {RPad, CPad}, {RArp, CArp}, {RLead, CLead}, {RStab, CStab}};
    for (auto [r, ch] : map) {
        int p = r == RLead ? soloist(lineUp(spec.src[r]), comp, &b) : choosePatch(have, spec, r, lineUp(spec.src[r]), comp, &b);
        if (r == RComp) comp = p;
        float g = kLevel[ch];
        if (r == RBass) g += 20 * std::log10(spec.mix[MBass]);
        if (r == RComp && spec.src[RComp] >= 0) g += 2.5f * (styles()[(size_t)spec.src[RComp]].sig[RComp] - 0.6f);
        if (r == RPad && spec.src[RPad] >= 0) g += 4.0f * (styles()[(size_t)spec.src[RPad]].sig[RPad] - 0.4f);
        if (r == RArp && spec.src[RArp] >= 0) g += 4.0f * (styles()[(size_t)spec.src[RArp]].sig[RArp] - 0.4f);
        setSlot(o, ch, p, b, g);
    }
    // The second voice: a warm companion that is not already playing.
    if (spec.blend || spec.pianoShare > 0) setSlot(o, CCounter, -1, "", 0);
    else if (spec.produced) {
        // Only a second player from the actual ensemble can answer a solo.
        // Leave the space open in riff driven or electronic music.
        const auto& style = book()[spec.lead];
        int p = -1;
        if (style.scene) {
            // Two trumpets, two guitars or a pair of accordions share a
            // tune. The second one is chosen for the piece like the first.
            Lottery lot(combine(lineUp(spec.lead), 1000 + CCounter));
            for (auto& x : style.reply) lot.add(hashStr(P[(size_t)x.patch].id), x.w);
            if (lot.winner >= 0) {
                p = style.reply[(size_t)lot.winner].patch;
                b = P[(size_t)p].bank ? P[(size_t)p].bank : "";
            }
        }
        else if (style.family != "electronic" && style.family != "rock" && style.family != "pop" &&
            style.id != "trap" && style.id != "hiphop" && style.kind != LeadKind::Riff &&
            style.part[RLead].patches.size() > 1) {
            p = choosePatch(have, spec, RLead, combine(lineUp(spec.lead), 555), slots[CLead].patch, &b);
            if (p == slots[CLead].patch || p == slots[CPad].patch || p == slots[CComp].patch) p = -1;
        }
        setSlot(o, CCounter, p, p < 0 ? "" : b, kLevel[CCounter]);
    }
    else {
        bool electronic = spec.traits[Acoustic] < 0.35f;
        static const char* ac[] = {"cello", "strings", "horns", "clarinet", "vibes"};
        static const char* el[] = {"lead_soft", "pad_glass", "voice_ooh", "fm_bell", "strings_synth"};
        Rng r(combine(pieceSeed, 555));
        int p = patchIndex((electronic ? el : ac)[r.i(5)]);
        if (p == slots[CLead].patch || p == slots[CPad].patch) p = patchIndex(electronic ? "strings_synth" : "strings");
        setSlot(o, CCounter, p, P[(size_t)p].bank ? P[(size_t)p].bank : "", kLevel[CCounter]);
    }
    if (spec.vinyl + spec.air > 0.05f) { bool v = spec.vinyl >= spec.air; int p = patchIndex(v ? "fx_vinyl" : "fx_air"); setSlot(o, CTex, p, "", kLevel[CTex] + 14 * std::log10(0.2f + (v ? spec.vinyl : spec.air))); }
    else setSlot(o, CTex, -1, "", 0);
    setSlot(o, CRiser, patchIndex("fx_riser"), "", kLevel[CRiser]);
    setSlot(o, CImpact, patchIndex("fx_impact"), "", kLevel[CImpact]);
    bool timp = false;
    for (int r : {RPerc, RHarm, RForm, RBass}) {
        if (spec.locked[BandDrums] && r != RPerc) continue;
        if (spec.src[r] >= 0 && styles()[(size_t)spec.src[r]].timp > 0) timp = true;
    }
    setSlot(o, CTimp, timp ? patchIndex("timpani") : -1, "timpani", kLevel[CTimp]);
    microphones(o);
}

std::vector<std::string> Composer::openingBanks(const Settings& s) const {
    // Preview one bar with the same piece counter, key, tempo and channel
    // slots as a real skip. Do not warm the resting instruments first.
    Composer preview = *this;
    preview.ready = {};
    preview.set(s);
    preview.skip();
    const auto first = preview.next();
    std::vector<std::string> names;
    for (const auto& n : first.notes) {
        const std::string bank = n.singer >= 0 ? singers()[(size_t)n.singer].bank : n.guest && preview.seats[n.ch / 2].taken ? preview.seats[n.ch / 2].bank : preview.slots[n.ch / 2].bank;
        if (!bank.empty() && std::find(names.begin(), names.end(), bank) == names.end())
            names.push_back(bank);
    }
    // Whoever takes a breath in this bar has to be here already. The band makes room for him, and without his voice he would miss all of the verse.
    for (const Turn& turn : preview.turns) {
        if (turn.bar > preview.pieceBar || !preview.performs(turn.who)) continue;
        const std::string bank = singers()[(size_t)preview.vocal[turn.who].singer].bank;
        if (std::find(names.begin(), names.end(), bank) == names.end()) names.push_back(bank);
    }
    return names;
}

std::vector<std::string> Composer::banks(const Settings& s, uint64_t pieceSeed, int generation, Cast now) {
    std::vector<float> w(styles().size(), 0.f);
    for (auto& [i, x] : s.styles) if (i >= 0 && i < (int)w.size()) w[(size_t)i] += x;
    Composer c(1);
    c.have = c.want = s;
    c.pieceSeed = pieceSeed;
    c.generation = generation;
    c.now = w;
    c.castPiece();
    // In the middle of a piece whoever plays now stays as long as he is invited.
    auto invited = [&](int genre) { return genre >= 0 && std::any_of(s.styles.begin(), s.styles.end(), [&](auto& x) { return x.first == genre && x.second > 0; }); };
    if (generation >= BandGeneration) {
        if (now.leader >= 0) c.cast = c.stays(now, s), c.now.assign(c.now.size(), 0.f), c.now[(size_t)c.cast.leader] = 1;
        for (int i = 0; i < 2; ++i) if (now.voice[i] >= 0) { Vocal v; v.singer = now.voice[i], v.genre = now.of[i]; c.staying.push_back(v); }
    } else if (generation >= ShareGeneration && c.cast.guest >= 0 && invited(now.leader)) {
        if (c.cast.leader != now.leader) c.cast.guest = c.cast.leader, c.cast.leader = now.leader, c.now.assign(c.now.size(), 0.f), c.now[(size_t)now.leader] = 1;
        if (invited(now.guest)) c.cast.guest = now.guest;
    }
    c.spec = resolve(s, c.now, c.lineUp(c.now), generation);
    if (now.key >= 0) c.key = now.key, c.mats['a'].mode = now.minor ? Aeolian : Ionian;
    c.castSingers(now.bpm, now.key >= 0);
    BarOut o;
    c.pickInstruments(o, true);
    c.pack(o);
    std::vector<std::string> r;
    for (auto& x : o.sets) if (!x.bank.empty() && std::find(r.begin(), r.end(), x.bank) == r.end()) r.push_back(x.bank);
    return r;
}

}  // namespace mg
