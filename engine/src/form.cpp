// Pick a complete musical arc, then adapt it in phrases to the tempo and
// metre. The first song and a skip shorten the intro only after this step.
#include "style.h"

namespace mg {

SongForm Style::arrange(uint64_t seed, float variety, float barsPerMinute) const {
    Rng r(combine(seed, hashStr(id)));
    barsPerMinute = clampf(barsPerMinute, 10.f, 200.f / 3.f);
    bool alternate = !alternatives.empty() && r.chance(std::min(0.82f, variety * 1.65f));
    SongForm plan = alternate ? r.pick(alternatives) : form;

    auto length = [&] {
        int n = 0;
        for (auto& s : plan) n += s.second;
        return n;
    };
    // A blues head and each soloist get all twelve changes, even in a slow
    // five-beat metre. Add or remove a complete turn between the two heads.
    if (id == "blues") {
        while (length() > barsPerMinute * 5.2f && plan.size() > 5) {
            size_t mid = plan.size() / 2;
            if (plan[mid].first == 's' && std::count(plan.begin(), plan.end(), plan[mid]) == 1) --mid;
            plan.erase(plan.begin() + (long)mid);
        }
        while (length() < barsPerMinute * 2) plan.insert(plan.end() - 2, {'s', 12});
        return plan;
    }

    // The first chorus can be a glimpse of a full-length return. A break
    // or solo may breathe for another eight bars. Keep the final payoff.
    if (r.chance(variety)) {
        auto first = std::find(plan.begin(), plan.end(), std::pair{'b', 16});
        if (first != plan.end() && std::find(first + 1, plan.end(), *first) != plan.end()) first->second = 8;
    }
    if (r.chance(variety)) {
        std::vector<size_t> middle;
        for (size_t j = 1; j + 1 < plan.size(); ++j)
            if (std::strchr("sck", plan[j].first) && plan[j].second == 8) middle.push_back(j);
        if (!middle.empty() && length() + 8 <= barsPerMinute * 5.2f) plan[r.pick(middle)].second = 16;
    }

    // Shorten whole phrases before touching the four-bar builds. Only the
    // slowest settings need a four-bar verse. Never split a build from a drop.
    auto resize = [&](int from, int to, const char* sections) {
        auto needed = [&] { return from > to ? length() > barsPerMinute * 5.2f : length() < barsPerMinute * 2; };
        if (!needed()) return;
        std::vector<size_t> choices;
        for (size_t j = 0; j < plan.size(); ++j)
            if (plan[j].second == from && std::strchr(sections, plan[j].first)) choices.push_back(j);
        while (!choices.empty() && needed()) {
            size_t n = variety > 0 ? (size_t)r.i((int)choices.size()) : 0;
            plan[choices[n]].second = to;
            choices.erase(choices.begin() + (long)n);
        }
    };
    resize(32, 16, "s");
    resize(16, 8, "iockspa");
    resize(16, 8, "bd");
    resize(8, 4, "iokcpu");
    resize(8, 4, "as");
    resize(8, 4, "bd");

    // In fast, short metres the old editor repeated the entire body of the
    // song. Let instrumentalists take longer turns instead.
    resize(8, 16, "absd");
    resize(8, 16, "ck");
    resize(16, 24, "sabd");
    // At 200 BPM even 24-bar sections can leave the short ambient and
    // lo-fi forms under two minutes. Bring back the theme before the outro.
    if (length() < barsPerMinute * 2) {
        char theme = plan[plan.size() - 2].first == 'a' ? 'b' : 'a';
        plan.insert(plan.end() - 1, {theme, 16});
    }
    return plan;
}

} // namespace mg
