#include <TFile.h>
#include <TLorentzVector.h>
#include <TTree.h>
#include <TRandom3.h>
#include <iostream>
#include <cmath>
#include <utility>

/**
 * @brief Generates simulated LHC collision events
 * 
 * Creates Z→μμ, tt̄→lepton+jets and multijet events with simplified physics.
 */

// Masses and widths in GeV
static constexpr double Z_MASS = 91.2, Z_WIDTH = 2.5;
static constexpr double W_MASS = 80.4, W_WIDTH = 2.1;
static constexpr double TOP_MASS = 173.0, TOP_WIDTH = 1.4;
static constexpr double MUON_MASS = 0.105, ELECTRON_MASS = 0.000511;
static constexpr double JET_MASS = 5.0; // Same for every jet

// Fraction by which measured pT is smeared. Simple choices, not a detector's real figures.
static constexpr double LEPTON_RESOLUTION = 0.02;
static constexpr double JET_RESOLUTION = 0.10;

// Event structure matching EventReader
struct EventData {
    ULong64_t eventNumber;
    Int_t nParticles;
    static const int kMaxParticles = 100;
    Float_t particle_pt[kMaxParticles];
    Float_t particle_eta[kMaxParticles];
    Float_t particle_phi[kMaxParticles];
    Float_t particle_mass[kMaxParticles];
    Int_t particle_type[kMaxParticles];
    Int_t particle_charge[kMaxParticles];
    Bool_t particle_isBTagged[kMaxParticles];
};

class EventGenerator {
public:
    EventGenerator(unsigned int seed = 42) : rng_(seed) {}
    
    void generateZEvent(EventData& data, ULong64_t eventNum);
    void generateTopEvent(EventData& data, ULong64_t eventNum);
    void generateBackgroundEvent(EventData& data, ULong64_t eventNum);

private:
    TRandom3 rng_;
    
    void addMuon(EventData& data, double pt, double eta, double phi, int charge);
    void addJet(EventData& data, double pt, double eta, double phi, bool isBJet = false);
    void addElectron(EventData& data, double pt, double eta, double phi, int charge);
    
    // Breit-Wigner mass, restricted to [low, high]
    double sampleMass(double mass, double width, double low, double high);
    TLorentzVector sampleParent(double mass, double pt, double rapidity, double phi);
    // Two-body decay in a random direction in the parent's rest frame, boosted to the lab
    std::pair<TLorentzVector, TLorentzVector> decay(const TLorentzVector& parent, double m1, double m2);
    double smear(double pt, double resolution);

    double sampleZPt();
    double sampleTopPt();
};

void EventGenerator::addMuon(EventData& data, double pt, double eta, double phi, int charge) {
    int idx = data.nParticles++;
    data.particle_pt[idx] = pt;
    data.particle_eta[idx] = eta;
    data.particle_phi[idx] = phi;
    data.particle_mass[idx] = MUON_MASS;
    data.particle_type[idx] = 0; // MUON
    data.particle_charge[idx] = charge;
    data.particle_isBTagged[idx] = false;
}

void EventGenerator::addElectron(EventData& data, double pt, double eta, double phi, int charge) {
    int idx = data.nParticles++;
    data.particle_pt[idx] = pt;
    data.particle_eta[idx] = eta;
    data.particle_phi[idx] = phi;
    data.particle_mass[idx] = ELECTRON_MASS;
    data.particle_type[idx] = 1; // ELECTRON
    data.particle_charge[idx] = charge;
    data.particle_isBTagged[idx] = false;
}

void EventGenerator::addJet(EventData& data, double pt, double eta, double phi, bool isBJet) {
    int idx = data.nParticles++;
    data.particle_pt[idx] = pt;
    data.particle_eta[idx] = eta;
    data.particle_phi[idx] = phi;
    data.particle_mass[idx] = JET_MASS;
    data.particle_type[idx] = isBJet ? 3 : 2; // BJET : JET
    data.particle_charge[idx] = 0;
    data.particle_isBTagged[idx] = isBJet;
}

double EventGenerator::sampleMass(double mass, double width, double low, double high) {
    double m;
    do {
        m = rng_.BreitWigner(mass, width);
    } while (m < low || m > high);
    return m;
}

