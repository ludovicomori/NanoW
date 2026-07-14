#ifndef PHYSICS_HH
#define PHYSICS_HH

// Modular physics list for the NanoW SMSPD direct-deposition study.
// [lmori 2026-06-15] Step-2: selectable EM physics via env var NANOW_PHYS:
//   "standard" -> G4EmStandardPhysics            (original; ~no thin-film straggling)
//   "option4"  -> G4EmStandardPhysics_option4    (most accurate EM)  [DEFAULT]
//   "pai"      -> option4 base + G4PAIModel on the WSi wire region    (correct thin-film
//                 energy-loss straggling -> proper Landau deposition spectrum)
#include "G4VModularPhysicsList.hh"
#include "globals.hh"

class MyPhysicsList : public G4VModularPhysicsList
{
public:
    MyPhysicsList();
    ~MyPhysicsList();

private:
    G4String fMode;                       // "standard" | "option4" | "pai"
};

#endif
