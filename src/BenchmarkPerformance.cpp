#include "AnalysisRunner.h"
#include "EventReader.h"
#include "PerformanceTimer.h"

#include <iostream>
#include <string>
#include <vector>

#ifdef USE_OPENMP
#include <omp.h>
#endif

int main(int argc, char** argv) {
    std::string inputFile = "data/simulated_events.root";
    
    if (argc > 1) inputFile = argv[1];
    
    std::cout << "\n=== Performance Benchmark ===" << std::endl;
    std::cout << "Input file: " << inputFile << std::endl;
    
    EventReader reader(inputFile);
    if (!reader.isValid()) {
        std::cerr << "Error: Cannot open input file" << std::endl;
        return 1;
    }
    
    unsigned long nEvents = reader.nEvents();
    std::cout << "Events to process: " << nEvents << std::endl;
    
    PerformanceTimer timer;
    
    // Baseline: Single-threaded
    std::cout << "\n--- Single-Threaded Baseline ---" << std::endl;
    HistogramManager histMgrSingle;
    timer.start("single_threaded");
    runSingleThreaded(inputFile, histMgrSingle);
    timer.stop("single_threaded");
    
    double singleTime = timer.elapsed("single_threaded");
    double singleRate = nEvents / singleTime;
    
    std::cout << "Time:       " << singleTime << " s" << std::endl;
    std::cout << "Rate:       " << singleRate << " events/s" << std::endl;
    
#ifdef USE_OPENMP
    // Multi-threaded benchmark
    std::cout << "\n--- Multi-Threaded (OpenMP) ---" << std::endl;
    
    int maxThreads = omp_get_max_threads();
    std::vector<int> threadCounts = {2, 4};
    if (maxThreads >= 8) threadCounts.push_back(8);
    
    for (int nThreads : threadCounts) {
        if (nThreads > maxThreads) continue;
        
        std::cout << "\nThreads: " << nThreads << std::endl;
        
        HistogramManager histMgrMulti;
        std::string label = "threads_" + std::to_string(nThreads);
        timer.start(label);
        runMultiThreaded(inputFile, histMgrMulti, nThreads);
        timer.stop(label);
        
        double multiTime = timer.elapsed(label);
        double multiRate = nEvents / multiTime;
        double speedup = singleTime / multiTime;
        double efficiency = speedup / nThreads * 100.0;
        
        std::cout << "Time:       " << multiTime << " s" << std::endl;
        std::cout << "Rate:       " << multiRate << " events/s" << std::endl;
        std::cout << "Speedup:    " << speedup << "x" << std::endl;
        std::cout << "Efficiency: " << efficiency << "%" << std::endl;
    }
    
    // Summary
    std::cout << "\n=== Performance Summary ===" << std::endl;
    timer.printSummary();
#else
    std::cout << "\nOpenMP not enabled - compile with -fopenmp for parallel benchmarks" << std::endl;
#endif
    
    return 0;
}
