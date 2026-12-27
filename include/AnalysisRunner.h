#ifndef ANALYSIS_RUNNER_H
#define ANALYSIS_RUNNER_H

#include "HistogramManager.h"
#include <string>

// Run the Z and top analyses over every event in inputFile and fill histMgr,
// which must be empty. Both functions produce the same histograms.
void runSingleThreaded(const std::string& inputFile, HistogramManager& histMgr);
void runMultiThreaded(const std::string& inputFile, HistogramManager& histMgr, int nThreads);

#endif // ANALYSIS_RUNNER_H
