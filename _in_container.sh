# Sourced INSIDE the RISQTutorial.sif container to set up Geant4 11.2.2 + gmsh + ROOT.
# Not meant to be run on the host directly.
export PATH=/opt/geant4-11.2.2/bin:$PATH

# Geant4 11.2.2 physics data (the container default points at the wrong 10.7 data)
_D=/opt/geant4-11.2.2/share/Geant4/data
export G4LEDATA=$_D/G4EMLOW8.5
export G4LEVELGAMMADATA=$_D/PhotonEvaporation5.7
export G4RADIOACTIVEDATA=$_D/RadioactiveDecay5.6
export G4PARTICLEXSDATA=$_D/G4PARTICLEXS4.0
export G4PIIDATA=$_D/G4PII1.3
export G4REALSURFACEDATA=$_D/RealSurface2.2
export G4SAIDXSDATA=$_D/G4SAIDDATA2.0
export G4ABLADATA=$_D/G4ABLA3.3
export G4INCLDATA=$_D/G4INCL1.2
export G4ENSDFSTATEDATA=$_D/G4ENSDFSTATE2.3
export G4NEUTRONHPDATA=$_D/G4NDL4.7.1

# libraries: Geant4, gmsh (gmsh's expected /home/gmsh/lib is stale -> point at /opt)
export LD_LIBRARY_PATH=/opt/geant4-11.2.2/lib:/opt/gmsh-4.11.0-source/gmsh-install/lib:$LD_LIBRARY_PATH
export LIBRARY_PATH=/opt/gmsh-4.11.0-source/gmsh-install/lib:$LIBRARY_PATH
