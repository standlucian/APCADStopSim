// StopSimG4Compat: the few Geant4 interfaces that differ between 10.4 and 11.x.
// StopSim builds against both (10.4 stays the reference during the port).
#ifndef StopSimG4Compat_h
#define StopSimG4Compat_h 1

#include "G4Version.hh"

#if G4VERSION_NUMBER >= 1100
#include "G4PhysicsFreeVector.hh"
// 11.0 merged G4LPhysicsFreeVector into G4PhysicsFreeVector (same constructor and PutValues)
using StopSimFreeVector = G4PhysicsFreeVector;
#else
#include "G4LPhysicsFreeVector.hh"
using StopSimFreeVector = G4LPhysicsFreeVector;
#endif

#endif
