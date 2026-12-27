// Mixing of styles: which style lends which part, what the numbers become, which instruments play.
#include "compose.h"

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

Spec Composer::preview(const Settings& s) {
    std::vector<float> w(styles().size(), 0.f);
    for (auto& [i, x] : s.styles) if (i >= 0 && i < (int)w.size()) w[(size_t)i] += x;
    return resolve(s, w, 1, true);
}

Spec Composer::resolve(const Settings& s, const std::vector<float>& w, uint64_t seed, bool plain) {
    auto& st = styles();
    Spec o;
    float sum = 0;
    for (size_t i = 0; i < w.size(); i++) { sum += w[i]; if (w[i] > w[(size_t)o.lead]) o.lead = (int)i; }
    if (sum <= 0) sum = 1;
    auto avg = [&](auto f) { float a = 0; for (size_t i = 0; i < w.size(); i++) if (w[i] > 0) a += w[i] / sum * f(st[i]); return a; };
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

    // Tempo: a mean on the musical scale, where double time counts as the same speed.
    const Style& lead = st[(size_t)o.lead];
    Rng tr(combine(seed, 11));
    float lg = 0;
    std::vector<float> rate(w.size(), 1.f);
    for (size_t i = 0; i < w.size(); i++) if (w[i] > 0) { rate[i] = fold(st[i].bpm / lead.bpm); lg += w[i] / sum * std::log2(st[i].bpm * rate[i]); }
    float u = plain ? 0.f : tr.gauss() * 0.33f;
    o.bpm = std::exp2(lg);
    float span = u > 0 ? lead.bpmHi / lead.bpm : lead.bpm / lead.bpmLo;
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
    // A guest style lends a whole part without voting on the mix, tempo or form.
    // Missing layers stay silent, including those the automatic fallbacks filled.
    for (int part = 0; part < BandCount; part++) {
        int i = s.band[part];
        if (i < 0 || i >= (int)st.size() || !supportsBandPart(st[(size_t)i], (BandPart)part)) continue;
        const Style& guest = st[(size_t)i];
        o.locked[part] = true;
        for (int r = 0; r < RoleCount; r++) if (roleBand[r] == part) {
            o.src[r] = guest.has((Role)r) ? i : -1;
            o.stretch[r] = fold(guest.bpm / lead.bpm);
        }
    }
    if (s.rhythm == HalfTime) for (int r : {RKick, RSnare}) o.stretch[r] = std::min(2.f, o.stretch[r] * 2.f);
    return o;
}

int Composer::choosePatch(const Settings& s, const Spec& sp, Role r, uint64_t seed, int avoid, std::string* bank) {
    auto& P = patches();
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
    if (sp.src[r] >= 0) for (auto& x : styles()[(size_t)sp.src[r]].part[r].patches) add(x.patch, x.w, (uint64_t)sp.src[r]);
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
    if ((s.families || ac >= 0) && sp.src[r] >= 0) for (auto& a : alts) if (a.r == r) {
        std::string_view v(a.ids);
        while (!v.empty()) { size_t e = v.find(' '); int i = patchIndex(v.substr(0, e)); if (i >= 0) add(i, 0.05f, 9999); v = e == v.npos ? "" : v.substr(e + 1); }
    }
    if (lot.winner < 0) return -1;
    int p = ids[(size_t)lot.winner];
    if (bank) *bank = P[(size_t)p].bank ? P[(size_t)p].bank : "";
    return p;
}

static std::string chooseKit(const Settings& s, int style, uint64_t seed, const char* salt) {
    Lottery lot(combine(seed, hashStr(salt)));
    std::vector<std::string> ids;
    auto add = [&](const std::string& id, float w) {
        float a = id.rfind("kit_", 0) == 0 ? 1.f : 0.f;
        if (s.traits[Acoustic] >= 0) { float d = (a - s.traits[Acoustic]) / 0.45f; w *= std::exp(-d * d) + 0.0002f; }
        ids.push_back(id);
        lot.add(hashStr(id), w);
    };
    for (auto& k : styles()[(size_t)style].kits) add(k.id, k.w);
    if (s.traits[Acoustic] >= 0) { add("kit_rock", 0.05f); add("909", 0.05f); }
    std::string id = lot.winner < 0 ? "kit_rock" : ids[(size_t)lot.winner];
    return id.rfind("kit_", 0) == 0 ? id : "syn:" + id + ":" + std::to_string(seed % 997 + 1);
}

