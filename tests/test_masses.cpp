// The reconstructed masses must peak where the generator puts them.
#include "AnalysisRunner.h"
#include <TF1.h>
#include <cmath>
#include <iostream>

static bool peaksAt(HistogramManager& histMgr, const char* name, double expected,
                    double tolerance, double fitHalfWidth) {
    TH1F* h = histMgr.get1D(name);
    TF1 gaus("peak", "gaus", expected - fitHalfWidth, expected + fitHalfWidth);
    gaus.SetParameters(h->GetMaximum(), expected, fitHalfWidth / 2);
    h->Fit(&gaus, "QNR");
    double mostLikely = h->GetBinCenter(h->GetMaximumBin());
    double mean = gaus.GetParameter(1);
    bool ok = h->GetEntries() > 1000 && std::abs(mean - expected) < tolerance &&
              std::abs(mostLikely - expected) < tolerance + h->GetBinWidth(1);
    std::cout << (ok ? "ok   " : "FAIL ") << name << ": " << h->GetEntries()
              << " entries, highest bin at " << mostLikely << " GeV, fitted mean " << mean
              << " +- " << gaus.GetParError(1) << " GeV, width " << std::abs(gaus.GetParameter(2))
              << " GeV, expected " << expected << "\n";
    return ok;
}

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "Usage: test_masses events.root\n";
        return 1;
    }
    HistogramManager histMgr;
    runSingleThreaded(argv[1], histMgr);
    bool ok = peaksAt(histMgr, "z_mass", 91.2, 0.5, 6);
    ok &= peaksAt(histMgr, "top_hadronic_mass", 173.0, 4, 25);
    return ok ? 0 : 1;
}
