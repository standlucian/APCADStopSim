/// ****************************************************************
/// ** FILE: GUIsetFeeding.cxx
/// ** provides GUI for feeder definition
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#include "GUIsetFeeding.h"
#include "uiscale.h"
#include "shapeCalculator.h"

  //ordering of the parameters:
  //
  // contribution [percent]
  // lifeteime [ps] , if shortlifed
  // angdist pars, if has own angular distribution
  // E_gamma [keV], if visible

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

SetFeedingFrame::SetFeedingFrame(TGCompositeFrame* cont) : TGVerticalFrame(cont){
    
  InitFriends();
   
  cont->AddFrame(this, new TGLayoutHints(kLHintsExpandX | kLHintsExpandY | kLHintsFillY | kLHintsFillX, 0,0,0,0));
  
      TGHorizontalFrame *HFrame1 = new TGHorizontalFrame(this,UIS(398),UIS(120),kHorizontalFrame);

	  // list box
	  LineSelectList = new TGListBox(HFrame1);
	      LineSelectList->AddEntry("Lineshape of Interest",0);
	      
	      int k=1;
	      for(vector<ContaminantsStruct>::iterator c=fManager3D->GetContVec()->begin(); c < fManager3D->GetContVec()->end(); c++){
		    char tmp[100];
		    if((*c).ShortLived) sprintf(tmp, "Cont %i @ E0=%.2fkeV (short-lived)", k, (*c).parlist.start[0]);
		    else if((*c).LongLived) sprintf(tmp, "Cont %i @ E0=%.2fkeV (long-lived)", k, (*c).parlist.start[0]);
		    else if((*c).Stopped) sprintf(tmp, "Cont %i @ E0=%.2fkeV (stopped)", k, (*c).parlist.start[0]);
		    
		    LineSelectList->AddEntry(tmp, k);
		    k++;
	      }
	      
	      LineSelectList->Resize(UIS(220),UIS(76));
	      LineSelectList->Connect("Selected(Int_t)", "SetFeedingFrame", this, "SelectShape(Int_t)");
// 	      SelectShape(0);

	  HFrame1->AddFrame(LineSelectList, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));

	  // list box
	  FeederSelectList = new TGListBox(HFrame1);
	      FeederSelectList->Resize(UIS(152),UIS(76));
	      FeederSelectList->Connect("Selected(Int_t)", "SetFeedingFrame", this, "SelectFeeder(Int_t)");
	  HFrame1->AddFrame(FeederSelectList, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));

	  // vertical frame
	  TGVerticalFrame *ButtonVFrame1 = new TGVerticalFrame(HFrame1,UIS(90),UIS(48),kVerticalFrame);
	      
	      AddButton = new TGTextButton(ButtonVFrame1,"Add Feeder");
		  AddButton->SetTextJustify(36);
		  AddButton->SetMargins(0,0,0,0);
		  AddButton->SetWrapLength(-1);
		  AddButton->Resize(UIS(68),UIS(20));
		  AddButton->Connect("Clicked()","SetFeedingFrame", this, "AddFeeder()");
	      ButtonVFrame1->AddFrame(AddButton, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
	      
	      RemoveButton = new TGTextButton(ButtonVFrame1,"Remove Feeder");
		  RemoveButton->SetTextJustify(36);
		  RemoveButton->SetMargins(0,0,0,0);
		  RemoveButton->SetWrapLength(-1);
		  RemoveButton->Resize(UIS(86),UIS(20));
		  RemoveButton->Connect("Clicked()","SetFeedingFrame", this, "DeleteFeeder()");
	      ButtonVFrame1->AddFrame(RemoveButton, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));

	  HFrame1->AddFrame(ButtonVFrame1, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));

    this->AddFrame(HFrame1, new TGLayoutHints(kLHintsCenterX | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));

      // "Feeder Properties" group frame
      TGGroupFrame *FeederGFrame = new TGGroupFrame(this,"Feeder Properties");

      // horizontal frame
      TGHorizontalFrame *FeederAttribHFrame1 = new TGHorizontalFrame(FeederGFrame,UIS(612),UIS(23),kHorizontalFrame);
	  
	  TGVerticalFrame *FeederAttribVFrame1 = new TGVerticalFrame(FeederAttribHFrame1,UIS(974),UIS(418),kVerticalFrame);
	  
	      IsVisibleCheck = new TGCheckButton(FeederAttribVFrame1,"Feeding transition is visible in spectrum");
	      IsVisibleCheck->SetTextJustify(36);
	      IsVisibleCheck->SetMargins(0,0,0,0);
	      IsVisibleCheck->SetWrapLength(-1);
 	      IsVisibleCheck->Connect("Clicked()","SetFeedingFrame",this,"ToggleCheck(=0)");
	      FeederAttribVFrame1->AddFrame(IsVisibleCheck, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
	      
	      OwnAngDistCheck = new TGCheckButton(FeederAttribVFrame1,"Feeding transition has own angular distribution");
	      OwnAngDistCheck->SetTextJustify(36);
	      OwnAngDistCheck->SetMargins(0,0,0,0);
	      OwnAngDistCheck->SetWrapLength(-1);
 	      OwnAngDistCheck->Connect("Clicked()","SetFeedingFrame",this,"ToggleCheck(=1)");
	      FeederAttribVFrame1->AddFrame(OwnAngDistCheck, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
	      
	      IsLongLivedCheck = new TGCheckButton(FeederAttribVFrame1,"Feeding transition is long lived");
	      IsLongLivedCheck->SetTextJustify(36);
	      IsLongLivedCheck->SetMargins(0,0,0,0);
	      IsLongLivedCheck->SetWrapLength(-1);
 	      IsLongLivedCheck->Connect("Clicked()","SetFeedingFrame",this,"ToggleCheck(=2)");
	      FeederAttribVFrame1->AddFrame(IsLongLivedCheck, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
	      
	  FeederAttribHFrame1->AddFrame(FeederAttribVFrame1, new TGLayoutHints(kLHintsTop | kLHintsExpandX | kLHintsExpandY,UIS(2),UIS(2),UIS(2),UIS(2)));

	  ApplyButton = new TGTextButton(FeederAttribHFrame1,"Apply",-1);
	  ApplyButton->SetTextJustify(36);
	  ApplyButton->Connect("Clicked()","SetFeedingFrame", this, "ApplyVals()");
	  FeederAttribHFrame1->AddFrame(ApplyButton, new TGLayoutHints(kLHintsNormal));
	  
	  ResetButton = new TGTextButton(FeederAttribHFrame1,"Reset",-1);
	  ResetButton->SetTextJustify(36);
	  ResetButton->Connect("Clicked()","SetFeedingFrame", this, "ResetVals()");
	  FeederAttribHFrame1->AddFrame(ResetButton, new TGLayoutHints(kLHintsNormal));

      FeederGFrame->AddFrame(FeederAttribHFrame1, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));

      // horizontal frame
      FeederParVFrame1 = new TGVerticalFrame(FeederGFrame,UIS(974),UIS(418),kHorizontalFrame);
      
	  // Fit pars section in scrollable VFrame
	  Fit_pars_Can = new TGCanvas(FeederParVFrame1, UIS(100), UIS(100), kFixedSize);
	  FeederParVFrame1->AddFrame(Fit_pars_Can, new TGLayoutHints(kLHintsExpandY | kLHintsExpandX));
	  Fit_pars_VFrame = new TGVerticalFrame(Fit_pars_Can->GetViewPort(), 0, 0);
	  Fit_pars_Can->SetContainer(Fit_pars_VFrame);

      FeederGFrame->AddFrame(FeederParVFrame1, new TGLayoutHints(kLHintsTop | kLHintsExpandX | kLHintsExpandY,UIS(2),UIS(2),UIS(2),UIS(2)));

      FeederGFrame->SetLayoutManager(new TGVerticalLayout(FeederGFrame));
      
   this->AddFrame(FeederGFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsExpandX | kLHintsExpandY,UIS(2),UIS(2),UIS(2),UIS(2)));
    
  MapSubwindows();    
  Layout();
  MapWindow();  
  
  LineSelectList->Select(0);
  SelectShape(0);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

SetFeedingFrame::~SetFeedingFrame(){
    SetCleanup(kDeepCleanup);
    Cleanup();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void SetFeedingFrame::InitFriends(){
    fManager3D = FitManager3D::getInstance();
    sHandler = SessionHandler::getInstance();
    sInfo = sHandler->GetSInfoPointer();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void SetFeedingFrame::SelectShape(Int_t shape){
  FeederSelectList->RemoveAll();
  AddButton->SetEnabled(kTRUE);
  RemoveButton->SetEnabled(kTRUE);
  char tmp[100];
  if(shape==0){	//LOI
    if(fManager3D->GetLOIFeeders()->size() == 0){
      sprintf(tmp, "No Feeders");
      FeederSelectList->AddEntry(tmp, 0);
      
       for(unsigned int i=0; i<Fit_pars_hf.size(); i++){
	    Fit_pars_hf[i]->SetCleanup(kDeepCleanup);
	    Fit_pars_hf[i]->Cleanup();
	}  
	FeederParVFrame1->SetCleanup(kDeepCleanup);
	FeederParVFrame1->Cleanup();
	  
	Fit_pars_hf.clear();
	Fit_pars_val.clear();
	Fit_pars_text.clear();
	
	// Fit pars section in scrollable VFrame
	Fit_pars_Can = new TGCanvas(FeederParVFrame1, UIS(100), UIS(100), kFixedSize);
	FeederParVFrame1->AddFrame(Fit_pars_Can, new TGLayoutHints(kLHintsExpandY | kLHintsExpandX));
	Fit_pars_VFrame = new TGVerticalFrame(Fit_pars_Can->GetViewPort(), 0, 0);
	Fit_pars_Can->SetContainer(Fit_pars_VFrame);
	
	FeederSelectList->Select(-1);
	SelectFeeder(0);
	
	RemoveButton->SetEnabled(kFALSE);
    }else{
      int k=0;
      
      for(vector<FeederStruct>::iterator c=fManager3D->GetLOIFeeders()->begin(); c < fManager3D->GetLOIFeeders()->end(); c++){
		    char tmp[100];
		    sprintf(tmp, "Feeder %i", k+1);
		    
		    FeederSelectList->AddEntry(tmp, k);
		    k++;
      }
      FeederSelectList->Select(fManager3D->GetLOIFeeders()->size()-1);
      SelectFeeder(fManager3D->GetLOIFeeders()->size()-1);
      RemoveButton->SetEnabled(kTRUE);
    }
  }else{  //contaminant
    if(((*(fManager3D->GetContVec()))[shape-1].Stopped)){	//stopped contaminants mustn't have feeders
	  sprintf(tmp, "Stopped Contaminant");
	  FeederSelectList->AddEntry(tmp, 0);
	  AddButton->SetEnabled(kFALSE);
	  RemoveButton->SetEnabled(kFALSE);
	  FeederSelectList->Select(-1);
	  
	  for(unsigned int i=0; i<Fit_pars_hf.size(); i++){
		Fit_pars_hf[i]->SetCleanup(kDeepCleanup);
		Fit_pars_hf[i]->Cleanup();
	  }  
	  FeederParVFrame1->SetCleanup(kDeepCleanup);
	  FeederParVFrame1->Cleanup();
	    
	  Fit_pars_hf.clear();
	  Fit_pars_val.clear();
	  Fit_pars_text.clear();
	    
	  // Fit pars section in scrollable VFrame
	  Fit_pars_Can = new TGCanvas(FeederParVFrame1, UIS(100), UIS(100), kFixedSize);
	  FeederParVFrame1->AddFrame(Fit_pars_Can, new TGLayoutHints(kLHintsExpandY | kLHintsExpandX));
	  Fit_pars_VFrame = new TGVerticalFrame(Fit_pars_Can->GetViewPort(), 0, 0);
	  Fit_pars_Can->SetContainer(Fit_pars_VFrame);
	  FeederSelectList->Select(-1);
	  SelectFeeder(0);
	  RemoveButton->SetEnabled(kFALSE);
    }else{
	if((*(fManager3D->GetContVec()))[shape-1].FeederVec.size() == 0){
	  sprintf(tmp, "No Feeders");
	  FeederSelectList->AddEntry(tmp, 0);
	  FeederSelectList->Select((*(fManager3D->GetContVec()))[shape-1].FeederVec.size()-1);
	  
	  for(unsigned int i=0; i<Fit_pars_hf.size(); i++){
		Fit_pars_hf[i]->SetCleanup(kDeepCleanup);
		Fit_pars_hf[i]->Cleanup();
	    }  
	    FeederParVFrame1->SetCleanup(kDeepCleanup);
	    FeederParVFrame1->Cleanup();
	      
	    Fit_pars_hf.clear();
	    Fit_pars_val.clear();
	    Fit_pars_text.clear();
	    
	    // Fit pars section in scrollable VFrame
	    Fit_pars_Can = new TGCanvas(FeederParVFrame1, UIS(100), UIS(100), kFixedSize);
	    FeederParVFrame1->AddFrame(Fit_pars_Can, new TGLayoutHints(kLHintsExpandY | kLHintsExpandX));
	    Fit_pars_VFrame = new TGVerticalFrame(Fit_pars_Can->GetViewPort(), 0, 0);
	    Fit_pars_Can->SetContainer(Fit_pars_VFrame);
	    FeederSelectList->Select(-1);
	    SelectFeeder(0);
	    RemoveButton->SetEnabled(kFALSE);
	}else{
	  int k=0;
	  
	  for(vector<FeederStruct>::iterator c=(*(fManager3D->GetContVec()))[shape-1].FeederVec.begin(); c <(*(fManager3D->GetContVec()))[shape-1].FeederVec.end(); c++){
			char tmp[100];
			sprintf(tmp, "Feeder %i", k+1);
			
			FeederSelectList->AddEntry(tmp, k);
			k++;
	  }
	  FeederSelectList->Select((*(fManager3D->GetContVec()))[shape-1].FeederVec.size()-1);
	  SelectFeeder((*(fManager3D->GetContVec()))[shape-1].FeederVec.size()-1);
	  RemoveButton->SetEnabled(kTRUE);
	}
    }
  }
  MapSubwindows();    
  Layout();
  MapWindow();  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void SetFeedingFrame::SelectFeeder(Int_t feeder){
  if(LineSelectList->GetSelected()==0){	//LOI selected
    if(feeder < int(fManager3D->GetLOIFeeders()->size())) fStruct =&( (*(fManager3D->GetLOIFeeders()))[feeder]);
    else fStruct = NULL;    
  }else{
    if(feeder < int((*(fManager3D->GetContVec()))[LineSelectList->GetSelected()-1].FeederVec.size())) fStruct = &((*(fManager3D->GetContVec()))[LineSelectList->GetSelected()-1].FeederVec[feeder]);
    else fStruct = NULL;    
  }
    
  if(fStruct){
    IsLongLivedCheck->SetEnabled(kTRUE);
    IsVisibleCheck->SetEnabled(kTRUE);
    OwnAngDistCheck->SetEnabled(kTRUE);
    ApplyButton->SetEnabled(kTRUE);
    ResetButton->SetEnabled(kTRUE);
    
    if(fStruct->IsLongLived && !(IsLongLivedCheck->IsOn())) IsLongLivedCheck->SetState(kButtonDown, kTRUE);
    else if(!(fStruct->IsLongLived) && IsLongLivedCheck->IsOn()) IsLongLivedCheck->SetState(kButtonUp, kTRUE);
    if(fStruct->IsVisible && !(IsVisibleCheck->IsOn())) IsVisibleCheck->SetState(kButtonDown, kTRUE);
    else if(!(fStruct->IsVisible) && IsVisibleCheck->IsOn()) IsVisibleCheck->SetState(kButtonUp, kTRUE);
    if(fStruct->HasOwnAngDist && !(OwnAngDistCheck->IsOn())) OwnAngDistCheck->SetState(kButtonDown, kTRUE);
    else if(!(fStruct->HasOwnAngDist) && OwnAngDistCheck->IsOn()) OwnAngDistCheck->SetState(kButtonUp, kTRUE); 
    
    for(unsigned int i=0; i<Fit_pars_hf.size(); i++){
      Fit_pars_hf[i]->SetCleanup(kDeepCleanup);
      Fit_pars_hf[i]->Cleanup();
    }  
    FeederParVFrame1->SetCleanup(kDeepCleanup);
    FeederParVFrame1->Cleanup();
      
    Fit_pars_hf.clear();
    Fit_pars_val.clear();
    Fit_pars_text.clear();
    
    // Fit pars section in scrollable VFrame
    Fit_pars_Can = new TGCanvas(FeederParVFrame1, UIS(100), UIS(100), kFixedSize);
    FeederParVFrame1->AddFrame(Fit_pars_Can, new TGLayoutHints(kLHintsExpandY | kLHintsExpandX));
    Fit_pars_VFrame = new TGVerticalFrame(Fit_pars_Can->GetViewPort(), 0, 0);
    Fit_pars_Can->SetContainer(Fit_pars_VFrame);
      
    for(int i =0; i < fStruct->npars; i++){
      Fit_pars_hf.push_back(new TGHorizontalFrame(Fit_pars_VFrame));
      Fit_pars_VFrame->AddFrame(Fit_pars_hf[i], new TGLayoutHints(kLHintsFillX|kLHintsExpandX|kLHintsTop,0,UIS(5),0,0));
      Fit_pars_text.push_back(new TGLabel(Fit_pars_hf[i], const_cast<char*>(((fStruct->parDesc)[i]).c_str())));
      Fit_pars_hf[i]->AddFrame(Fit_pars_text[i], new TGLayoutHints(kLHintsLeft|kLHintsCenterY, 0,0,0,0));
                                                            
      Fit_pars_val.push_back(new TGNumberEntryField(Fit_pars_hf[i], -1, fStruct->parlist.start[i] , TGNumberFormat::kNESReal,TGNumberFormat::kNEAAnyNumber));
      Fit_pars_hf[i]->AddFrame(Fit_pars_val[i], new TGLayoutHints(kLHintsRight|kLHintsCenterY,0,0,UIS(5),0));
      Fit_pars_val[i]->Resize(UIS(60), UIS(20));
      Fit_pars_val[i]->SetAlignment(kTextLeft);
    }  
    
    MapSubwindows();    
    Layout();
    MapWindow(); 
    
  }else{
    IsLongLivedCheck->SetEnabled(kFALSE);
    IsVisibleCheck->SetEnabled(kFALSE);
    OwnAngDistCheck->SetEnabled(kFALSE); 
    ApplyButton->SetEnabled(kFALSE);
    ResetButton->SetEnabled(kFALSE);
  }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void SetFeedingFrame::AddFeeder(){
  FeederStruct aFeeder;
  aFeeder.IsLongLived=true;
  aFeeder.IsVisible=false;
  aFeeder.HasOwnAngDist=false;
  aFeeder.npars=1;
  
  //ordering of the parameters:
  //
  // contribution [percent]
  // lifeteime [ps] , if shortlifed
  // angdist pars for fed fraction, if feeder has own angular distribution
  // E_gamma [keV], if visible
  // angdist pars for visible peak, if feeder is visible
  
  
  fManager3D->InitParList(&(aFeeder.parlist), aFeeder.npars);
  
  if(sHandler->GetSInfoPointer()->FeedingInPercent) aFeeder.parDesc.push_back(string("contribution [percent]"));
  else aFeeder.parDesc.push_back(string("contribution [counts]"));
  
  if(LineSelectList->GetSelected()==0){	//LOI selected
    fManager3D->GetLOIFeeders()->push_back(aFeeder);
    
    SelectShape(0);
  }else{	//contaminant selected
    int contNr = LineSelectList->GetSelected();
    (*(fManager3D->GetContVec()))[contNr-1].FeederVec.push_back(aFeeder);
    SelectShape(contNr);
  }
  
  fManager3D->AddNPars(aFeeder.npars);  
  fManager3D->ConstructCommonParList();
  RemoveButton->SetEnabled(kTRUE);
  
  //update ShapeCalculator's feeders
  fManager3D->GetSCalc()->GetFeeders();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void SetFeedingFrame::DeleteFeeder(){
  int feederNo = FeederSelectList->GetSelected();
  
  if(LineSelectList->GetSelected()==0){	//LOI selected
    fManager3D->AddNPars((-1)*(fManager3D->GetLOIFeeders()->begin()+feederNo)->npars);
    fManager3D->GetLOIFeeders()->erase(fManager3D->GetLOIFeeders()->begin()+feederNo);
    if(fManager3D->GetLOIFeeders()->size()==0) RemoveButton->SetEnabled(kFALSE);
  }else{	//contaminant selected
    int contNr = LineSelectList->GetSelected();
      fManager3D->AddNPars((-1)*((*(fManager3D->GetContVec()))[contNr-1].FeederVec.begin()+feederNo)->npars);
     (*(fManager3D->GetContVec()))[contNr-1].FeederVec.erase((*(fManager3D->GetContVec()))[contNr-1].FeederVec.begin()+feederNo);
     if((*(fManager3D->GetContVec()))[contNr-1].FeederVec.size()==0) RemoveButton->SetEnabled(kFALSE);
  }
  
  SelectShape(LineSelectList->GetSelected());
  fManager3D->ConstructCommonParList();  
  
  //update ShapeCalculator's feeders
  fManager3D->GetSCalc()->GetFeeders();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void SetFeedingFrame::ToggleCheck(Int_t sel){
  //sel=0  ->  Toogle visible
  //sel=1  ->  Toggle own ang distribution
  //sel=2  ->  Toggle long lived
  
  
  
  //ordering of the parameters:
  //
  // contribution [percent or absolute]
  // lifeteime [ps] , if shortlifed
  // fed fraction angular distribution parameters, if own AngDist
  // feeder peak E_gamma [keV], if visible
  // feeder peak angular distribution parameters, if visible
  
  bool VisibleWasOn = IsVisibleCheck->IsOn();
  bool LongLivedWasOn = IsLongLivedCheck->IsOn();
  bool AngDistWasOn = OwnAngDistCheck->IsOn();
  if(sel==0) VisibleWasOn = !VisibleWasOn;
  if(sel==1) AngDistWasOn = !AngDistWasOn;
  if(sel==2) LongLivedWasOn = !LongLivedWasOn;
  
  //remember values
  Double_t oldTau=1, oldEGamma=0;
   
  vector<Double_t> OldFedAngDistPars = vector<Double_t>(fManager3D->GetNParsAngDist(), 0);
  vector<Double_t> OldVisAngDistPars = vector<Double_t>(fManager3D->GetNParsAngDist(), 0);
   
  if(Fit_pars_val.size()>1){
      if(!LongLivedWasOn){ //It was not long-lived
	  oldTau = Fit_pars_val[1]->GetNumber();
	if(AngDistWasOn){
	    for(int a=0; a<fManager3D->GetNParsAngDist(); a++) OldFedAngDistPars[a]=Fit_pars_val[2+a]->GetNumber();
	    if(VisibleWasOn){
	      oldEGamma = Fit_pars_val[fManager3D->GetNParsAngDist()+2]->GetNumber();
	      for(int a=0; a<fManager3D->GetNParsAngDist(); a++) OldVisAngDistPars[a]=Fit_pars_val[fManager3D->GetNParsAngDist()+3+a]->GetNumber();
	    }
	}else if(VisibleWasOn){
	  oldEGamma = Fit_pars_val[2]->GetNumber();
	  for(int a=0; a<fManager3D->GetNParsAngDist(); a++) OldVisAngDistPars[a]=Fit_pars_val[2+a]->GetNumber();
	}
      }else{
	if(AngDistWasOn){	//had own ang dist before
	  for(int a=0; a<fManager3D->GetNParsAngDist(); a++) OldFedAngDistPars[a]=Fit_pars_val[1+a]->GetNumber();
	  if(VisibleWasOn){
	    oldEGamma = Fit_pars_val[fManager3D->GetNParsAngDist()+1]->GetNumber();
	    for(int a=0; a<fManager3D->GetNParsAngDist(); a++) OldVisAngDistPars[a]=Fit_pars_val[fManager3D->GetNParsAngDist()+2+a]->GetNumber();
	  }
	}else if(VisibleWasOn){
	  oldEGamma = Fit_pars_val[1]->GetNumber();
	  for(int a=0; a<fManager3D->GetNParsAngDist(); a++) OldVisAngDistPars[a]=Fit_pars_val[2+a]->GetNumber();
	}
      }
  }
  
  vector<char*> par_lbls;
  vector<Double_t> par_vals;
    
  if(Fit_pars_val.size()) par_vals.push_back(Fit_pars_val[0]->GetNumber());
  else par_vals.push_back(0);
  
  if(sHandler->GetSInfoPointer()->FeedingInPercent) par_lbls.push_back((char*) "contribution [percent]");
  else par_lbls.push_back((char*) "contribution [counts]");
  
  //cleanup window
  for(unsigned int i=0; i<Fit_pars_hf.size(); i++){
      Fit_pars_hf[i]->SetCleanup(kDeepCleanup);
      Fit_pars_hf[i]->Cleanup();
  }  
  FeederParVFrame1->SetCleanup(kDeepCleanup);
  FeederParVFrame1->Cleanup();
    
  Fit_pars_hf.clear();
  Fit_pars_val.clear();
  Fit_pars_text.clear();
  
  // Fit pars section in scrollable VFrame
  Fit_pars_Can = new TGCanvas(FeederParVFrame1, UIS(100), UIS(100), kFixedSize);
  FeederParVFrame1->AddFrame(Fit_pars_Can, new TGLayoutHints(kLHintsExpandY | kLHintsExpandX));
  Fit_pars_VFrame = new TGVerticalFrame(Fit_pars_Can->GetViewPort(), 0, 0);
  Fit_pars_Can->SetContainer(Fit_pars_VFrame);
  
  char **name;
  name = new char*[2*fManager3D->GetNParsAngDist()];
  for(int a=0; a<2*fManager3D->GetNParsAngDist(); a++) name[a] = new char[256];
  
  if(!(IsLongLivedCheck->IsOn())){par_lbls.push_back((char*) "lifetime [ps]"); par_vals.push_back(oldTau);}
  if(OwnAngDistCheck->IsOn()){
    for(int a=0; a<fManager3D->GetNParsAngDist(); a++){
      sprintf(name[a], "fed fraction %s", fManager3D->GetParDescriptionAngDist(a));
      par_lbls.push_back(name[a]);
      par_vals.push_back(OldFedAngDistPars[a]);
    }
  }
  if(IsVisibleCheck->IsOn()){
    par_lbls.push_back((char*) "feeder peak E_gamma [keV]"); par_vals.push_back(oldEGamma);
    for(int a=0; a<fManager3D->GetNParsAngDist(); a++){
      sprintf(name[a+fManager3D->GetNParsAngDist()], "feeder peak %s", fManager3D->GetParDescriptionAngDist(a));
      par_lbls.push_back(name[a+fManager3D->GetNParsAngDist()]);
      par_vals.push_back(OldVisAngDistPars[a]);
    }
  }
  
  for(unsigned int i=0; i<par_vals.size(); i++){  
      Fit_pars_hf.push_back(new TGHorizontalFrame(Fit_pars_VFrame));
      Fit_pars_VFrame->AddFrame(Fit_pars_hf[i], new TGLayoutHints(kLHintsFillX|kLHintsExpandX|kLHintsTop,0,UIS(5),0,0));
                                    
        Fit_pars_text.push_back(new TGLabel(Fit_pars_hf[i], par_lbls[i]));
        Fit_pars_hf[i]->AddFrame(Fit_pars_text[i], new TGLayoutHints(kLHintsLeft|kLHintsCenterY, 0,0,0,0));
                                                            
        Fit_pars_val.push_back(new TGNumberEntryField(Fit_pars_hf[i], -1, par_vals[i] , TGNumberFormat::kNESReal,TGNumberFormat::kNEAPositive));
        Fit_pars_hf[i]->AddFrame(Fit_pars_val[i], new TGLayoutHints(kLHintsRight|kLHintsCenterY,0,0,UIS(5),0));
        Fit_pars_val[i]->Resize(UIS(60), UIS(20));
        Fit_pars_val[i]->SetAlignment(kTextLeft);
   }
    
    MapSubwindows();    
    Layout();
    MapWindow();  
    
    for(int a=0; a<2*fManager3D->GetNParsAngDist(); a++) delete[] name[a];
    delete[] name;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void SetFeedingFrame::ApplyVals(){
  
  if(fStruct){
    (*fStruct).IsLongLived = IsLongLivedCheck->IsOn();
    (*fStruct).IsVisible = IsVisibleCheck->IsOn();
    (*fStruct).HasOwnAngDist = OwnAngDistCheck->IsOn();
  }
  
  char **name;
  name = new char*[2*fManager3D->GetNParsAngDist()];
  for(int a=0; a<2*fManager3D->GetNParsAngDist(); a++) name[a] = new char[256];
  
   //set the parameter descriptions
  (*fStruct).parDesc.clear();
  if(sHandler->GetSInfoPointer()->FeedingInPercent) (*fStruct).parDesc.push_back((char*) "contribution [percent]");
  else (*fStruct).parDesc.push_back((char*) "contribution [counts]");
  if(!(fStruct->IsLongLived)){(*fStruct).parDesc.push_back((char*) "lifetime [ps]");}
  if(fStruct->HasOwnAngDist){
    for(int a=0; a<fManager3D->GetNParsAngDist(); a++){
      sprintf(name[a], "fed fraction %s", fManager3D->GetParDescriptionAngDist(a));
      (*fStruct).parDesc.push_back(name[a]);
    }
  }
  if(fStruct->IsVisible){
    (*fStruct).parDesc.push_back((char*) "feeder peak E_gamma [keV]");
    for(int a=0; a<fManager3D->GetNParsAngDist(); a++){
      sprintf(name[a+fManager3D->GetNParsAngDist()], "feeder peak %s", fManager3D->GetParDescriptionAngDist(a));
      (*fStruct).parDesc.push_back(name[a+fManager3D->GetNParsAngDist()]);
    }
  }
  
  //update total number of fit parameters  
  fManager3D->AddNPars((-1)*(fStruct->npars));
  (*fStruct).npars=(*fStruct).parDesc.size();  
  fManager3D->AddNPars(fStruct->npars);
  
  //Re-Set size of parameter arrays
  fManager3D->InitParList(&((*fStruct).parlist), fStruct->npars);
  for(int i=0; i<fStruct->npars; i++){
      
    (*fStruct).parlist.start[i]=Fit_pars_val[i]->GetNumber();
    
  }
  fManager3D->ConstructCommonParList();
  
  //update ShapeCalculator's feeders
  fManager3D->GetSCalc()->GetFeeders();
  
  for(int a=0; a<2*fManager3D->GetNParsAngDist(); a++) delete[] name[a];
  delete[] name;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void SetFeedingFrame::ResetVals(){
  SelectFeeder(FeederSelectList->GetSelected());
}  

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....
