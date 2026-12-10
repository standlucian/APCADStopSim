/// ****************************************************************
/// ** FILE: GUIfitSetup.cxx
/// ** provides GUI for setting fit options
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#include "GUIfitSetup.h"
#include "uiscale.h"


//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

FitSetupFrame::FitSetupFrame(TGCompositeFrame* cont) : TGVerticalFrame(cont){
  
  InitFriends();
   
  cont->AddFrame(this, new TGLayoutHints(kLHintsExpandX | kLHintsExpandY | kLHintsFillY | kLHintsFillX, UIS(5),UIS(5),0,0));
  
	  TGGroupFrame *FeederTreatmentGFrame = new TGGroupFrame(this,"Treatment of Feeder contributions");
	  FeederTreatmentGFrame->SetLayoutManager(new TGHorizontalLayout(FeederTreatmentGFrame));
		    
		FeederPercentButton = new TGRadioButton(FeederTreatmentGFrame,"Feeder contributions given in percent");
		if(sHandler->GetSInfoPointer()->FeedingInPercent){
		  FeederPercentButton->SetState(kButtonDown);
		}else{
		  FeederPercentButton->SetState(kButtonUp);
		}
		FeederPercentButton->Connect("Clicked()","FitSetupFrame",this,"ToggleFeederContrib(=1)");
		FeederTreatmentGFrame->AddFrame(FeederPercentButton, new TGLayoutHints(kLHintsCenterX | kLHintsTop,0,0,UIS(5),0));

		FeederCountsButton = new TGRadioButton(FeederTreatmentGFrame,"Feeder contribution given in counts");
		if(sHandler->GetSInfoPointer()->FeedingInPercent){
		  FeederCountsButton->SetState(kButtonUp);
		}
		else{
		  FeederCountsButton->SetState(kButtonDown);
		} 
		FeederCountsButton->Connect("Clicked()","FitSetupFrame",this,"ToggleFeederContrib(=2)");
		FeederTreatmentGFrame->AddFrame(FeederCountsButton, new TGLayoutHints(kLHintsCenterX | kLHintsTop,0,0,UIS(5),0));      
	  
          this->AddFrame(FeederTreatmentGFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsExpandX,UIS(5),UIS(5),UIS(15),UIS(5)));
	  
	  TGGroupFrame *FitOptionsGFrame = new TGGroupFrame(this,"Fit options");
	  FitOptionsGFrame->SetLayoutManager(new TGVerticalLayout(FitOptionsGFrame));
	  
		TGHorizontalFrame *MachinePrecHF = new TGHorizontalFrame(FitOptionsGFrame,UIS(632),UIS(210),kHorizontalFrame);
		FitOptionsGFrame->AddFrame(MachinePrecHF, new TGLayoutHints(kLHintsFillX | kLHintsExpandX | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
			
			TGLabel* MachinePrecLabel = new TGLabel(MachinePrecHF,"MINUIT machine precision");
			MachinePrecHF->AddFrame(MachinePrecLabel, new TGLayoutHints(kLHintsLeft | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
			
			MachinePrecNumber = new TGNumberEntryField(MachinePrecHF, -1, sHandler->GetSInfoPointer()->MINUITprec , TGNumberFormat::kNESReal,TGNumberFormat::kNEAPositive);
			MachinePrecHF->AddFrame(MachinePrecNumber, new TGLayoutHints(kLHintsRight | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
			
		TGHorizontalFrame *ErrDefHF = new TGHorizontalFrame(FitOptionsGFrame,UIS(632),UIS(210),kHorizontalFrame);
		FitOptionsGFrame->AddFrame(ErrDefHF, new TGLayoutHints(kLHintsFillX | kLHintsExpandX | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
			
			TGLabel* ErrDefLabel = new TGLabel(ErrDefHF,"MINUIT error definition");
			ErrDefHF->AddFrame(ErrDefLabel, new TGLayoutHints(kLHintsLeft | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
			
			ErrDefNumber = new TGNumberEntryField(ErrDefHF, -1, sHandler->GetSInfoPointer()->MINUITerrDef , TGNumberFormat::kNESReal,TGNumberFormat::kNEAPositive);
			ErrDefHF->AddFrame(ErrDefNumber, new TGLayoutHints(kLHintsRight | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
		
		TGHorizontalFrame *TrackHF = new TGHorizontalFrame(FitOptionsGFrame,UIS(632),UIS(210),kHorizontalFrame);
		FitOptionsGFrame->AddFrame(TrackHF, new TGLayoutHints(kLHintsFillX | kLHintsExpandX | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
		
			TrackFitCheck = new TGCheckButton(TrackHF, "During Fitting, track parameter #");
			if(sHandler->GetSInfoPointer()->TrackFit) TrackFitCheck->SetState(kButtonDown, kTRUE);
			else TrackFitCheck->SetState(kButtonUp, kTRUE);
			TrackHF->AddFrame(TrackFitCheck, new TGLayoutHints(kLHintsLeft|kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
		
			TrackParCombo = new TGComboBox(TrackHF,-1,kHorizontalFrame | kSunkenFrame | kDoubleBorder | kOwnBackground);
			TrackParCombo->Resize(UIS(49),UIS(22));
			char numchar[5];
			
			//entry "auto" means tracking the lifetime of the loi transition -> entry -2, corresponding to a value of -1 in the sInfo object
			TrackParCombo->AddEntry("auto", 0);
			for (int i = 1; i <= fManager3D->GetNPars(); i++) {
			  sprintf(numchar, "%i", i);
			  TrackParCombo->AddEntry(numchar, i);
			}
			TrackHF->AddFrame(TrackParCombo, new TGLayoutHints(kLHintsLeft |kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
			
			TrackParCombo->Select(sHandler->GetSInfoPointer()->TrackPar+1);
			
		SimFitAlignCheck = new TGCheckButton(FitOptionsGFrame, "Fit the energy alignment (offsets)");
		if(sHandler->GetSInfoPointer()->SimFitAlignment) SimFitAlignCheck->SetState(kButtonDown, kTRUE);
		else SimFitAlignCheck->SetState(kButtonUp, kTRUE);
		FitOptionsGFrame->AddFrame(SimFitAlignCheck, new TGLayoutHints(kLHintsLeft|kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
			
          this->AddFrame(FitOptionsGFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsExpandX,UIS(5),UIS(5),UIS(10),UIS(5)));
	  
	  
	  TGGroupFrame *NumThreadsGFrame = new TGGroupFrame(this,"Multi-Threading");
	  NumThreadsGFrame->SetLayoutManager(new TGVerticalLayout(NumThreadsGFrame));
          this->AddFrame(NumThreadsGFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsExpandX,UIS(5),UIS(5),0,UIS(5)));
	  
		TGHorizontalFrame* NumThreads_hf = new TGHorizontalFrame(NumThreadsGFrame, UIS(220), UIS(20), kFixedSize);
		NumThreadsGFrame->AddFrame(NumThreads_hf, new TGLayoutHints(kLHintsCenterX | kLHintsExpandX | kLHintsTop, UIS(25),0,UIS(6),0));
		
                          TGLabel* NumThreadsGFrameLabel1 = new TGLabel(NumThreads_hf, (char*)"Number of threads for lineshape calculation: ");
                          NumThreads_hf->AddFrame(NumThreadsGFrameLabel1, new TGLayoutHints(kLHintsLeft|kLHintsTop,0,0,UIS(2),0)); 
			  
                          NumThreads_combo = new TGComboBox(NumThreads_hf, -1,kHorizontalFrame | kSunkenFrame | kDoubleBorder | kOwnBackground);
                          NumThreads_hf->AddFrame(NumThreads_combo, new TGLayoutHints(kLHintsLeft|kLHintsCenterY,0,0,0,0));
			  
			  char tmp[512];
			  
                          for (int i = 1; i<=min(MatrixReader::getInstance()->getNumCores(),fManager3D->GetThetaBins()); i++) {
                                sprintf(tmp, "%i", i);
                                NumThreads_combo->AddEntry(tmp, i);
                          }
                          NumThreads_combo->Resize(UIS(45), UIS(22));			  
                          NumThreads_combo->Select(fManager3D->GetNThreadsFit());			  
                          NumThreads_combo->Connect("Selected(Int_t)", "FitSetupFrame",this,"ApplyNumThreads(Int_t)");
	
	  TGGroupFrame *PGphiGFrame = new TGGroupFrame(this,"Particle-gamma azimuth-angle correlation");
	  PGphiGFrame->SetLayoutManager(new TGVerticalLayout(PGphiGFrame));
	  this->AddFrame(PGphiGFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsExpandX,UIS(5),UIS(5),0,UIS(5)));
	
		TGHorizontalFrame* PGphi_hf = new TGHorizontalFrame(PGphiGFrame, UIS(220), UIS(20), kFixedSize);
		PGphiGFrame->AddFrame(PGphi_hf, new TGLayoutHints(kLHintsCenterX | kLHintsExpandX | kLHintsTop, UIS(25),0,UIS(4),0));
		
			TGLabel* PGphiLabel1 = new TGLabel(PGphi_hf, (char*)"Maximum multipole order: ");
			PGphi_hf->AddFrame(PGphiLabel1, new TGLayoutHints(kLHintsLeft|kLHintsTop,0,0,UIS(2),0)); 
			
			PGphi_combo = new TGComboBox(PGphi_hf, -1,kHorizontalFrame | kSunkenFrame | kDoubleBorder | kOwnBackground);
			PGphi_hf->AddFrame(PGphi_combo, new TGLayoutHints(kLHintsLeft|kLHintsCenterY,0,0,0,0));
			
			PGphi_combo->AddEntry("don't use", 0);
			PGphi_combo->AddEntry("up to l=1", 1);
			PGphi_combo->AddEntry("up to l=2", 2);
			
			PGphi_combo->Resize(UIS(95), UIS(22));			
			PGphi_combo->Select(fManager3D->GetPGphiOrder());	  
			PGphi_combo->Connect("Selected(Int_t)", "FitSetupFrame",this,"ApplyPGphiOrder(Int_t)");
	  
  MapSubwindows();    
  Layout();
  MapWindow();  
         
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

FitSetupFrame::~FitSetupFrame(){
    (*(sHandler->GetSInfoPointer())).TrackPar=TrackParCombo->GetSelected()-1;
    (*(sHandler->GetSInfoPointer())).TrackFit=TrackFitCheck->IsDown();
    fManager3D->SetSimFitAlignment(SimFitAlignCheck->IsDown());
    (*(sHandler->GetSInfoPointer())).MINUITprec=MachinePrecNumber->GetNumber();
    (*(sHandler->GetSInfoPointer())).MINUITerrDef=ErrDefNumber->GetNumber();
    SetCleanup(kDeepCleanup);
    Cleanup();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitSetupFrame::InitFriends(){
  sHandler = SessionHandler::getInstance();
  fManager3D = FitManager3D::getInstance();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitSetupFrame::ToggleFeederContrib(int action){
    if(action==1){
	FeederPercentButton->SetState(kButtonDown);
	FeederCountsButton->SetState(kButtonUp);
	
	if((*(sHandler->GetSInfoPointer())).FeedingInPercent==false){
	    (*(sHandler->GetSInfoPointer())).FeedingInPercent=true;
	    
	    Double_t N0=(fManager3D->GetFitParList()).start[1];
	    
	    // change feeder labels, count events in the LOI
	    for(unsigned int i=0; i<fManager3D->GetLOIFeeders()->size(); i++){
	      (*(fManager3D->GetLOIFeeders()))[i].parDesc[0]=(char*) "contribution [percent]";
	      N0+=(*(fManager3D->GetLOIFeeders()))[i].parlist.start[0];
	    }
	    //set total number of LOI decays
	    (*(fManager3D->GetFitParListPointer())).start[1] = N0;
	    
	    //set feeder fractions
	    for(unsigned int i=0; i<fManager3D->GetLOIFeeders()->size(); i++){
	      (*(fManager3D->GetLOIFeeders()))[i].parlist.start[0] *= (100./N0);
	    }
	    
	    Double_t feederN0;
	    for(vector<ContaminantsStruct>::iterator c= fManager3D->GetContVec()->begin() ; c< fManager3D->GetContVec()->end(); c++){
	      feederN0=(*c).parlist.start[1];
	      for(unsigned int f=0; f<(*c).FeederVec.size(); f++){
		(*c).FeederVec[f].parDesc[0]=(char*) "contribution [percent]";
		feederN0+=(*c).FeederVec[f].parlist.start[0];
	      }
	      
	      for(unsigned int f=0; f<(*c).FeederVec.size(); f++){
		(*c).FeederVec[f].parlist.start[0] *= (100./feederN0);;
	      }
	      
	      (*c).parlist.start[1] = feederN0;
	    }
	    fManager3D->ConstructCommonParList();
	}
    }
    if(action==2){
	FeederPercentButton->SetState(kButtonUp);
	FeederCountsButton->SetState(kButtonDown);
	
	if((*(sHandler->GetSInfoPointer())).FeedingInPercent==true){
	    (*(sHandler->GetSInfoPointer())).FeedingInPercent=false;
	    
	    Double_t unfed=100.;
	    Double_t N0=(fManager3D->GetFitParList()).start[1];
	    
	    // change feeder labels and contribution parameter values
	    for(unsigned int i=0; i<fManager3D->GetLOIFeeders()->size(); i++){
		(*(fManager3D->GetLOIFeeders()))[i].parDesc[0]=(char*) "contribution [counts]";
		unfed -= (*(fManager3D->GetLOIFeeders()))[i].parlist.start[0];(*(fManager3D->GetLOIFeeders()))[i].parlist.start[0]*=(N0/100.);
		
	    }
	    //set unfed number
	    (*(fManager3D->GetFitParListPointer())).start[1] = N0*unfed/100;
	    
	    Double_t feederN0;
	    Double_t feederUnfed;
	    for(vector<ContaminantsStruct>::iterator c= fManager3D->GetContVec()->begin() ; c< fManager3D->GetContVec()->end(); c++){
		feederN0=(*c).parlist.start[1];
		feederUnfed=100.;
		for(unsigned int f=0; f<(*c).FeederVec.size(); f++){
		    (*c).FeederVec[f].parDesc[0]=(char*) "contribution [counts]";
		    feederUnfed -= (*c).FeederVec[f].parlist.start[0];
		    (*c).FeederVec[f].parlist.start[0]*=(feederN0/100.);
		}
		//set unfed number
		(*c).parlist.start[1] = feederN0*feederUnfed/100;
	    }
	    fManager3D->ConstructCommonParList();
	}
    }
}
//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitSetupFrame::ApplyPGphiOrder(int n){
  fManager3D->SetPGphiOrder(n);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitSetupFrame::ApplyNumThreads(int n){
  fManager3D->SetNThreadsFit(n);
}