TLorentzVector EventGenerator::sampleParent(double mass, double pt, double rapidity, double phi) {
    double mt = std::sqrt(mass * mass + pt * pt);
    return {pt * std::cos(phi), pt * std::sin(phi), mt * std::sinh(rapidity), mt * std::cosh(rapidity)};
}

std::pair<TLorentzVector, TLorentzVector> EventGenerator::decay(const TLorentzVector& parent,
                                                                double m1, double m2) {
    double M = parent.M();
    double e1 = (M * M + m1 * m1 - m2 * m2) / (2 * M);
    double p = std::sqrt(e1 * e1 - m1 * m1);
    double x, y, z;
    rng_.Sphere(x, y, z, p);

    TLorentzVector d1(x, y, z, e1), d2(-x, -y, -z, M - e1);
    d1.Boost(parent.BoostVector());
    d2.Boost(parent.BoostVector());
    return {d1, d2};
}

double EventGenerator::smear(double pt, double resolution) {
    return pt * rng_.Gaus(1, resolution);
}

double EventGenerator::sampleZPt() {
    // Simplified Z pT spectrum, always positive
    double pt;
    do {
        pt = rng_.Exp(50.0) + rng_.Gaus(30, 20);
    } while (pt <= 0);
    return pt;
}

double EventGenerator::sampleTopPt() {
    // Top quarks have harder pT spectrum
    double pt;
    do {
        pt = rng_.Exp(100.0) + rng_.Gaus(80, 40);
    } while (pt <= 0);
    return pt;
}

void EventGenerator::generateZEvent(EventData& data, ULong64_t eventNum) {
    data.eventNumber = eventNum;
    data.nParticles = 0;
    
    TLorentzVector z = sampleParent(sampleMass(Z_MASS, Z_WIDTH, 60, 120), sampleZPt(),
                                    rng_.Gaus(0, 1.5), rng_.Uniform(-M_PI, M_PI));
    auto [mu1, mu2] = decay(z, MUON_MASS, MUON_MASS);

    addMuon(data, smear(mu1.Pt(), LEPTON_RESOLUTION), mu1.Eta(), mu1.Phi(), 1);
    addMuon(data, smear(mu2.Pt(), LEPTON_RESOLUTION), mu2.Eta(), mu2.Phi(), -1);
    
    // Add some soft jets (underlying event)
    int nJets = rng_.Poisson(2);
    for (int i = 0; i < nJets && data.nParticles < EventData::kMaxParticles - 5; ++i) {
        double jetPt = rng_.Exp(20.0) + 15.0;
        double jetEta = rng_.Uniform(-4.0, 4.0);
        double jetPhi = rng_.Uniform(-M_PI, M_PI);
        addJet(data, jetPt, jetEta, jetPhi, false);
    }
}

void EventGenerator::generateTopEvent(EventData& data, ULong64_t eventNum) {
    data.eventNumber = eventNum;
    data.nParticles = 0;
    
    // Semi-leptonic ttbar: one top → bW→bℓν, other top → bW→bjj.
    // The two tops recoil against each other in the transverse plane.
    double topPt = sampleTopPt();
    double topPhi = rng_.Uniform(-M_PI, M_PI);
    TLorentzVector lepTop = sampleParent(sampleMass(TOP_MASS, TOP_WIDTH, 150, 196), topPt,
                                         rng_.Gaus(0, 1), topPhi);
    TLorentzVector hadTop = sampleParent(sampleMass(TOP_MASS, TOP_WIDTH, 150, 196), topPt,
                                         rng_.Gaus(0, 1), topPhi + M_PI);

    // Leptonic branch, 50/50 muon or electron. The neutrino is not stored: it is the missing ET.
    bool isMuon = rng_.Uniform() < 0.5;
    int charge = rng_.Uniform() < 0.5 ? 1 : -1;
    auto [bLep, wLep] = decay(lepTop, JET_MASS, sampleMass(W_MASS, W_WIDTH, 60, 100));
    auto [lepton, neutrino] = decay(wLep, isMuon ? MUON_MASS : ELECTRON_MASS, 0);
    double leptonPt = smear(lepton.Pt(), LEPTON_RESOLUTION);
    if (isMuon) {
        addMuon(data, leptonPt, lepton.Eta(), lepton.Phi(), charge);
    } else {
        addElectron(data, leptonPt, lepton.Eta(), lepton.Phi(), charge);
    }
    addJet(data, smear(bLep.Pt(), JET_RESOLUTION), bLep.Eta(), bLep.Phi(), true);

    // Hadronic branch
    auto [bHad, wHad] = decay(hadTop, JET_MASS, sampleMass(W_MASS, W_WIDTH, 60, 100));
    auto [q1, q2] = decay(wHad, JET_MASS, JET_MASS);
    addJet(data, smear(q1.Pt(), JET_RESOLUTION), q1.Eta(), q1.Phi(), false);
    addJet(data, smear(q2.Pt(), JET_RESOLUTION), q2.Eta(), q2.Phi(), false);
    addJet(data, smear(bHad.Pt(), JET_RESOLUTION), bHad.Eta(), bHad.Phi(), true);
    
    // Additional jets (ISR/FSR)
    int nExtraJets = rng_.Poisson(1.5);
    for (int i = 0; i < nExtraJets && data.nParticles < EventData::kMaxParticles - 5; ++i) {
        double jetPt = rng_.Exp(30.0) + 25.0;
        double jetEta = rng_.Uniform(-4.0, 4.0);
        double jetPhi = rng_.Uniform(-M_PI, M_PI);
        // 10% chance of b-jet
        bool isBJet = rng_.Uniform() < 0.1;
        addJet(data, jetPt, jetEta, jetPhi, isBJet);
    }
}

