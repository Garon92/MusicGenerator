#pragma once
#include <future>

static void testPriority() {
    // Hold the only loader inside an active read while two selections arrive.
    // The test observes the actual read order without timing assumptions.
    const auto sample = readAll(gBank + "/steelpan.mgi");
    std::promise<void> reading, resume;
    auto gate = resume.get_future();
    std::vector<std::string> files;
    BankStore store([&](const std::string& name) {
        files.push_back(name);
        if (files.size() == 1) {
            reading.set_value();
            gate.wait();
        }
        return sample;
    }, 1, 1); // tiny budget exercises pinning of the final selection
    std::shared_ptr<Bank> active;
    std::thread waiter([&] { active = store.wait("active"); });
    reading.get_future().wait();
    store.request("explicit");
    store.need({"old", "shared"});
    store.prioritize({"previous", "shared", "active"});
    store.prioritize({"latest", "shared", "latest"});
    resume.set_value();
    waiter.join();
    store.idle();

    const std::vector<std::string> expected = {
        "active.mgi", "latest.mgi", "shared.mgi", "previous.mgi", "explicit.mgi", "old.mgi"
    };
    CHECK(files == expected, "po změně žánru se nástroje načetly vícekrát nebo ve špatném pořadí");
    CHECK(active && active->name == "active" && !store.failures(), "přerušeno probíhající načítání");
    CHECK(store.get("latest") && store.get("shared"), "nový výběr nezůstal v paměti");
}
