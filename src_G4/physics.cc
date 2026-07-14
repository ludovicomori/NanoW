#include "physics.hh"

#include "G4EmStandardPhysics.hh"
#include "G4EmStandardPhysics_option4.hh"
#include "G4OpticalPhysics.hh"
#include "G4DecayPhysics.hh"
#include "G4RadioactiveDecayPhysics.hh"
#include "G4StepLimiterPhysics.hh"
#include "G4EmParameters.hh"     // canonical PAI activation
#include "G4ProductionCutsTable.hh"   // lower the cut-table energy floor
#include "G4SystemOfUnits.hh"

#include "G4HadronPhysicsFTFP_BERT.hh"
#include "G4HadronElasticPhysicsXS.hh"
#include "G4IonPhysics.hh"
#include "G4StoppingPhysics.hh"
#include "G4EmExtraPhysics.hh"
#include <cstdlib>

MyPhysicsList::MyPhysicsList()
{
    // Lower the production-cut energy-range FLOOR so a small region cut
    // can convert to a sub-keV threshold (default floor 990 eV; TestEm8 uses 25 eV).
    // Tunable via env NANOW_CUT_EMIN_EV (in eV); default 25 eV. NB: this only has an effect
    // once the production CUT itself is small enough to reach the floor (see NANOW_WIRE_CUT_UM).
    const char* eminEnv = std::getenv("NANOW_CUT_EMIN_EV");
    G4double emin = (eminEnv && eminEnv[0]) ? atof(eminEnv)*eV : 25.*eV;
    G4ProductionCutsTable::GetProductionCutsTable()->SetEnergyRange(emin, 100.*TeV);
    G4cout << " ### production-cut energy-range floor = " << emin/eV << " eV" << G4endl;

    const char* e = std::getenv("NANOW_PHYS");
    fMode = e ? G4String(e) : G4String("option4");   // default to option4 now
    G4cout << " ### NanoW physics mode: " << fMode << G4endl;

    if (fMode == "standard")
        RegisterPhysics(new G4EmStandardPhysics());          // original
    else
        RegisterPhysics(new G4EmStandardPhysics_option4());  // "option4" and "pai"

    if (fMode == "pai" || fMode == "pai_photon") {
        // PAI is layered ON TOP of the option4 base above: it overrides the IONISATION
        // energy-loss model ONLY inside WireRegion. option4 still governs everything else.
        G4String paiType = (fMode == "pai_photon") ? "pai_photon" : "pai";
        G4EmParameters::Instance()->AddPAIModel("all", "WireRegion", paiType);
        G4cout << " ### " << paiType << " model in region 'WireRegion' (on option4 base)" << G4endl;
    }

    RegisterPhysics(new G4OpticalPhysics());
    RegisterPhysics(new G4DecayPhysics());
    RegisterPhysics(new G4RadioactiveDecayPhysics());
    // NOTE: dropped G4EmLivermorePhysics -- overlaps/conflicts with option4's low-E models.

    //   Hadronic physics (OFF by default -> keeps EM-only studies unchanged).
    //   NANOW_HADRONIC=on : add FTFP_BERT inelastic + elastic(XS) + ion + stopping, and
    //   G4EmExtraPhysics with muon photonuclear ON (completes the muon radiative budget;
    //   brems/pair are already in option4). REQUIRED for realistic pion beams.
    const char* had = std::getenv("NANOW_HADRONIC");
    if (had && (G4String(had) == "on" || G4String(had) == "1")) {
        RegisterPhysics(new G4HadronPhysicsFTFP_BERT());
        RegisterPhysics(new G4HadronElasticPhysicsXS());
        RegisterPhysics(new G4StoppingPhysics());
        RegisterPhysics(new G4IonPhysics());
        G4EmExtraPhysics* extra = new G4EmExtraPhysics();
        extra->MuonNuclear(true);   // muon photonuclear (needs hadronic final-state models)
        RegisterPhysics(extra);
        G4cout << " ### HADRONIC enabled: FTFP_BERT + elasticXS + ion + stopping + muNuclear"
               << G4endl;
    }

    G4StepLimiterPhysics* stepLimitPhys = new G4StepLimiterPhysics();
    stepLimitPhys->SetApplyToAll(true);
    RegisterPhysics(stepLimitPhys);
    G4cout << " ### Finish Define Physics" << G4endl;
}

MyPhysicsList::~MyPhysicsList()
{}
