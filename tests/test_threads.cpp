// Single-threaded and multi-threaded runs must fill identical histograms.
#include "AnalysisRunner.h"
#include <iostream>

template <typename Map>
static int differences(const Map& expected, const Map& actual, int nThreads) {
    int bad = 0;
    for (const auto& [name, h] : expected) {
        auto it = actual.find(name);
        double entries = it == actual.end() ? -1 : it->second->GetEntries();
        bool same = entries == h->GetEntries();
        for (int bin = 0; same && bin < h->GetNcells(); ++bin)
            same = h->GetBinContent(bin) == it->second->GetBinContent(bin);
        if (!same) {
            std::cerr << "FAIL " << nThreads << " threads: " << name << " has " << entries
                      << " entries, single-threaded " << h->GetEntries() << "\n";
            ++bad;
        }
    }
    return bad;
}

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "Usage: test_threads events.root\n";
        return 1;
    }
    HistogramManager single;
    runSingleThreaded(argv[1], single);
    if (single.size() == 0 || single.get1D("z_mass")->GetEntries() == 0) {
        std::cerr << "FAIL: the single-threaded run filled nothing\n";
        return 1;
    }

    int bad = 0;
    for (int nThreads : {1, 2, 4, 8}) {
        HistogramManager multi;
        runMultiThreaded(argv[1], multi, nThreads);
        bad += differences(single.all1D(), multi.all1D(), nThreads);
        bad += differences(single.all2D(), multi.all2D(), nThreads);
    }
    std::cout << (bad ? "FAILED" : "All histograms match") << "\n";
    return bad ? 1 : 0;
}
