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
//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

#include "StopSimRunAction.hh"
#include "StopSimHisto.hh"
#include "StopSimSteppingAction.hh"
#include "StopSimPhysicsList.hh"

#include "G4Run.hh"
#include "G4Threading.hh"
#ifdef G4MULTITHREADED
#include "G4MTRunManager.hh"
#endif
#include "G4Version.hh"
#include <sstream>
#include <algorithm>
#include <cstdio>
#include "G4UImanager.hh"
#include "G4VVisManager.hh"
#include "G4ios.hh"
#include "StopSimElStopModel.hh"
#include "StopSimNucStopModel.hh"
#include "G4GeneralParticleSource.hh"
#include "G4TransferReaction.hh"
#include "G4InelasticCoulombScattering.hh"
#include "G4IonTable.hh"
#include "StopSimReport.hh"
#include "StopSimDiagnostics.hh"
#include "StopSimRunControl.hh"

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

StopSimRunAction::StopSimRunAction(StopSimPhysicsList* pList, G4GeneralParticleSource* g, StopSimDetectorConstruction* det, G4bool owns)
:PhysList(pList), gun(g), ownsGun(owns), detector(det)
{
 
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

StopSimRunAction::~StopSimRunAction()
{
  if(ownsGun) delete gun;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSimRunAction::BeginOfRunAction(const G4Run* aRun)
{
  // Creation of the analysis
  StopSimHisto* analysis = StopSimHisto::getInstance();
  
  //print DAQ Info
  analysis->PrintInfo();
 
  G4int RunN = aRun->GetRunID();
  
  ElStopModel=PhysList->GetElStopModel();
  NucStopModel=PhysList->GetNucStopModel();
 
   if(RunN==0){
    analysis->book();    
  }
  // read the cross-section table now (after book(): it is also histogrammed);
  // in multithreaded mode the master tracks nothing and would never read it
  if(PhysList->IsTransfer()) PhysList->GetTransferClass()->EnsureTableRead();
  {  // WARNING: Coulex is not tested with multithreading (see G4InelasticCoulombScattering.cc)
    G4int threads = 1;
#ifdef G4MULTITHREADED
    if(G4Threading::IsMultithreadedApplication())
      threads = G4MTRunManager::GetMasterRunManager()->GetNumberOfThreads();
#endif
    if(PhysList->IsCoulex() && threads > 1){
      G4cout << "[StopSim] WARNING: Coulomb excitation may interfere with multithreading ("
             << threads << " threads): CLX/DWEIKO use fixed file names in the working directory"
             << " and are untested with several threads. To be safe: /run/numberOfThreads 1." << G4endl;
      G4ExceptionDescription d;
      d << "Coulomb excitation may interfere with multithreading (" << threads << " threads).\n"
        << "CLX and DWEIKO exchange data through fixed file names in the working directory;\n"
        << "this is not tested with several threads. To be safe, run Coulex on one thread:\n"
        << "/run/numberOfThreads 1 before /run/initialize (APCAD: CPU threads = 1).";
      G4Exception("StopSimRunAction::BeginOfRunAction", "StopSimCoulexMT", JustWarning, d);
    }
  }
  // coulex cross-sections (external programs CLX/DWEIKO) for the beam in each
  // layer: computed here, on this thread, so they are histogrammed; all
  // threads share them
  if(PhysList->IsCoulex())
    PhysList->GetCoulexClass()->PrepareTables(gun->GetParticleDefinition(), analysis->GetLayerMaterials());

  // which stopping powers will be used: external tables or Geant4 built-in
  std::vector<const G4ParticleDefinition*> ions;
  ions.push_back(gun->GetParticleDefinition());
  if(PhysList->IsTransfer()){
    G4TransferReaction* tr = PhysList->GetTransferClass();
    G4IonTable* it = G4IonTable::GetIonTable();
    ions.push_back(it->GetIon(tr->GetRecoilZ(), tr->GetRecoilA(), 0.));
    ions.push_back(it->GetIon(tr->GetBeamZ()+tr->GetTargetZ()-tr->GetRecoilZ(),
                              tr->GetBeamA()+tr->GetTargetA()-tr->GetRecoilA(), 0.));
  }
  std::vector<const G4Material*> mats(analysis->GetLayerMaterials().begin(), analysis->GetLayerMaterials().end());
  {  // end-of-run diagnostics: traced ion, layers, transfer table
    G4String traced = gun->GetParticleDefinition()->GetParticleName();
    if(PhysList->IsTransfer() && ions.size() == 3)   // ions: beam, target-like recoil, beam-like ejectile
      traced = ions[analysis->getTrackBeamlike() ? 2 : 1]->GetParticleName();
    std::vector<StopSimDiagnostics::Layer> layers;
    const auto& lm = analysis->GetLayerMaterials();
    const auto& la = analysis->GetLayerArealDensities();
    for(size_t i=0; i<lm.size() && i<la.size(); i++)
      layers.push_back({lm[i]->GetName(), la[i]/lm[i]->GetDensity()/micrometer});
    StopSimDiagnostics* diag = StopSimDiagnostics::Instance();
    // the transfer table registers itself when it is read (G4TransferReaction::ReadXSecTable)
    diag->BeginRun(analysis->GetTimeRes()/picosecond, traced, analysis->getTrackBeamlike(), layers);
  }
  StopSimReport::Instance()->ResetCounters();
  StopSimRunControl::Instance()->BeginRun(aRun->GetNumberOfEventToBeProcessed());
  if(PhysList->IsTransfer()) PhysList->GetTransferClass()->ResetCounters();
  StopSimReport* rep = StopSimReport::Instance();
  G4String startup = rep->StartupReport(ions, mats);
  G4String handOver = "\n  Hand-over at each table's lowest energy (table vs Geant4 built-in):\n";
  handOver += ElStopModel->HandOverReport() + NucStopModel->HandOverReport();
  handOver += "===============================================================================\n";
  rep->AppendStartup(handOver);
  G4cout << startup << handOver << G4endl;
  if(StopSimRunControl::Instance()->GetPrintBuiltin()){
    // Geant4's own stopping, for comparison with tables / other Geant4 versions
    std::ostringstream os;
    os << "\n================ StopSim: Geant4 built-in dE/dx [MeV/(mg/cm2)] ================\n";
    os << "  Geant4 " << G4Version << "\n";
    const G4double Es[] = {0.001, 0.002, 0.005, 0.01, 0.02, 0.05, 0.1, 0.2, 0.5, 1, 2, 5, 10, 20, 50, 100};
    std::vector<const G4ParticleDefinition*> seen;
    for(const G4ParticleDefinition* ion : ions){
      if(std::find(seen.begin(), seen.end(), ion) != seen.end()) continue;   // e.g. elastic: beam = ejectile
      seen.push_back(ion);
      for(const G4Material* m : mats){
        const G4double unit = m->GetDensity()*MeV*cm2/(0.001*g);
        os << "  " << ion->GetParticleName() << " in " << m->GetName() << "\n";
        os << "    E [MeV]   ";
        for(G4double E : Es) { char b[16]; std::snprintf(b, sizeof b, "%10g", E); os << b; }
        os << "\n    electronic";
        for(G4double E : Es) { char b[16]; std::snprintf(b, sizeof b, "%10.4g", ElStopModel->BuiltinDEDX(m, ion, E*MeV)/unit); os << b; }
        os << "\n    nuclear   ";
        for(G4double E : Es) { char b[16]; std::snprintf(b, sizeof b, "%10.4g", NucStopModel->BuiltinDEDX(m, ion, E*MeV)/unit); os << b; }
        os << "\n";
      }
    }
    os << "===============================================================================\n";
    G4cout << os.str() << G4endl;
  }

#ifdef G4VIS_USE
  if (G4VVisManager::GetConcreteInstance())
    {
      G4UImanager* UI = G4UImanager::GetUIpointer(); 
      UI->ApplyCommand("/vis/clear/view");
      UI->ApplyCommand("/vis/draw/current");
    } 
#endif
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSimRunAction::EndOfRunAction(const G4Run* )
{
   
   //pointer to histogram/analysis class 
   StopSimHisto* analysis = StopSimHisto::getInstance();

   G4double BeamE=gun->GetParticleEnergy();
   G4ParticleDefinition* BeamIon;
   if(PhysList->IsTransfer()){
	if(analysis->getTrackBeamlike()){
		BeamIon = PhysList->GetTransferEjectileDefinition();
		G4cout << "Tracking Beam-like ion, writing information for ion " << BeamIon->GetParticleName() << G4endl;
	}else{
		BeamIon = PhysList->GetTransferRecoilDefinition();
		G4cout << "Tracking Target-like ion, writing information for ion " << BeamIon->GetParticleName() << G4endl;
	}
   }
   else BeamIon = gun->GetParticleDefinition();
   
   // traces of all threads, in event order (trims the run to the reaction target)
   analysis->FinishTraces();
   StopSimRunControl::Instance()->EndRun();
   const long nEvents = StopSimRunControl::Instance()->GetEvents();   // after the trim
   StopSimDiagnostics::Instance()->FinishRun(nEvents);
   if(PhysList->IsTransfer()){
     G4String rs = PhysList->GetTransferClass()->ReactionSummary(nEvents);
     StopSimReport::Instance()->SetSection("2 transfer reactions", rs);
     G4cout << rs << G4endl;
   }
   {
     G4String ds = StopSimDiagnostics::Instance()->Summary();
     StopSimReport::Instance()->SetSection("3 end-of-run summary", ds);
     G4cout << ds << G4endl;
   }
   StopSimReport::Instance()->MergeThreads();
   StopSimReport::Instance()->SetExtraEvents(StopSimRunControl::Instance()->GetTrimmedEvents());
   G4cout << StopSimReport::Instance()->EndOfRunReport() << G4endl;

   // Save the histrogramms and trees
   analysis->save(BeamE, BeamIon, PhysList);
   
  
#ifdef G4VIS_USE
  if (G4VVisManager::GetConcreteInstance())
    G4UImanager::GetUIpointer()->ApplyCommand("/vis/show/view");
#endif
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....