void EventGenerator::generateBackgroundEvent(EventData& data, ULong64_t eventNum) {
    data.eventNumber = eventNum;
    data.nParticles = 0;
    
    // Multijet background - just jets
    int nJets = rng_.Poisson(4.0) + 2;
    for (int i = 0; i < nJets && data.nParticles < EventData::kMaxParticles - 5; ++i) {
        double jetPt = rng_.Exp(40.0) + 30.0;
        double jetEta = rng_.Uniform(-4.0, 4.0);
        double jetPhi = rng_.Uniform(-M_PI, M_PI);
        bool isBJet = rng_.Uniform() < 0.15; // 15% b-tagging rate
        addJet(data, jetPt, jetEta, jetPhi, isBJet);
    }
}

int main(int argc, char** argv) {
    // Parse command line
    int nEvents = 50000;
    std::string outputFile = "data/simulated_events.root";
    
    if (argc > 1) nEvents = std::atoi(argv[1]);
    if (argc > 2) outputFile = argv[2];
    
    std::cout << "Generating " << nEvents << " simulated events..." << std::endl;
    std::cout << "Output file: " << outputFile << std::endl;
    
    // Create output file
    TFile* file = new TFile(outputFile.c_str(), "RECREATE");
    TTree* tree = new TTree("events", "Simulated LHC Events");
    
    EventData data;
    tree->Branch("eventNumber", &data.eventNumber, "eventNumber/l");
    tree->Branch("nParticles", &data.nParticles, "nParticles/I");
    tree->Branch("particle_pt", data.particle_pt, "particle_pt[nParticles]/F");
    tree->Branch("particle_eta", data.particle_eta, "particle_eta[nParticles]/F");
    tree->Branch("particle_phi", data.particle_phi, "particle_phi[nParticles]/F");
    tree->Branch("particle_mass", data.particle_mass, "particle_mass[nParticles]/F");
    tree->Branch("particle_type", data.particle_type, "particle_type[nParticles]/I");
    tree->Branch("particle_charge", data.particle_charge, "particle_charge[nParticles]/I");
    tree->Branch("particle_isBTagged", data.particle_isBTagged, "particle_isBTagged[nParticles]/O");
    
    EventGenerator generator;
    
    // Event composition: 30% Z, 40% ttbar, 30% background
    for (int i = 0; i < nEvents; ++i) {
        double rand = static_cast<double>(i) / nEvents; // Deterministic split
        
        if (rand < 0.30) {
            generator.generateZEvent(data, i);
        } else if (rand < 0.70) {
            generator.generateTopEvent(data, i);
        } else {
            generator.generateBackgroundEvent(data, i);
        }
        
        tree->Fill();
        
        if ((i + 1) % 10000 == 0) {
            std::cout << "  Generated " << (i + 1) << " events" << std::endl;
        }
    }
    
    tree->Write();
    file->Close();
    
    std::cout << "Event generation complete!" << std::endl;
    std::cout << "File written: " << outputFile << std::endl;
    
    delete file;
    return 0;
}