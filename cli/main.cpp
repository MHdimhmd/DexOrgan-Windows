#include "dexorgan/organizer.hpp"
#include "dexorgan/platform.hpp"
#include <iostream>
using namespace dexorgan;
int main(int argc, char** argv) {
    if (argc < 2) { std::cerr << "usage: dexorgan-cli scan|preview [--shortcuts]|apply --approve|undo [--op id]|history\n"; return 2; }
    std::string cmd = argv[1]; bool approve = false, sc = false; long long op = 0;
    for (int i = 2; i < argc; ++i) { std::string a = argv[i]; if (a == "--approve") approve = true; else if (a == "--shortcuts") sc = true; else if (a == "--op" && i + 1 < argc) op = std::stoll(argv[++i]); }
    try {
        auto desk = platform::desktopPath(); auto data = platform::appDataDir();
        fs::create_directories(data);
        History h(data / "history.db");
        auto rec = recoverPending(h);
        if (rec.markedDone + rec.markedFailed) std::cout << "recovered pending: " << rec.markedDone << " done, " << rec.markedFailed << " failed\n";
        ScanOptions opt; opt.includeShortcuts = sc;
        auto rules = CategoryRules::defaults();
        if (cmd == "scan") { for (auto& i : scanDesktop(desk, rules, opt)) std::cout << i.path.filename().u8string() << "\t" << toString(i.status) << "\t" << i.cls.category << "/" << i.cls.subcategory << "\n"; }
        else if (cmd == "preview") { auto p = buildPlan(desk, scanDesktop(desk, rules, opt), opt); p.save(data / "plan.txt"); std::cout << describePlan(p) << "Run 'apply --approve' to execute.\n"; }
        else if (cmd == "apply") {
            Plan p; if (!Plan::load(data / "plan.txt", p)) { std::cerr << "no preview plan; run preview first\n"; return 1; }
            if (!approve) { std::cerr << "refused: pass --approve\n"; return 1; }
            p.approved = true; auto r = applyPlan(p, h); fs::remove(data / "plan.txt");
            for (auto& m : r.messages) std::cout << m << "\n";
            std::cout << "op " << r.opId << ": moved " << r.moved << ", failed " << r.failed << ", skipped " << r.skippedChanged << "\n";
        } else if (cmd == "undo") { auto r = undoOperation(h, op); for (auto& m : r.messages) std::cout << m << "\n"; std::cout << "op " << r.opId << ": restored " << r.restored << "\n"; }
        else if (cmd == "history") { for (auto& o : h.operations()) std::cout << o.id << "\t" << o.created << "\t" << o.status << "\t" << o.moves << " moves\n"; }
        else { std::cerr << "unknown command\n"; return 2; }
    } catch (std::exception& e) { std::cerr << "error: " << e.what() << "\n"; return 1; }
}
