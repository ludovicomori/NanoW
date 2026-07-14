#include "detector.hh"
#include "G4VProcess.hh"        // creator process of the depositing track
#include "G4LogicalVolume.hh"   // birth volume of the depositing track

MySensitiveDetector::MySensitiveDetector(G4String name, MyG4Args *MainArgs) : G4VSensitiveDetector(name)
{
			PassArgs=MainArgs;
		    G4cout << "### Sensitive detector '" << name << "' is being created!" << G4endl;

}

MySensitiveDetector::~MySensitiveDetector()
{
}

G4bool MySensitiveDetector::ProcessHits(G4Step *aStep, G4TouchableHistory *ROhist)
{
	

    // Accessing step information
    G4double edep = aStep->GetTotalEnergyDeposit();
    
    // Only process hits where energy deposition is greater than 0
    if (edep > 0) {
        
        // Get position of the hit
        G4ThreeVector position = aStep->GetPostStepPoint()->GetPosition();
        
        // Get the time of the hit (time at the post step point)
        G4double time = aStep->GetPostStepPoint()->GetGlobalTime();
        
        // Get particle type (the track associated with the step)
        G4Track *track = aStep->GetTrack();
        G4ParticleDefinition *particle = track->GetDefinition();
        G4String particleType = particle->GetParticleName();

        // Origin tags: primary vs secondary, what made it, and WHERE it was born.
        //  parentID==0 -> primary (direct deposit);  >0 -> secondary (delta etc.)
        //  creationVolume distinguishes a wire-born delta from a substrate-born one (cross-talk).
        G4int eventNumber = G4RunManager::GetRunManager()->GetCurrentEvent()->GetEventID();
        G4int parentID = track->GetParentID();
        const G4VProcess* cp = track->GetCreatorProcess();
        G4String creatorProcess = cp ? cp->GetProcessName() : G4String("primary");
        const G4LogicalVolume* originLV = track->GetLogicalVolumeAtVertex();
        G4String creationVolume = originLV ? originLV->GetName() : G4String("unknown");

        PassArgs->AddHitRecord(edep, position, time, particleType,
                               eventNumber, parentID, creatorProcess, creationVolume);

		PassArgs->AddToEnergyByParticleAndEvent(particleType, edep, eventNumber);
		PassArgs->AddCurrentEvtEdep(edep);
		
    }

    
    return true;
}
