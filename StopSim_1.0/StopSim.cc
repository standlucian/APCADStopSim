//
// ********************************************************************
// * License and Disclaimer                                           *
// *                                                                  *
// * The  Geant4 software  is  copyright of the Copyright Holders  of *
// * the Geant4 Collaboration.  It is provided  under  the terms  and *
// * conditions of the Geant4 Software License,  included in the file *
// * LICENSE and available at  http://cern.ch/geant4/license .  These *
// * include a list of copyright holders.                             *
// *                                                                  *
// * Neither the authors of this software system, nor their employing *
// * institutes,nor the agencies providing financial support for this *
// * work  make  any representation or  warranty, express or implied, *
// * regarding  this  software system or assume any liability for its *
// * use.  Please see the license in the file  LICENSE  and URL above *
// * for the full disclaimer and the limitation of liability.         *
// *                                                                  *
// * This  code  implementation is the result of  the  scientific and *
// * technical work of the GEANT4 collaboration.                      *
// * By using,  copying,  modifying or  distributing the software (or *
// * any work based  on the software)  you  agree  to acknowledge its *
// * use  in  resulting  scientific  publications,  and indicate your *
// * acceptance of all terms of the Geant4 Software license.          *
// ********************************************************************
//


/// ///////////////////////////////////////////////////////// ///
/// Stopping simulation for contiunous angle StopSim analysis    ///
/// Code version 0.1 BETA                                     ///
/// stahl@ikp.tu-darmstadt.de                                 ///
/// April, 2012                                               ///
/// ///////////////////////////////////////////////////////// ///



#include "G4RunManager.hh"
#include "G4Version.hh"
#if G4VERSION_NUMBER < 1060
#include "G4coutDestination.hh"
#include "G4strstreambuf.hh"
#endif
#include "StopSimEventAction.hh"
#include "StopSimRunControl.hh"
#include "G4UImanager.hh"

#include "StopSimDetectorConstruction.hh"
#include "StopSimPhysicsList.hh"
#include "StopSimRunAction.hh"
#include "StopSimSteppingAction.hh"
#include "StopSimPrimaryGeneratorAction.hh"
#include "StopSimHisto.hh"
#include "Randomize.hh"

#ifdef G4VIS_USE
#include "G4VisExecutive.hh"
#endif

#include "time.h"

int main(int argc,char** argv)
{
  // random seed
  G4long myseed=time(NULL);
  
  CLHEP::HepRandom::setTheSeed(myseed);
  G4cout << "Using random seed : " << CLHEP::HepRandom::getTheSeed() << G4endl;

  // Construct the default run manager
  G4RunManager* runManager = new G4RunManager;
  
  // set mandatory initialization classes
  StopSimDetectorConstruction* Detector = new StopSimDetectorConstruction;
  runManager->SetUserInitialization(Detector);
  StopSimPhysicsList* PhysList = new StopSimPhysicsList;
  
  runManager->SetUserInitialization(PhysList);

  // set mandatory user action class
  StopSimPrimaryGeneratorAction *pga;
  runManager->SetUserAction(pga = new StopSimPrimaryGeneratorAction);
  runManager->SetUserAction(new StopSimRunAction(PhysList, pga, Detector));
  runManager->SetUserAction(StopSimSteppingAction::getInstance()); 
  runManager->SetUserAction(new StopSimEventAction);
  StopSimRunControl::Instance();   // registers /StopSim/run/ commands
  StopSimRunControl::InstallSignalHandlers();
  
  // Creation of the analysis manager
  StopSimHisto* analysis = StopSimHisto::getInstance();
  //avoid compiler message
  if(analysis){};
  
  //t=0 for time measurement
  double t1 = clock();
  
  if (argc==1)   // Define UI session for interactive mode.
    {
      G4cout << "provide macro file as argument!" << G4endl;
    }
#ifdef G4VIS_USE
  // visualization manager
  G4VisManager* visManager = new G4VisExecutive("quiet");
  visManager->Initialize();
#endif

  
  // get the pointer to the User Interface manager 
  G4UImanager* UI = G4UImanager::GetUIpointer();  
  // Batch mode
  G4String command = "/control/execute ";
  G4String fileName = argv[1];
  G4bool macroFailed = false;
#if G4VERSION_NUMBER >= 1060
  UI->ApplyCommand(command+fileName);
  macroFailed = (UI->GetLastReturnCode() != 0);
#else
  // Geant4 10.4 cannot report a failed macro command; G4UIbatch only prints
  // "Batch is interrupted" on G4cerr. Watch for it, so a failed macro gives
  // a non-zero exit status (needed by scripts and APCAD's Run button).
  G4coutDestination watcher;
  watcher.AddCerrTransformer([&macroFailed](G4String& msg) {
    if (msg.find("Batch is interrupted") != std::string::npos) macroFailed = true;
    return true;
  });
  // 10.4 only applies cerr transformers if a cout transformer exists (bug)
  watcher.AddCoutTransformer([](G4String&) { return true; });
  G4coutbuf.SetDestination(&watcher);
  G4cerrbuf.SetDestination(&watcher);
  UI->ApplyCommand(command+fileName);
  G4coutbuf.SetDestination(nullptr);
  G4cerrbuf.SetDestination(nullptr);
#endif
  
  // job termination
#ifdef G4VIS_USE
  delete visManager;
#endif
  StopSimHisto::dispose();
  delete runManager;


G4cout << "Simulation took dT="<<(clock()-t1)/CLOCKS_PER_SEC<<"s"<<G4endl;

  if (macroFailed) {
    G4cerr << "StopSim: macro '" << fileName << "' was interrupted by a failed command" << G4endl;
    return 1;
  }
  return 0;
}








