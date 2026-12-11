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
//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

#include "StopSimPhysicsList.hh"
#include "StopSimPhysicsListMessenger.hh"

#include "G4EmStandardPhysics.hh"
#include "G4EmParameters.hh"
#include "G4Version.hh"
#include "G4RegionStore.hh"
#include "G4Region.hh"
#include "G4ProductionCuts.hh"
#include "G4ProcessManager.hh"
#include "G4ParticleTypes.hh"
#include "G4ParticleTable.hh"

#include "G4Gamma.hh"
#include "G4Electron.hh"
#include "G4Positron.hh"

#include "G4UnitsTable.hh"
#include "G4LossTableManager.hh"

//ions
#include "G4hIonisation.hh"
#include "G4ionIonisation.hh"
#include "G4NuclearStopping.hh"
#include "G4hMultipleScattering.hh"

#include "G4InelasticCoulombScattering.hh"
#include "G4TransferReaction.hh"

#include "StopSimStepMax.hh"

#include "StopSimElStopModel.hh"
#include "StopSimNucStopModel.hh"


G4ThreadLocal G4TransferReaction* StopSimPhysicsList::trans = nullptr;
G4ThreadLocal G4InelasticCoulombScattering* StopSimPhysicsList::CoulIn = nullptr;
G4ThreadLocal StopSimElStopModel* StopSimPhysicsList::ionElStopModel = nullptr;
G4ThreadLocal StopSimNucStopModel* StopSimPhysicsList::ionNucStopModel = nullptr;

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

