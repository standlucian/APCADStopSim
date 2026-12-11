// StopSimActionInitialization: creates the user actions.
//
// Multithreaded (Geant4 built with G4MULTITHREADED): every worker thread gets
// its own primary generator, stepping action (with its trace recorder) and
// event action; the master gets the run action, which books, reports and
// writes the output file. Sequential: Build() makes all of them.
#ifndef StopSimActionInitialization_h
#define StopSimActionInitialization_h 1

#include "G4VUserActionInitialization.hh"

class StopSimPhysicsList;
class StopSimDetectorConstruction;

class StopSimActionInitialization : public G4VUserActionInitialization
{
public:
  StopSimActionInitialization(StopSimPhysicsList* pl, StopSimDetectorConstruction* det)
    : fPhysList(pl), fDetector(det) {}

  void Build() const override;
  void BuildForMaster() const override;

private:
  StopSimPhysicsList* fPhysList;
  StopSimDetectorConstruction* fDetector;
};

#endif