void Composer::setSlot(BarOut& o, int chan, int patch, const std::string& bank, float gainDb) {
    Slot& s = slots[chan];
    s.planned = patch;  // the score is independent of how fast the sample bank becomes available
    gainDb += kTweak[chan];
    if (generation >= EnsembleGeneration) {
        // A loud backbeat can bury the tune, especially over electronic kits.
        float drive = clamp01((spec.traits[Energy] + spec.traits[Dance] - 0.8f) * 1.4f);
        if (chan == CKick || chan == CSnare) gainDb -= 2.5f * drive;
        if (chan == CLead) gainDb += 1.5f * drive + (bank.empty() && patch == patchIndex("voice_ooh") ? 1.5f : 0.f);
    }
    if (patch >= 0 && s.on && s.patch == patch && s.bank == bank) {
        if (std::fabs(gainDb - s.gain) > 0.6f) { s.gain = gainDb; o.autos.push_back({0, chan, AutoKind::Gain, gainDb, 4}); }
        return;
    }
    if (patch >= 0 && !bank.empty() && ready && !ready(bank)) { if (s.on) return; }  // keep the old instrument until the new one is loaded
    s.on = patch >= 0;
    if (!s.on) { s.patch = -1; s.bank.clear(); return; }       // a previous kit must not affect clap routing
    s.side ^= 1;
    s.gain = gainDb;
    s.patch = patch;
    s.bank = bank;
    const Patch& p = patches()[(size_t)patch];
    static const float pan[ChanCount] = {0, 0, 0.22f, -0.2f, 0.42f, 0, -0.34f, 0.5f, 0, 0.42f, 0.04f, -0.45f, 0.25f, 0, 0, 0, -0.15f};
    static const float room[ChanCount] = {0.01f, 0.10f, 0.04f, 0.10f, 0.14f, 0, 0.10f, 0.12f, 0.12f, 0.14f, 0.14f, 0.2f, 0.12f, 0, 0.1f, 0.2f, 0.2f};
    ChannelSet c{chan * 2 + s.side, patch, bank, gainDb, pan[chan] * spec.mix[MWide] * 1.25f, p.rev + room[chan], p.dly};
    if (chan == CPad && bank == "strings") c.pan = 0;
    o.sets.push_back(c);
    lastVoicing[chan].clear();
}

// Loudness of the parts against each other; the instruments themselves are levelled by their trim.
float kTweak[ChanCount]{};                                   // tools only: tries another balance
static const float kLevel[ChanCount] = {-3.0f, -4.5f, -12.5f, -12.0f, -12.0f, -7.0f, -7.5f, -11.0f, -13.0f, -12.0f, -5.0f, -13.0f, -9.0f, -30.0f, -13.0f, -9.0f, -9.0f};

void Composer::pickInstruments(BarOut& o, bool all) {
    (void)all;
    auto& P = patches();
    auto kitFor = [&](Role r, const char* salt) { return spec.src[r] < 0 ? std::string() : chooseKit(have, spec.src[r], pieceSeed, salt); };
    int drumsPatch = patchIndex("drums"), percPatch = patchIndex("perc");
    std::string k = kitFor(RKick, "kit"), sn = kitFor(RSnare, spec.src[RSnare] == spec.src[RKick] ? "kit" : "snare"), h = kitFor(RHats, spec.src[RHats] == spec.src[RKick] ? "kit" : "hats");
    setSlot(o, CKick, k.empty() ? -1 : drumsPatch, k, kLevel[CKick] + 20 * std::log10(spec.mix[MKick]));
    setSlot(o, CSnare, sn.empty() ? -1 : drumsPatch, sn, kLevel[CSnare] + 14 * std::log10(spec.mix[MKick]));
    setSlot(o, CHats, h.empty() ? -1 : drumsPatch, h, kLevel[CHats] + 14 * std::log10(spec.mix[MKick]));
    std::string cy = !k.empty() ? k : (!h.empty() ? h : "kit_jazz");
    setSlot(o, CCym, drumsPatch, cy, kLevel[CCym]);
    if (spec.src[RPerc] >= 0) { bool orch = styles()[(size_t)spec.src[RPerc]].percKit == "orch_perc"; setSlot(o, CPerc, orch ? patchIndex("orch_perc") : percPatch, orch ? "orch_perc" : "perc", kLevel[CPerc] + (orch ? 7.f : 0.f)); }
    else setSlot(o, CPerc, percPatch, "perc", kLevel[CPerc]);
    std::string b;
    int comp = -1;
    static const std::pair<Role, int> map[] = {{RBass, CBass}, {RComp, CComp}, {RComp2, CComp2}, {RPad, CPad}, {RArp, CArp}, {RLead, CLead}, {RStab, CStab}};
    for (auto [r, ch] : map) {
        int p = choosePatch(have, spec, r, pieceSeed, comp, &b);
        if (r == RComp) comp = p;
        float g = kLevel[ch];
        if (r == RBass) g += 20 * std::log10(spec.mix[MBass]);
        if (r == RComp && spec.src[RComp] >= 0) g += 2.5f * (styles()[(size_t)spec.src[RComp]].sig[RComp] - 0.6f);
        if (r == RPad && spec.src[RPad] >= 0) g += 4.0f * (styles()[(size_t)spec.src[RPad]].sig[RPad] - 0.4f);
        if (r == RArp && spec.src[RArp] >= 0) g += 4.0f * (styles()[(size_t)spec.src[RArp]].sig[RArp] - 0.4f);
        setSlot(o, ch, p, b, g);
    }
    // The second voice: a warm companion that is not already playing.
    {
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
}

std::vector<std::string> Composer::banks(const Settings& s, uint64_t pieceSeed) {
    std::vector<float> w(styles().size(), 0.f);
    for (auto& [i, x] : s.styles) if (i >= 0 && i < (int)w.size()) w[(size_t)i] += x;
    Composer c(1);
    c.have = c.want = s;
    c.pieceSeed = pieceSeed;
    c.spec = resolve(s, w, pieceSeed);
    BarOut o;
    c.pickInstruments(o, true);
    std::vector<std::string> r;
    for (auto& x : o.sets) if (!x.bank.empty() && std::find(r.begin(), r.end(), x.bank) == r.end()) r.push_back(x.bank);
    return r;
}

}  // namespace mg
