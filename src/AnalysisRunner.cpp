#include "AnalysisRunner.h"
#include "EventReader.h"
#include "TopAnalysis.h"
#include "ZAnalysis.h"

#include <TROOT.h>
#include <memory>
#include <vector>

#ifdef USE_OPENMP
#include <omp.h>
#endif

void runSingleThreaded(const std::string& inputFile, HistogramManager& histMgr) {
    EventReader reader(inputFile);
    ZAnalysis zAnalysis(histMgr);
    TopAnalysis topAnalysis(histMgr);

    Event event;
    while (reader.nextEvent(event)) {
        zAnalysis.processEvent(event);
        topAnalysis.processEvent(event);
    }
}

void runMultiThreaded(const std::string& inputFile, HistogramManager& histMgr, int nThreads) {
#ifdef USE_OPENMP
    // Each thread opens its own TFile. ROOT's shared state is only locked after this call.
    ROOT::EnableThreadSafety();

    const unsigned long nEvents = EventReader(inputFile).nEvents();

    // Each thread fills its own histograms, so filling needs no locks
    std::vector<HistogramManager> threadHistMgrs(nThreads);
    std::vector<std::unique_ptr<ZAnalysis>> zAnalyses;
    std::vector<std::unique_ptr<TopAnalysis>> topAnalyses;
    for (auto& mgr : threadHistMgrs) {
        zAnalyses.push_back(std::make_unique<ZAnalysis>(mgr));
        topAnalyses.push_back(std::make_unique<TopAnalysis>(mgr));
    }

    #pragma omp parallel num_threads(nThreads)
    {
        int tid = omp_get_thread_num();
        EventReader localReader(inputFile);
        Event event;

        #pragma omp for schedule(dynamic, 1000)
        for (unsigned long i = 0; i < nEvents; ++i) {
            localReader.getEvent(i, event);
            zAnalyses[tid]->processEvent(event);
            topAnalyses[tid]->processEvent(event);
        }
    }

    // Merge the histograms of every thread, including thread 0
    for (const auto& mgr : threadHistMgrs) histMgr.add(mgr);
#else
    (void)nThreads;
    runSingleThreaded(inputFile, histMgr);
#endif
}
