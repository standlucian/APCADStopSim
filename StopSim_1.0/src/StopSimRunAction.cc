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
#include "G4UImanager.hh"
#include "G4VVisManager.hh"
#include "G4ios.hh"
#include "StopSimElStopModel.hh"
#include "StopSimNucStopModel.hh"
#include "G4GeneralParticleSource.hh"
#include "G4TransferReaction.hh"
#include "G4IonTable.hh"
#include "StopSimReport.hh"
#include "StopSimDiagnostics.hh"
#include "StopSimRunControl.hh"

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

StopSimRunAction::StopSimRunAction(StopSimPhysicsList* pList, StopSimPrimaryGeneratorAction* pga, StopSimDetectorConstruction* det)
:PhysList(pList), primary(pga), detector(det)
{
 
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

StopSimRunAction::~StopSimRunAction()
{
  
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

  // which stopping powers will be used: external tables or Geant4 built-in
  std::vector<const G4ParticleDefinition*> ions;
  ions.push_back(primary->GetParticleGun()->GetParticleDefinition());
  if(PhysList->IsTransfer()){
    G4TransferReaction* tr = PhysList->GetTransferClass();
    G4IonTable* it = G4IonTable::GetIonTable();
    ions.push_back(it->GetIon(tr->GetRecoilZ(), tr->GetRecoilA(), 0.));
    ions.push_back(it->GetIon(tr->GetBeamZ()+tr->GetTargetZ()-tr->GetRecoilZ(),
                              tr->GetBeamA()+tr->GetTargetA()-tr->GetRecoilA(), 0.));
  }
  std::vector<const G4Material*> mats(analysis->GetLayerMaterials().begin(), analysis->GetLayerMaterials().end());
  {  // end-of-run diagnostics: traced ion, layers, transfer table
    G4String traced = primary->GetParticleGun()->GetParticleDefinition()->GetParticleName();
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

   G4double BeamE=primary->GetParticleGun()->GetParticleEnergy();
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
   else BeamIon = primary->GetParticleGun()->GetParticleDefinition();
   
   StopSimRunControl::Instance()->EndRun();
   if(PhysList->IsTransfer()){
     G4String rs = PhysList->GetTransferClass()->ReactionSummary();
     StopSimReport::Instance()->SetSection("2 transfer reactions", rs);
     G4cout << rs << G4endl;
   }
   {
     G4String ds = StopSimDiagnostics::Instance()->Summary();
     StopSimReport::Instance()->SetSection("3 end-of-run summary", ds);
     G4cout << ds << G4endl;
   }
   G4cout << StopSimReport::Instance()->EndOfRunReport() << G4endl;

   // Save the histrogramms and trees
   analysis->save(BeamE, BeamIon, PhysList);
   
  
#ifdef G4VIS_USE
  if (G4VVisManager::GetConcreteInstance())
    G4UImanager::GetUIpointer()->ApplyCommand("/vis/show/view");
#endif
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....