StopSimPhysicsList::StopSimPhysicsList() : G4VModularPhysicsList()
{
  G4LossTableManager::Instance();
  defaultCutValue = 1.*km; //extremely high - prevent production of bremsstrahlung, deleta-rays, ...

  //invoke physics list messenger
  pMessenger = new StopSimPhysicsListMessenger(this);

  SetVerboseLevel(0);

  // set secondary production cuts
  G4ProductionCutsTable::GetProductionCutsTable()->SetEnergyRange(1.*keV,1.5*GeV);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

StopSimPhysicsList::~StopSimPhysicsList()
{
  delete pMessenger;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

void StopSimPhysicsList::SelectPhysicsList(const G4String& name)
{
  if (verboseLevel>1) {
    G4cout << "StopSimPhysicsList::SelectPhysicsList: <" << name << ">" << G4endl;
  }
  if (name == "coulex") {
      use_coulex=true;
      use_transfer=false;
      SelectedList=1;
 } else if (name == "transfer") {
      use_coulex=false;
      use_transfer=true;
      SelectedList=2;
 } else if (name == "noExc") {
      use_coulex=false;
      use_transfer=false;
      SelectedList=3;
  } else{
      G4cout << "StopSimPhysicsList WARNING wrong or unkonwn: <" << name << "> Physics " << G4endl;
  }
  
  G4cout << "Loading Standard EM Processes ";
  if(use_coulex) G4cout << "with Coulomb excitation";
  if(use_transfer)  G4cout << "with arbitrary excitation reaction A+B -> C+D";
  G4cout << G4endl;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

void StopSimPhysicsList::ConstructParticle()
{ 
  // pseudo-particles
  G4Geantino::GeantinoDefinition();
  G4ChargedGeantino::ChargedGeantinoDefinition();
  
  // gamma
  G4Gamma::GammaDefinition();
  
  // leptons
  G4Electron::ElectronDefinition();
  G4Positron::PositronDefinition();
  
  // ions
  G4Proton::ProtonDefinition();
  G4Deuteron::DeuteronDefinition();
  G4Triton::TritonDefinition();
  G4He3::He3Definition();
  G4Alpha::AlphaDefinition();
  G4GenericIon::GenericIonDefinition();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

void StopSimPhysicsList::ConstructProcess()
{
  AddTransportation();
  
  ///processes invoced for multiple particles
  // Coulex
  CoulIn = new G4InelasticCoulombScattering();
  // transfer-reaction
  trans = new G4TransferReaction();
  //multiple scattering for hadrons (deflection)
  G4hMultipleScattering* ionMsc = new G4hMultipleScattering("ionmsc");
  //nuclear stopping
  G4NuclearStopping* ionNucStop = new G4NuclearStopping();
  ionNucStopModel=new StopSimNucStopModel();
  ionNucStop->SetEmModel(new StopSimNucStopWrapper(ionNucStopModel));  // NUCFIX
  //step-limiter
  StopSimStepMax* StepLimiter = new StopSimStepMax();
  
  G4ParticleTable* particleTable = G4ParticleTable::GetParticleTable();
  particleTable->GetIterator()->reset();

  ///processes for each considered particle-type
  while((*particleTable->GetIterator())() ){
    G4ParticleDefinition* particle = particleTable->GetIterator()->value();
    G4ProcessManager* pmanager = particle->GetProcessManager();
    G4String particleName = particle->GetParticleName();
    
    //only transportation for all particles but ions
    
    if (particleName == "GenericIon" ) { 
	//multiple scattering (deflection)
	pmanager->AddProcess(ionMsc, -1, 1,1);
	
	//electronic stopping
	G4ionIonisation* ionElStop = new G4ionIonisation();
	ionElStopModel = new StopSimElStopModel();
	ionElStopModel->SetEnergyLossLimit(0.01);
	ionElStop->SetEmModel(ionElStopModel);
	pmanager->AddProcess(ionElStop, -1, 2, 2);
	
	//nuclear stopping	
	pmanager->AddProcess(ionNucStop, -1, 3,-1);
	
	//Coulex process
	if(use_coulex)pmanager->AddDiscreteProcess(CoulIn);     
       
	//transfer process
	if(use_transfer) pmanager->AddDiscreteProcess(trans);

	//StepLimiter
	pmanager->AddDiscreteProcess(StepLimiter);
        
    } else if (particleName == "alpha" || particleName == "He3") {
      
	//multiple scattering (deflection)
	pmanager->AddProcess(ionMsc, -1, 1,1);
	
	//electronic stopping
	pmanager->AddProcess(new G4ionIonisation(), -1,2,2);
    
	//nuclear stopping
	pmanager->AddProcess(ionNucStop, -1, 3,-1);
	
	//Coulex process
	if(use_coulex)pmanager->AddDiscreteProcess(CoulIn);     
	
	//transfer process
	if(use_transfer) pmanager->AddDiscreteProcess(trans);

	//StepLimiter
	pmanager ->AddDiscreteProcess(StepLimiter);
    } else if (particleName == "proton" || particleName == "deuteron" || particleName == "triton") {

	//multiple scattering (deflection)
	pmanager->AddProcess(ionMsc, -1, 1,1);
	
	//energy loss
	pmanager->AddProcess(new G4hIonisation(), -1,2,2);
	
	//Coulex process
	if(use_coulex)pmanager->AddDiscreteProcess(CoulIn);     
	
	//transfer process
	if(use_transfer) pmanager->AddDiscreteProcess(trans);
    }
  }
  
  /// set options
  // (10.4's G4EmProcessOptions only forwarded these to G4EmParameters; it is gone in 11)
  G4EmParameters* opt = G4EmParameters::Instance();

  // verbosity
  opt->SetVerbose(0);

  // Physics tables
  opt->SetMinEnergy(10*eV);
  opt->SetMaxEnergy(100*GeV);
#if G4VERSION_NUMBER >= 1100
  opt->SetNumberOfBinsPerDecade(51);   // = 10.4's 512 bins over 10 eV - 100 GeV
#else
  opt->SetNumberOfBins(512);           // was SetDEDXBinning(512) and SetLambdaBinning(512)
#endif
  opt->SetLinearLossLimit(0.005);
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

void StopSimPhysicsList::SetCuts()
{
  SetCutValue(defaultCutValue, "gamma");
  SetCutValue(defaultCutValue, "e-");
  SetCutValue(defaultCutValue, "e+");
  
  if (verboseLevel>0) DumpCutValuesTable();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

G4ParticleDefinition* StopSimPhysicsList::GetTransferEjectileDefinition(){
  return GetTransferClass()->GetEjectileDefinition();  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

G4ParticleDefinition* StopSimPhysicsList::GetTransferRecoilDefinition(){
  return GetTransferClass()->GetRecoilDefinition();  
}

