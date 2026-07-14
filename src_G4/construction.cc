#include "construction.hh"
#include "G4Region.hh"   // [lmori 2026-06-15] step-2: WireRegion for PAI model
#include "G4VisAttributes.hh"   // [lmori] colours for headless RayTracer renders
#include "G4Colour.hh"
#include "G4ProductionCuts.hh"  // [lmori 2026-06-17] per-region production cut on WireRegion
#include <cstdlib>       // getenv/atof for NANOW_WIRE_STEP_NM

MyDetectorConstruction::MyDetectorConstruction(MyG4Args *MainArgs)
{
	PassArgs = MainArgs;
	}

MyDetectorConstruction::~MyDetectorConstruction()
{}

void MyDetectorConstruction::ConstructSDandField()
{

}

G4VPhysicalVolume *MyDetectorConstruction::Construct()
{
	//////////////////
	// Materials //
	//////////////////	
 	G4cout<< " ### Starting Material Definition " <<G4endl;    

    G4NistManager *nist = G4NistManager::Instance();

	G4cout<< " ### - Define SiO2" <<G4endl;    
    SiO2 = new G4Material("SiO2", 2.201*g/cm3, 2);
    SiO2->AddElement(nist->FindOrBuildElement("Si"), 1);
    SiO2->AddElement(nist->FindOrBuildElement("O"), 2);
		G4MaterialPropertiesTable *mptSiO2 = new G4MaterialPropertiesTable();
		G4double energySiO2[2] = {1.378*eV, 6.199*eV};
		G4double rindexSiO2[2] = {1.4585, 1.53};
		G4double ABSSiO2[2] = {0.01*mm, 0.01*mm};
		mptSiO2->AddProperty("RINDEX", energySiO2, rindexSiO2, 2);
		//mptSiO2->AddProperty("ABSLENGTH", energySiO2, ABSSiO2, 2);
		SiO2->SetMaterialPropertiesTable(mptSiO2);
		


	G4cout<< " ### - Define Air" <<G4endl;    
    AirMat = nist->FindOrBuildMaterial("G4_AIR");
		G4double energyWorld[2] = {1.378*eV, 6.199*eV};
		G4double rindexWorld[2] = {1.0, 1.0};
		G4MaterialPropertiesTable *mptWorld = new G4MaterialPropertiesTable();
		mptWorld->AddProperty("RINDEX", energyWorld, rindexWorld, 2);
		AirMat->SetMaterialPropertiesTable(mptWorld);
    
	G4cout << " ### - Define Vacuum" << G4endl;    
	G4Material* VacuumMat = nist->FindOrBuildMaterial("G4_Galactic");

	// For a vacuum, you may want to define properties like the refractive index (which is typically 1 for vacuum).
	G4double energyVacuum[2] = {1.378*eV, 6.199*eV}; 
	G4double rindexVacuum[2] = {1.0, 1.0};  // Refractive index for vacuum is 1
	G4MaterialPropertiesTable* mptVacuum = new G4MaterialPropertiesTable();
	mptVacuum->AddProperty("RINDEX", energyVacuum, rindexVacuum, 2);

	// Set the material properties table for the vacuum material
	VacuumMat->SetMaterialPropertiesTable(mptVacuum);

    
	G4cout<< " ### - Define Cu" <<G4endl;    
	CuMat = nist->FindOrBuildMaterial("G4_Cu");
		G4MaterialPropertiesTable *mptCu = new G4MaterialPropertiesTable();
		G4double energyCu[2] = {2*eV, 6*eV};
		G4double rindexCu[2] = {0.7, 1};
		G4double ABSCu[2] = {1.68e-9*m, 1.68e-9*m};
		mptCu->AddProperty("RINDEX", energyCu, ABSCu, 2);
		mptCu->AddProperty("ABSLENGTH", energyCu, ABSCu, 2);
		CuMat->SetMaterialPropertiesTable(mptCu);
	
	G4cout<< " ### - Define Al" <<G4endl;    
	
	// Define Al6061-T6 alloy material
	G4double density_Al6061 = 2.7 * g/cm3; // Approximate density for Al6061-T6

	// Get elemental definitions
	G4Element* elAl = nist->FindOrBuildElement("Al");
	G4Element* elMg = nist->FindOrBuildElement("Mg");
	G4Element* elSi = nist->FindOrBuildElement("Si");
	G4Element* elFe = nist->FindOrBuildElement("Fe");
	G4Element* elCu = nist->FindOrBuildElement("Cu");
	G4Element* elMn = nist->FindOrBuildElement("Mn");
	G4Element* elCr = nist->FindOrBuildElement("Cr");

	// Create material
	AlMat = new G4Material("Al6061-T6", density_Al6061, 7);
	AlMat->AddElement(elAl, 0.979);
	AlMat->AddElement(elMg, 0.01);
	AlMat->AddElement(elSi, 0.006);
	AlMat->AddElement(elFe, 0.0035);
	AlMat->AddElement(elCu, 0.0028);
	AlMat->AddElement(elMn, 0.001);
	AlMat->AddElement(elCr, 0.002);
	
	
		G4MaterialPropertiesTable *mptAl = new G4MaterialPropertiesTable();
	G4double energyAlAbs[2] = {1.55*eV, 6.2*eV}; // same range as PhotonEnergyAl
	G4double absLengthAl[2] = {6.6e-9*m, 6.63e-9*m};

mptAl->AddProperty("ABSLENGTH", energyAlAbs, absLengthAl, 2);

		
const G4int nEntries_Al = 7;

G4double PhotonEnergyAl[nEntries_Al] = {
    1.54980 * eV,
    1.77120 * eV,
    2.06640 * eV,
    2.47968 * eV,
    3.09960 * eV,
    4.13281 * eV,
    6.19921 * eV
};

G4double RefractiveIndexAl[nEntries_Al] = {
    1.62,
    1.61,
    1.60,
    1.59,
    1.56,
    1.52,
    1.48
};

		
		
		G4double ABSAl[2] = {6.6e-9*m, 6.63e-9*m};
		mptAl->AddProperty("RINDEX", PhotonEnergyAl, RefractiveIndexAl, nEntries_Al);
		//mptAl->AddProperty("ABSLENGTH", energyAl, ABSAl, 2);
		AlMat->SetMaterialPropertiesTable(mptAl);
G4cout << " ### - Define Al Optical surface" << G4endl;

const G4int nEntries_Alr = 2;
G4double photonEnergy_Alr[nEntries_Alr] = {1.5*eV, 3.5*eV};  // Must be in increasing order
G4double reflectivity[nEntries_Alr] = {0.995, 0.995};

G4MaterialPropertiesTable* mptAlSurface = new G4MaterialPropertiesTable();
mptAlSurface->AddProperty("REFLECTIVITY", photonEnergy_Alr, reflectivity, nEntries_Alr);
mptAlSurface->AddConstProperty("SPECULARLOBECONSTANT", 1.0, true);
mptAlSurface->AddConstProperty("SPECULARSPIKECONSTANT", 0.0, true);
mptAlSurface->AddConstProperty("BACKSCATTERCONSTANT", 0.0, true);

G4OpticalSurface* AlSurface = new G4OpticalSurface("AlSurface");
AlSurface->SetType(dielectric_metal);
AlSurface->SetFinish(polished);
AlSurface->SetModel(unified);
AlSurface->SetMaterialPropertiesTable(mptAlSurface);

  // https://refractiveindex.info/?shelf=main&book=Si3N4&page=Kischkat
  // https://refractiveindex.info/?shelf=main&book=Si3N4&page=Luke
	G4cout << "### - Define Silicon Nitride (Si3N4)" << G4endl;
	// Define the material using the NIST database or creating a custom material
	G4Material* Si3N4Mat = new G4Material("SiliconNitride", 3.44*g/cm3, 2);
	Si3N4Mat->AddElement(nist->FindOrBuildElement("Si"), 3);
	Si3N4Mat->AddElement(nist->FindOrBuildElement("N"), 4);
	// Define optical properties
	G4MaterialPropertiesTable* mptSi3N4 = new G4MaterialPropertiesTable();
	G4double energySi3N4[2] = {400*eV, 1000*eV}; // Define photon energy range
	//G4double rindexSi3N4[2] = {2.05, 2.05};      // Example refractive index values
	G4double absLengthSi3N4[2] = {4.08*mm, 4.08*mm}; // Absorption length in mm
	// Define photon energies in eV
	
	const G4int numEntries = 10;
	G4double photonEnergy[numEntries] = {
		0.3619*eV, 0.5178*eV, 0.8294*eV, 1.245*eV, 1.712*eV,
		2.18*eV, 2.647*eV, 3.115*eV, 3.79*eV, 4.465*eV
	};

	G4double refractiveIndex[numEntries] = {
		2.1244526847835, 2.0590472271639, 2.0222778887066, 2.0050993473208, 1.9917473810267,
		1.9778699738446, 1.9619062604624, 1.943231277958, 1.9110346794217, 1.8721213170359
	};
	
	// Add properties to the material properties table
	mptSi3N4->AddProperty("RINDEX", photonEnergy, refractiveIndex, numEntries);
	mptSi3N4->AddProperty("ABSLENGTH", energySi3N4, absLengthSi3N4, 2);
	// Assign the properties table to the material
	Si3N4Mat->SetMaterialPropertiesTable(mptSi3N4);
	G4cout << "### - Silicon Nitride (Si3N4) defined" << G4endl;
	

	// Add properties to the material properties table
	mptSi3N4->AddProperty("RINDEX", photonEnergy, refractiveIndex, numEntries);



    
	G4cout<< " ### - Define a-Si" <<G4endl;    
    // Define Amorphous Silicon (a-Si)
    G4double density_aSi = 2.32 * g/cm3;  // Typical density for Amorphous Silicon
    G4Element* Si = nist->FindOrBuildElement("Si");  // Silicon element
    aSiMat = new G4Material("AmorphousSi", density_aSi, 1);
    aSiMat->AddElement(Si, 1);  // 1 Silicon atom
		G4MaterialPropertiesTable *mptSi = new G4MaterialPropertiesTable();
		G4double energySi[2] = {1.378*eV, 6.199*eV};
		G4double rindexSi[2] = {4, 4};
		G4double ABSSi[2] = {0.01*mm, 0.01*mm};
		mptSi->AddProperty("RINDEX", energySi, rindexSi, 2);
		mptSi->AddProperty("ABSLENGTH", energySi, ABSSi, 2);
		aSiMat->SetMaterialPropertiesTable(mptSi);

	G4cout<< " ### - Define WSi" <<G4endl;    
    // Define Tungsten Silicide (WSi)
    G4double density_WSi = 9.3 * g/cm3;  // Approximate density of WSi
    G4Element* W = nist->FindOrBuildElement("W");  // Tungsten element
    WSiMat = new G4Material("WSi", density_WSi, 2);  // 2 elements in WSi
    WSiMat->AddElement(W, 1);  // 1 Tungsten atom
    WSiMat->AddElement(Si, 2); // 2 Silicon atoms
    
		G4MaterialPropertiesTable *mptWSi = new G4MaterialPropertiesTable();
		G4double energyWSi[2] = {1.5*eV, 3*eV};
		G4double rindexWSi[2] = {4, 4};
		mptWSi->AddProperty("RINDEX", energyWSi, rindexWSi, 2);
		WSiMat->SetMaterialPropertiesTable(mptWSi);
    
    G4cout<< " ### Finished Material Definition " <<G4endl;    

	//////////////////
	// Construction //
	//////////////////

	//////////////////
	// World //
	G4double WorldL = 0.127*2.2; //((0.02+0.01+0.02)*2+0.006);
    G4Box *solidWorld = new G4Box("solidWorld", WorldL/2*m, WorldL/2*m, WorldL/2*m);
    //G4Box *solidWorld = new G4Box("solidWorld", ((0.02+0.01+0.02)*2+0.006)*m, ((0.02+0.01+0.02)*2+0.006)*m, ((0.02+0.01+0.02)*2+0.006)*m);

    G4LogicalVolume *logicWorld = new G4LogicalVolume(solidWorld, VacuumMat, "logicWorld");
    G4VPhysicalVolume *physWorld = new G4PVPlacement(0, G4ThreeVector(0., 0., 0.), logicWorld, "physWorld", 0, false, 0, true);

	//////////////////
    // Define the radiator as a cylinder 
    G4double innerRadius = 0.114338 * m;  // Cylinder with no inner radius (solid cylinder)
    G4double outerRadius = 0.114846* m; // Radius of the cylinder
    //innerRadius = 0.05 * m;  // Cylinder with no inner radius (solid cylinder)
    //outerRadius = 0.06* m; // Radius of the cylinder
    
    G4double innerRadiusShield2 = 0.124155 * m;  // Cylinder with no inner radius (solid cylinder)
    G4double outerRadiusShield2 = 0.127* m; // Radius of the cylinder
    
    G4double height = WorldL*m;    // Height of the cylinder
    G4double startAngle = 0.0 * deg; // Starting angle
    G4double spanningAngle = 360.0 * deg; // Full circle
    G4Tubs *solidRadiator = new G4Tubs("solidRadiator", innerRadius, outerRadius, height / 2, startAngle, spanningAngle);
    G4Tubs *solidRadiatorShield2 = new G4Tubs("solidRadiator2", innerRadiusShield2, outerRadiusShield2, height / 2, startAngle, spanningAngle);

    G4LogicalVolume *logicRadiator = new G4LogicalVolume(solidRadiator, AlMat, "logicalRadiator");
    G4LogicalVolume *logicRadiatorShield2 = new G4LogicalVolume(solidRadiatorShield2, AlMat, "logicalRadiator2");

    // Create a rotation matrix to rotate 90 degrees around the Z-axis
    G4RotationMatrix *rotation = new G4RotationMatrix();
    rotation->rotateX(90 * deg); // Rotate 90 degrees around the Y-axis
    // Place the cylinder with the rotation
    G4VPhysicalVolume *physRadiator = new G4PVPlacement(rotation, G4ThreeVector(0., 0., 0. * m), logicRadiator, "physRadiator", logicWorld, false, 0, true);
    G4VPhysicalVolume *physRadiator2 = new G4PVPlacement(rotation, G4ThreeVector(0., 0., 0. * m), logicRadiatorShield2, "physRadiator2", logicWorld, false, 0, true);
/*
// Between World and Radiator 1
new G4LogicalBorderSurface("WorldToRadiatorSurface", physWorld, physRadiator, AlSurface);

// If you want to define also the reverse boundary (Radiator to World), do it too:
new G4LogicalBorderSurface("RadiatorToWorldSurface", physRadiator, physWorld, AlSurface);

// Similarly for RadiatorShield2 if you want:
new G4LogicalBorderSurface("WorldToRadiator2Surface", physWorld, physRadiator2, AlSurface);
new G4LogicalBorderSurface("Radiator2ToWorldSurface", physRadiator2, physWorld, AlSurface);
*/
	//////////////////
	// Copper holder
	solidCu1 = new G4Box("solidCu1", 6*mm/2, 6*mm/2-1*mm, 2*mm/2);
	logicCu1 = new G4LogicalVolume(solidCu1, CuMat, "logicCu1");
	physCu1 = new G4PVPlacement(0,G4ThreeVector(0.,0.,0.),logicCu1,"physCu1",logicWorld,false,0,true);
	solidCu2 = new G4Box("solidCu2", 6*mm/2, 2*mm/2, 6*mm/2);
	logicCu2 = new G4LogicalVolume(solidCu2, CuMat, "logicCu2");
	physCu2 = new G4PVPlacement(0,G4ThreeVector(0,3.,2),logicCu2,"physCu2",logicWorld,false,0,true);
	
	
	G4UserLimits* userLimits = new G4UserLimits();
	userLimits->SetMaxAllowedStep(0.1 * mm);
		
	//////////////////
	// Substrate 
	G4double Sensor_z = -1 *mm;
	G4double Substrate_z = 0.3 * mm;
	G4double Sensor_x = 1 * mm;
	G4double Sensor_y = 1 * mm;
	G4Box *solidsubstrate = new G4Box("solidsubstrate", Sensor_x/2, Sensor_y/2, Substrate_z/2);
	logicsubstrate = new G4LogicalVolume(solidsubstrate, aSiMat, "logicsubstrate");
	logicsubstrate->SetUserLimits(userLimits);
	G4VPhysicalVolume *physsubstrate = new G4PVPlacement(
		0,
		G4ThreeVector(0., 0., Sensor_z-Substrate_z/2),
		logicsubstrate,
		"physsubstrate",
		logicWorld,
		false,
		0,
		true
	);
	
		//////////////////
	// Substrate_SiO2
	G4double Substrate_z_SiO2 = 0.2 * mm;
	G4Box *solidsubstrate_SiO2 = new G4Box("solidsubstrate", Sensor_x/2, Sensor_y/2, Substrate_z_SiO2/2);
	logicsubstrate_SiO2 = new G4LogicalVolume(solidsubstrate_SiO2, SiO2, "logicsubstrate");
	logicsubstrate_SiO2->SetUserLimits(userLimits);
	
	G4VPhysicalVolume *physsubstrate_SiO2 = new G4PVPlacement(
		0,
		G4ThreeVector(0., 0., Sensor_z-Substrate_z-Substrate_z_SiO2/2),
		logicsubstrate_SiO2,
		"physsubstrate",
		logicWorld,
		false,
		0,
		true
	);
	
	//////////////////
	// SiO2 top layer
	G4double SiO2_z = 40 * nm;
	G4Box *solid_SiO2toplayer = new G4Box("solid_SiO2toplayer", Sensor_x*mm/2, Sensor_y*mm/2, SiO2_z*mm/2);
	G4LogicalVolume *logic_SiO2toplayer = new G4LogicalVolume(solid_SiO2toplayer, SiO2, "logic_SiO2toplayer");
	logic_SiO2toplayer->SetUserLimits(userLimits);
	G4VPhysicalVolume *phys_SiO2toplayer = new G4PVPlacement(
		0,
		G4ThreeVector(0., 0., Sensor_z-Substrate_z-SiO2_z/2-Substrate_z_SiO2),
		logic_SiO2toplayer,
		"phys_SiO2toplayer",
		logicWorld,
		false,
		0,
		true
	);

	//////////////////
	// aSi top single layer
	/*
	G4double aSi_z = 3 * nm;
	G4Box *solid_aSitoplayer = new G4Box("solid_aSitoplayer", Sensor_x/2, Sensor_y/2, aSi_z/2);
	G4LogicalVolume *logic_aSitoplayer = new G4LogicalVolume(solid_aSitoplayer, aSiMat, "logic_aSitoplayer");
	G4VPhysicalVolume *phys_aSitoplayer = new G4PVPlacement(
		0,
		G4ThreeVector(0., 0., Sensor_z-Substrate_z-SiO2_z-aSi_z/2),
		logic_aSitoplayer,
		"phys_aSitoplayer",
		logicWorld,
		false,
		0,
		true
	);*/

	//////////////////
	// Sensor
	G4double wire_z = 3 * nm;
	G4double wire_x = Sensor_x*0.9;
	G4double strip_thickness  = 2250 *nm;
	G4double strip_spacing = 1500 *nm;
	/*
	G4Box *solid_sensor = new G4Box("solid_sensor", Sensor_x*0.9/2, Sensor_y*0.9/2, wire_z*mm/2);
	G4LogicalVolume *logic_sensor = new G4LogicalVolume(solid_sensor, WSiMat, "logic_sensor");
	G4VPhysicalVolume *phys_sensor = new G4PVPlacement(
		0,
		G4ThreeVector(0., 0., 0.*mm), // Adjusted to align correctly with aSi layer
		logic_sensor,
		"phys_sensor",
		logic_SiO2toplayer,
		false,
		0,
		true
	);
	*/
	G4int num_strips = 240; // Number of strips
	G4UserLimits* userLimits1 = new G4UserLimits();
	// wire max step is now RUNTIME-selectable via env NANOW_WIRE_STEP_NM
	// (value in nm). Unset/empty => no limit (DBL_MAX). e.g. NANOW_WIRE_STEP_NM=0.05 reproduces
	// the original 0.05nm. Lets us compare with/without a limit with NO rebuild.
	const char* _ws = std::getenv("NANOW_WIRE_STEP_NM");
	G4double _wireStep = (_ws && _ws[0]) ? atof(_ws)*nm : DBL_MAX;
	userLimits1->SetMaxAllowedStep(_wireStep);
	G4cout << " ### wire max allowed step = " << ((_ws && _ws[0]) ? _ws : "none (DBL_MAX)") << " nm" << G4endl;
	
	MySensitiveDetector *sensDet = new MySensitiveDetector("SensitiveDetector",PassArgs);

	G4Region* wireRegion = new G4Region("WireRegion");

	// optional production cut on the wire region, tunable via env
	// NANOW_WIRE_CUT_UM (microns). Unset => inherit the global 1mm cut (so default ~no delta-rays
	// in the film). Small values (e.g. 0.001 = 1nm) let delta-rays be produced & escape the 3nm
	// wire -- but only bites if the cut-table floor is also low enough (see NANOW_CUT_EMIN_EV).
	const char* wcut = std::getenv("NANOW_WIRE_CUT_UM");
	if (wcut && wcut[0]) {
		G4ProductionCuts* pc = new G4ProductionCuts();
		pc->SetProductionCut(atof(wcut)*um);   // same cut for gamma/e-/e+/proton
		wireRegion->SetProductionCuts(pc);
		G4cout << " ### WireRegion production cut = " << wcut << " um" << G4endl;
	}

	for (G4int i = 0; i < num_strips; i++) {
		// Position along y for each strip, considering the thickness and the spacing
		G4double strip_y_pos = -(Sensor_y * 0.9 / 2) + i * (strip_thickness + strip_spacing); 

		// Create a strip solid with specified dimensions
		G4Box *solid_strip = new G4Box("solid_strip_" + std::to_string(i), Sensor_x * 0.9 / 2, strip_thickness / 2, wire_z * mm / 2);
		G4Box *solid_aSistrip = new G4Box("solid_strip_" + std::to_string(i), Sensor_x * 0.9 / 2, strip_thickness / 2, wire_z * mm / 2);

		// Create the logical volume for the strip
		logicDetector = new G4LogicalVolume(solid_strip, WSiMat, "logic_strip_" + std::to_string(i));
		G4LogicalVolume *logic_aSiStrip = new G4LogicalVolume(solid_strip, aSiMat, "logic_strip_" + std::to_string(i));
		
		logicDetector->SetUserLimits(userLimits1);
		logic_aSiStrip->SetUserLimits(userLimits1);
		logicDetector->SetSensitiveDetector(sensDet);
		wireRegion->AddRootLogicalVolume(logicDetector);   // WSi strip -> WireRegion (PAI)

		// Place each strip with translation in the y-axis
		new G4PVPlacement(
			0, // No rotation
			G4ThreeVector(0, strip_y_pos, +SiO2_z/2-wire_z / 2), // Translation in y for each strip
			logicDetector,
			"phys_strip_" + std::to_string(i),
			logic_SiO2toplayer,
			false,
			i, // Unique copy number for each strip
			true
		);
		

		// Place each strip with translation in the y-axis
		new G4PVPlacement(
			0, // No rotation
			G4ThreeVector(0, strip_y_pos, +SiO2_z/2-wire_z-wire_z/2), // Translation in y for each strip
			logic_aSiStrip,
			"phys_aSistrip_" + std::to_string(i),
			logic_SiO2toplayer,
			false,
			i, // Unique copy number for each strip
			true
		);		
	}
	

	
		
	//ConstructSDandField(); 

    // Define step size limit (1 nm)
    //G4double maxStep = 0.1 * nm;
    //G4UserLimits* userLimits = new G4UserLimits(maxStep);
    //logicDetector->SetUserLimits(userLimits);
    
    //maxStep = 0.1 * mm;
    //userLimits = new G4UserLimits(maxStep);
    //logicsubstrate->SetUserLimits(userLimits);
    

    
    
    return physWorld;
}
