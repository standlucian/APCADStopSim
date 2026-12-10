/// ****************************************************************
/// ** FILE: GUIfitFrame.cxx
/// ** provides GUI for performing fits to experimental data
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#include "GUIfitFrame.h"
#include "uiscale.h"

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

FitFrame::FitFrame(const TGWindow* p, TGCompositeFrame* cont) : TGVerticalFrame(cont){
  
  thisTGWindow = p;
  container=cont;
  
  SetCleanup(kNoCleanup);
  
  InitFriends();
  
  fit_stepmax=5000;
  
  HaveExclAngles=false;
  for(int t=0; t<fManager3D->GetThetaBins(); t++){
    if(fManager3D->IsExcluded(t)){
      HaveExclAngles=true;
      break;
    }
  }
  
  //for LOI
  ShapeFixed.push_back(false);
  ShapeFeederFixed.push_back(vector<bool>(fManager3D->GetLOIFeeders()->size(), false));
  
  //for contaminants
  for(unsigned int k=0; k<fManager3D->GetContVec()->size(); k++){
    ShapeFixed.push_back(false);
    ShapeFeederFixed.push_back(vector<bool>((*(fManager3D->GetContVec()))[k].FeederVec.size(), false));
  }
  
  CheckFixed();
  
  for(unsigned int k=0; k<ShapeFixed.size(); k++){
    ShowShape.push_back(!ShapeFixed[k]);
    ShowShapeFeeder.push_back(ShapeFeederFixed[k]);
    for(unsigned int f=0; f<ShapeFeederFixed[k].size(); f++){
      ShowShapeFeeder[k][f]=!ShapeFeederFixed[k][f];
    }
  }
  
  ShowDetPar = !DetParFixed;
  ShowDetParExcl=!HaveExclAngles;
  ShowBG=!BGFixed;
  ShowBGexcl=!HaveExclAngles;
  ShowAlign=!AlignFixed;
  ShowAlignExcl=!HaveExclAngles;
  
  PlotWin = NULL;
  fManager3D->SetFitFramPlotWin(NULL);
  
  cont->AddFrame(this, new TGLayoutHints(kLHintsExpandX | kLHintsExpandY | kLHintsFillY | kLHintsFillX, 0,0,0,0));
  
        Set_pars_gf = new TGGroupFrame(this, new TGString("Use Parameters"));
	Set_pars_gf->SetCleanup(kDeepCleanup);
        AddFrame(Set_pars_gf, new TGLayoutHints(kLHintsLeft| kLHintsFillX | kLHintsExpandX| kLHintsTop,UIS(5),UIS(5),UIS(4),UIS(5)));
        
                Fit_button_frame1 = new TGHorizontalFrame(Set_pars_gf, UIS(120), UIS(150));
		Fit_button_frame1->SetCleanup(kDeepCleanup);
                Set_pars_gf->AddFrame(Fit_button_frame1, new TGLayoutHints(kLHintsExpandX | kLHintsFillX | kLHintsTop,0,0,0,0));
                        
                        Fit_button_apply = new TGTextButton(Fit_button_frame1, "Apply");
                        Fit_button_frame1->AddFrame(Fit_button_apply, new TGLayoutHints(kLHintsExpandX|kLHintsFillX|kLHintsTop,0,0,UIS(5),0));
                        Fit_button_apply->Resize(UIS(150), UIS(25));
			                        
                        Fit_button_reset = new TGTextButton(Fit_button_frame1, "Reset");
                        Fit_button_frame1->AddFrame(Fit_button_reset, new TGLayoutHints(kLHintsExpandX|kLHintsFillX|kLHintsTop,0,0,UIS(5),0));
                        Fit_button_reset->Resize(UIS(150), UIS(25));
                        
        Fit_opt_gf = new TGGroupFrame(this, new TGString("Fit Procedure Options"));
        Fit_opt_gf->SetCleanup(kDeepCleanup);
        AddFrame(Fit_opt_gf, new TGLayoutHints(kLHintsLeft| kLHintsFillX | kLHintsExpandX| kLHintsTop,UIS(5),UIS(5),0,0));
		
                Fit_button_frame2 = new TGHorizontalFrame(Fit_opt_gf, UIS(140), UIS(150));
		Fit_button_frame2->SetCleanup(kDeepCleanup);
                Fit_opt_gf->AddFrame(Fit_button_frame2, new TGLayoutHints(kLHintsExpandX | kLHintsFillX | kLHintsTop,0,0,0,0));
                
                        Fit_stepmax = new TGLabel(Fit_button_frame2,(char*) "MaxStep=");
                        Fit_stepmax->SetTextJustify(kTextTop | kTextLeft);
                        Fit_button_frame2->AddFrame(Fit_stepmax, new TGLayoutHints(kLHintsLeft | kLHintsTop,0,0,UIS(5),0));
                        
                        Fit_stepmax_number  = new TGNumberEntry(Fit_button_frame2, fit_stepmax, 1, -1, TGNumberFormat::kNESInteger, TGNumberFormat::kNEAPositive);
                        Fit_button_frame2->AddFrame(Fit_stepmax_number , new TGLayoutHints(kLHintsTop|kLHintsLeft,0,UIS(3),UIS(5),0));
                        Fit_stepmax_number->Resize(UIS(60), UIS(20));
                        Fit_stepmax_number->Connect("ValueSet(Long_t)", "FitFrame", this, "GetFitStepMax()");
                        
                        Fit_button_seek = new TGTextButton(Fit_button_frame2, "SEEK");
                        Fit_button_frame2->AddFrame(Fit_button_seek, new TGLayoutHints(kLHintsLeft |kLHintsExpandX|kLHintsFillX|kLHintsTop,UIS(10),0,UIS(5),0));
                        Fit_button_seek->Resize(UIS(250), UIS(25));
                        Fit_button_seek->Connect("Clicked()","FitFrame",this,"PerformFit(=1)");
                        
                        Fit_button_simplex = new TGTextButton(Fit_button_frame2, "SIMPLEX");
                        Fit_button_frame2->AddFrame(Fit_button_simplex, new TGLayoutHints(kLHintsLeft |kLHintsExpandX|kLHintsFillX|kLHintsTop,0,0,UIS(5),0));
                        Fit_button_simplex->Resize(UIS(250), UIS(25));
                        Fit_button_simplex->Connect("Clicked()","FitFrame",this,"PerformFit(=2)");
                        
                        Fit_button_migrad = new TGTextButton(Fit_button_frame2, "MIGRAD");
                        Fit_button_frame2->AddFrame(Fit_button_migrad, new TGLayoutHints(kLHintsLeft |kLHintsExpandX|kLHintsFillX|kLHintsTop,0,0,UIS(5),0));
                        Fit_button_migrad->Resize(UIS(250), UIS(25));
                        Fit_button_migrad->Connect("Clicked()","FitFrame",this,"PerformFit(=3)");
			                        
                        Fit_button_minos = new TGTextButton(Fit_button_frame2, "MINOS");
                        Fit_button_frame2->AddFrame(Fit_button_minos, new TGLayoutHints(kLHintsLeft |kLHintsExpandX|kLHintsFillX|kLHintsTop,UIS(10),0,UIS(5),0));
                        Fit_button_minos->Resize(UIS(50), UIS(25));
                        Fit_button_minos->Connect("Clicked()","FitFrame",this,"PerformFit(=4)");                        
                        
			TGLabel* MinosParLabel = new TGLabel(Fit_button_frame2,(char*) "for Par. #");
			MinosParLabel->SetTextJustify(kTextCenterY | kTextCenterX);
			Fit_button_frame2->AddFrame(MinosParLabel, new TGLayoutHints(kLHintsLeft |kLHintsTop,UIS(3),UIS(3),UIS(8),0));
		
			MinosParCombo = new TGComboBox(Fit_button_frame2,-1,kHorizontalFrame | kSunkenFrame | kDoubleBorder | kOwnBackground);
			MinosParCombo->Resize(UIS(49),UIS(22));
			char numchar[5];
			for (int i = 1; i <= fManager3D->GetNPars(); i++) {
			  sprintf(numchar, "%i", i);
			  MinosParCombo->AddEntry(numchar, i);
			}
			Fit_button_frame2->AddFrame(MinosParCombo, new TGLayoutHints(kLHintsLeft |kLHintsTop,0,0,UIS(5),0));
			int nParTau = fManager3D->GetNParsAlignment() + fManager3D->GetNParsDet() + fManager3D->GetNParsBG() + 3;
			MinosParCombo->Select(nParTau);
        
        Fit_LogLikeli_hf = new TGHorizontalFrame(this, UIS(500), UIS(25), kFixedHeight);
	Fit_LogLikeli_hf->SetCleanup(kDeepCleanup);
        AddFrame(Fit_LogLikeli_hf, new TGLayoutHints(kLHintsExpandX|kLHintsFillX|kLHintsTop|kLHintsFillY,UIS(15),UIS(5),0,0));
                
                Fit_LogLikeli_label = new TGLabel(Fit_LogLikeli_hf,(char*) "ChiSq=");
                Fit_LogLikeli_label->SetTextJustify(kTextTop | kTextCenterX);
                Fit_LogLikeli_label->SetTextFont(fClient->GetFont(UIFont("-*-helvetica-bold-*-*-*-14-*-*-*-*-*-*-*"))->GetFontStruct());
                Fit_LogLikeli_hf->AddFrame(Fit_LogLikeli_label, new TGLayoutHints(kLHintsLeft | kLHintsTop,0,0,0,0));
                
		Int_t ndf=fManager3D->GetNFitBins() - fManager3D->CountNFreePars();
		Double_t fcn=fManager3D->GetFCN(fManager3D->GetStartPars());
                
                Fit_LogLikeli_val = new TGLabel(Fit_LogLikeli_hf,const_cast<char*>((stringify(int(fcn*1000)/1000.)+string(", ChiSq/ndf=") + stringify(int(fcn/ndf*1000)/1000.)).c_str()));
                Fit_LogLikeli_val->SetTextJustify(kTextTop | kTextCenterX);
                Fit_LogLikeli_val->SetTextFont(fClient->GetFont(UIFont("-*-helvetica-bold-*-*-*-14-*-*-*-*-*-*-*"))->GetFontStruct());
                Fit_LogLikeli_hf->AddFrame(Fit_LogLikeli_val, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(5),0,0,0));
                
                Fit_PlotButton = new TGTextButton(Fit_LogLikeli_hf, "Plot Window", kFixedSize);
                Fit_LogLikeli_hf->AddFrame(Fit_PlotButton, new TGLayoutHints(kLHintsCenterY | kLHintsRight,0,0,0,0));
                Fit_PlotButton->Resize(UIS(150), UIS(25));
                Fit_PlotButton->Connect("Clicked()","FitFrame",this,"TogglePlot(=true)");
             
        Fit_pars_gf = new TGGroupFrame(this, new TGString("Fit Parameters"));
	AddFrame(Fit_pars_gf, new TGLayoutHints(kLHintsExpandX|kLHintsFillX | kLHintsExpandY | kLHintsFillY,UIS(5),UIS(5),0,0));
	
		/// Content (field for every fit parameter) from separate class
		FFcont = new FitFrameContent(this, container, Fit_pars_gf);
		ConnectContainer();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

FitFrame::~FitFrame(){
  if(PlotWin) PlotWin->CloseWindow();
  fManager3D->SetFitFramPlotWin(NULL);
  
  Set_pars_gf->SetCleanup(kDeepCleanup);
  Set_pars_gf->Cleanup();
  delete Set_pars_gf;
  
  Fit_opt_gf->SetCleanup(kDeepCleanup);
  Fit_opt_gf->Cleanup();
  delete Fit_opt_gf;
  
  Fit_LogLikeli_hf->SetCleanup(kDeepCleanup);
  Fit_LogLikeli_hf->Cleanup();
  delete Fit_LogLikeli_hf;
  
  delete FFcont;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitFrame::ConnectContainer(){
  Fit_button_apply->Disconnect();
  Fit_button_apply->Connect("Clicked()","FitFrameContent",FFcont,"ApplyPars(=kTRUE)");
  
  Fit_button_reset->Disconnect();
  Fit_button_reset->Connect("Clicked()","FitFrameContent",FFcont,"ReadPars()");
  
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitFrame::InitFriends(){
  fManager3D = FitManager3D::getInstance();
  sHandler = SessionHandler::getInstance();
  mReader=MatrixReader::getInstance();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitFrame::GetFitStepMax(){
  fit_stepmax=Fit_stepmax_number->GetNumber();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitFrame::TogglePlot(bool intern){
  if(PlotWin){
      if(intern) PlotWin->CloseWindow();
      PlotWin=NULL;
      fManager3D->SetFitFramPlotWin(NULL);
      return;
  }else{
    PlotWin = new PlotWindow(thisTGWindow, this);
    PlotWin->Connect("CloseWindow()", "FitFrame", this, "TogglePlot(=false)");
    fManager3D->SetFitFramPlotWin(PlotWin);
  }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitFrame::CheckFixed(){
  int parOffset=0;
  
  int i=0;
  if(sHandler->GetSInfoPointer()->SimFitAlignment){
    AlignFixed=true;
    while(AlignFixed && i<fManager3D->GetNParsAlignment()){
      AlignFixed=fManager3D->IsFixed(i);
      i++;
    }
    parOffset+=fManager3D->GetNParsAlignment();
  }
  
  i=0;
  DetParFixed = true;
  while(DetParFixed && i<fManager3D->GetNParsDet()){
      DetParFixed=fManager3D->IsFixed(i+parOffset);
      i++;
  }  
  parOffset+=fManager3D->GetNParsDet();
  
  i=0;
  BGFixed = true;
  while(BGFixed && i<fManager3D->GetNParsBG()){
      BGFixed=fManager3D->IsFixed(i+parOffset);
      i++;
  }
  
  parOffset+=fManager3D->GetNParsBG();
  i=0;
  ShapeFixed[0] = true;
  while(ShapeFixed[0] && i<fManager3D->GetNParsShapeShortLived() + fManager3D->GetNParsAngDist()){
      ShapeFixed[0]=fManager3D->IsFixed(i+parOffset);
      i++;
  }
  
  
  for(unsigned int k=0; k<fManager3D->GetLOIFeeders()->size();k++){
    i=0;
      ShapeFeederFixed[0][k]=true;
      while(ShapeFeederFixed[0][k] && i<(*(fManager3D->GetLOIFeeders()))[k].npars){
          ShapeFeederFixed[0][k]=(*(fManager3D->GetLOIFeeders()))[k].parlist.fixed[i];
          i++;
    }
  }
  
  for(unsigned int k=0; k<fManager3D->GetContVec()->size(); k++){
      i=0;
      ShapeFixed[k+1]=(true);
      while(ShapeFixed[k+1] && i<(*(fManager3D->GetContVec()))[k].npars){
          ShapeFixed[k+1]=(*(fManager3D->GetContVec()))[k].parlist.fixed[i];
          i++;
      }
      for(unsigned int f=0; f<(*(fManager3D->GetContVec()))[k].FeederVec.size(); f++){
	i=0;
	  ShapeFeederFixed[k+1][f]=true;
	  while(ShapeFeederFixed[k+1][f] && i<((*(fManager3D->GetContVec()))[k].FeederVec)[f].npars){
	      ShapeFeederFixed[k+1][f]=((*(fManager3D->GetContVec()))[k].FeederVec)[f].parlist.fixed[i];
	      i++;
	}
      }
  }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitFrame::PerformFit(int k){
  
  if(mReader->NeedNewProjections() && k>0){
        bool dec;      
        new ShowYesNo(fClient->GetRoot(), this, (char*) "Stoppping Matrix Projections need an update.\nProject now?", dec);
	if(dec){
	  mReader->DoAllProjections();
	}
  }
  
  if(k==1){       //perform "SEEK" fit with start values in the NumberEntryFields
        /// doit
        FFcont->ApplyPars(false);
        fManager3D->Fit(1, int(Fit_stepmax_number->GetNumber()));
  }else if(k==2){      //perform "SIMPLEX" fit with start values in the NumberEntryFields
        /// doit
        FFcont->ApplyPars(false);
        fManager3D->Fit(2, int(Fit_stepmax_number->GetNumber()));
  }else if(k==3){      //perform "MIGRAD" fit with start values in the NumberEntryFields
        /// doit
        FFcont->ApplyPars(false);
        fManager3D->Fit(3, int(Fit_stepmax_number->GetNumber()));
  }else if(k==4){      //perform "MINOS" error estimation with start values in the NumberEntryFields
        /// doit
        FFcont->ApplyPars(false);
        fManager3D->Fit(4, int(Fit_stepmax_number->GetNumber()), MinosParCombo->GetSelected());
  }
  
  //common to all fit procedures
  FFcont->ReadPars();
  FFcont->ApplyPars(false);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitFrame::SetFCN(Double_t fcn){
 Int_t ndf=fManager3D->GetNFitBins() - fManager3D->CountNFreePars();
 Fit_LogLikeli_val->SetText(const_cast<char*>((stringify(int(fcn*1000)/1000.)+string(", ChiSq/ndf=") + stringify(int(fcn/ndf*1000)/1000.)).c_str()));
 Fit_LogLikeli_val->Resize();
 Fit_LogLikeli_val->Layout();
}


/// ////////////////////
/// Content class
/// ///////////////////

FitFrameContent::FitFrameContent(FitFrame* FF, TGCompositeFrame* cont, TGGroupFrame *m_gf): TGCanvas(m_gf, 100, 100, kFixedSize){
  
  //I am a TGCanvas!  
  
  mother_gf = m_gf;
  container=cont;
  FFrame = FF;
  
  //parameter limit window
  LimitP=NULL;
  
  //get pointers to other classes
  InitFriends();
  
  Fit_pars_VFrame=NULL;
  
  
  gClient->GetColorByName("red", red);
  gClient->GetColorByName("gray", gray);
  gClient->GetColorByName("green", green);
  gClient->GetColorByName("yellow", yellow);
  
  
  Fit_parTable_hf = new TGHorizontalFrame(mother_gf, UIS(140), UIS(150));
  Fit_parTable_hf->SetCleanup(kDeepCleanup);
  mother_gf->AddFrame(Fit_parTable_hf, new TGLayoutHints(kLHintsExpandX | kLHintsFillX | kLHintsTop,0,0,0,0));
	  
	  Fit_parName_label= new TGLabel(Fit_parTable_hf,(char*) "Name");
	  Fit_parName_label->SetTextJustify(kTextTop | kTextCenterX);
	  Fit_parName_label->SetTextFont(fClient->GetFont(UIFont("-*-helvetica-bold-*-*-*-14-*-*-*-*-*-*-*"))->GetFontStruct());
	  Fit_parTable_hf->AddFrame(Fit_parName_label, new TGLayoutHints(kLHintsLeft | kLHintsTop,0,0,UIS(5),0));
	  
	  Fit_parVal_label= new TGLabel(Fit_parTable_hf,(char*) "  Value   ");
	  Fit_parVal_label->SetTextJustify(kTextTop | kTextCenterX);
	  Fit_parVal_label->Resize(UIS(60), UIS(20));
	  Fit_parVal_label->SetTextFont(fClient->GetFont(UIFont("-*-helvetica-bold-*-*-*-14-*-*-*-*-*-*-*"))->GetFontStruct());
	  Fit_parTable_hf->AddFrame(Fit_parVal_label, new TGLayoutHints(kLHintsRight | kLHintsTop,0,0,UIS(5),0));
	  
	  Fit_parPrec_label= new TGLabel(Fit_parTable_hf,(char*) " Error (%)");
	  Fit_parPrec_label->SetTextJustify(kTextTop | kTextCenterX);
	  Fit_parPrec_label->Resize(UIS(60), UIS(20));
	  Fit_parPrec_label->SetTextFont(fClient->GetFont(UIFont("-*-helvetica-bold-*-*-*-14-*-*-*-*-*-*-*"))->GetFontStruct());
	  Fit_parTable_hf->AddFrame(Fit_parPrec_label, new TGLayoutHints(kLHintsRight | kLHintsTop,0,0,UIS(5),0));
	  
  mother_gf->AddFrame(this, new TGLayoutHints(kLHintsExpandY | kLHintsExpandX));
  
  Fit_pars_ScrollFrame = new TGVerticalFrame(this->GetViewPort(), 0, 0);
  Fit_pars_ScrollFrame->SetCleanup(kDeepCleanup);
  this->SetContainer(Fit_pars_ScrollFrame);
  
  PlaceContent();
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

FitFrameContent::~FitFrameContent(){
  
  Fit_parTable_hf->Cleanup();
  mother_gf->RemoveFrame(Fit_parTable_hf);
  
  Fit_pars_VFrame->SetCleanup(kDeepCleanup);
  Fit_pars_VFrame->Cleanup();
  
  //clear vectors with GUI elements
  HFrameVec.clear();
  ParHFrameVec.clear();
  LabelVec.clear();
  FitValVec.clear();
  ButtonLimitedVec.clear();
  ButtonFixedVec.clear();
  ExtraButtonVec.clear();
  HLineVec.clear();
  
  ShapeButtonNo.clear();
  ShapeHeadNo.clear();
  
  ShapeFeederButtonNo.clear();
  ShapeFeederHeadNo.clear();
  
  //clear maps
  ParNoFieldMap.clear();
  FieldParNoMap.clear();
  
  mother_gf->RemoveFrame(this);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitFrameContent::InitFriends(){
  fManager3D = FitManager3D::getInstance();
  sHandler = SessionHandler::getInstance();
  mReader=MatrixReader::getInstance();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitFrameContent::PlaceContent(){
  
  //remove old content
  if(Fit_pars_VFrame){
    Fit_pars_ScrollFrame->RemoveFrame(Fit_pars_VFrame);
    Fit_pars_VFrame->Cleanup();
    delete Fit_pars_VFrame;
  }
  
  //clear vectors with GUI elements
  HFrameVec.clear();
  LabelVec.clear();
  FitValVec.clear();
  ButtonLimitedVec.clear();
  ButtonFixedVec.clear();
  ExtraButtonVec.clear();
  HLineVec.clear();
  
  ShapeButtonNo.clear();
  ShapeHeadNo.clear();
  
  ShapeFeederButtonNo.clear();
  ShapeFeederHeadNo.clear();
  
  ShapeFeederButtonNo = vector<vector<int> >(fManager3D->GetContVec()->size()+1, vector<int>(0,0)); //vector of empty vectors, one for LOI and each contaminant
  ShapeFeederHeadNo = vector<vector<int> >(fManager3D->GetContVec()->size()+1, vector<int>(0,0)); //vector of empty vectors, one for LOI and each contaminant
  
  //clear maps
  ParNoFieldMap.clear();
  FieldParNoMap.clear();
  
  Fit_pars_VFrame = new TGVerticalFrame(Fit_pars_ScrollFrame, 0, 0);
  Fit_pars_VFrame->SetCleanup(kDeepCleanup);
  Fit_pars_ScrollFrame->AddFrame(Fit_pars_VFrame, new TGLayoutHints(kLHintsFillX|kLHintsFillY|kLHintsExpandX|kLHintsExpandY,0,0,0,0));
  
  
  //width of the frame for fix/free and show/hide buttons
  frameWidth=UIS(290);
  
  //offset for parameter number
  int parOffset=0;
  
  /// Alignment Parameters
  if(sHandler->GetSInfoPointer()->SimFitAlignment){
    AddAlignHeadline();
    if(FFrame->ShowAlign){
	for(int i=0; i<fManager3D->GetNParsAlignment(); i++){	      
	      //add parameter fields
	      if(!(!FFrame->ShowAlignExcl && fManager3D->IsExcluded(i))){	//show parameter not if angle is excluded and excuded angles are hidden
		if(fManager3D->IsExcluded(i)) sprintf(buff, "%i) Alignment for angle-bin %i (EXCLUDED ANGLE!)", i+1, i+1);
		else sprintf(buff, "%i) Alignment for angle-bin %i", i+1, i+1);
		AddPar(i, buff);
	      }
	}
    }
  }else{
    AddMessage((char*) "Energy Alignment not fitted simultaneously", true);
  }
  parOffset+=fManager3D->GetNParsAlignment();

  /// Repsonse Parameters
  AddRespHeadline();
  if(FFrame->ShowDetPar){     
      int lastAngle=-1;
      int thisAngle;
      for(int i=0; i<fManager3D->GetNParsDet(); i++){
	    thisAngle=int(i/fManager3D->GetNParsResp());
	      
	    //draw horizontal line after each angle if response type has more than one parameter
	    if((sHandler->GetSInfoPointer()->respFtype!=0) && !(!FFrame->ShowDetParExcl && fManager3D->IsExcluded(thisAngle))){
		    if(lastAngle!=thisAngle && lastAngle>=0){ //second statement to avoid a line before the first shown angle
		      AddHLine(true); //short horizontal line
		    }
		    lastAngle=thisAngle;
	    }
	    
	    //add parameter fields
	    if(!(!FFrame->ShowDetParExcl && fManager3D->IsExcluded(thisAngle))){	//show parameter not if angle is excluded and excuded angles are hidden
	      
	      if(fManager3D->IsExcluded(thisAngle)) sprintf(buff, "%i) %s (EXCLUDED ANGLE!)", i+parOffset+1, fManager3D->GetDetParDescription(i));
	      else sprintf(buff, "%i) %s", i+1, fManager3D->GetDetParDescription(i));
	      AddPar(i+parOffset, buff);
	    }
      }
  }
  parOffset+=fManager3D->GetNParsDet();
  
  /// Background Parameters  
  if(sHandler->GetSInfoPointer()->SimFitBG){
    AddBGheadline();
    if(FFrame->ShowBG){
	int lastAngle=-1;
	int lastRegion=1;
	
	for(int i=0; i<fManager3D->GetNParsBG(); i++){
	      //draw horizontal line after each region / angle
	      if(sHandler->GetSInfoPointer()->SimFitBG && !(!FFrame->ShowBGexcl && fManager3D->IsExcluded(fManager3D->GetBGLUT(i,0)))){
		      if(lastAngle==fManager3D->GetBGLUT(i,0) && lastRegion !=fManager3D->GetBGLUT(i,1)){
			AddHLine(true);	//short horizontal line
		      }
		      
		      if(lastAngle!=fManager3D->GetBGLUT(i,0) && lastAngle>=0){ //second statement to avoid a line before the first shown angle
			AddHLine(false); //long horizontal line
		      }
		      lastRegion=fManager3D->GetBGLUT(i,1);
		      lastAngle=fManager3D->GetBGLUT(i,0);
	      }
	      
	      //add parameter fields
	      if(!(!FFrame->ShowBGexcl && fManager3D->IsExcluded(fManager3D->GetBGLUT(i,0)))){	//show parameter not if angle is excluded and excuded angles are hidden
		if(fManager3D->IsExcluded(fManager3D->GetBGLUT(i,0)))sprintf(buff, "%i) Angle %i region %i Coefficient %i (EXCLUDED ANGLE!)", i+parOffset+1, fManager3D->GetBGLUT(i,0)+1, fManager3D->GetBGLUT(i,1), fManager3D->GetBGLUT(i,2));
		else sprintf(buff, "%i) Angle %i region %i Coefficient %i", i+parOffset+1, fManager3D->GetBGLUT(i,0)+1, fManager3D->GetBGLUT(i,1), fManager3D->GetBGLUT(i,2));
		AddPar(i+parOffset, buff);
	      }
	}
    }
  }else{
	AddMessage((char*) "Background not fitted simultaneously", true);
  }
  parOffset+=fManager3D->GetNParsBG();
  
  /// Lineshape of Interest
  AddShapeHeadline(-1);
  if(FFrame->ShowShape[0]){  
      //
      //shape parameters
      //
      int Nshape=fManager3D->GetNParsShapeShortLived();
      for(int i=0; i<Nshape; i++){    
	    //add parameter fields	      
	    sprintf(buff, "%i) %s",i+parOffset+1, fManager3D->GetParDescriptionShortLived(i));
	    AddPar(i+parOffset, buff);
      }
      //
      //AngDist parameters
      //
      for(int i=0; i<fManager3D->GetNParsAngDist(); i++){	     
	    //add parameter fields	      
	    sprintf(buff, "%i) %s",i+parOffset+Nshape+1, fManager3D->GetParDescriptionAngDist(i));
	    AddPar(i+parOffset+Nshape, buff);
      }
  }
  parOffset+=fManager3D->GetNParsShapeShortLived();
  parOffset+=fManager3D->GetNParsAngDist();
  
  /// LOI feeders
  for(unsigned int f=0; f<fManager3D->GetLOIFeeders()->size(); f++){
      AddShapeFeederHeadline(-1, f);
      if(FFrame->ShowShapeFeeder[0][f]){  
	  for(int i=0; i<(*(fManager3D->GetLOIFeeders()))[f].npars; i++){    
		//add parameter fields	      
		sprintf(buff, "%i) %s",i+parOffset+1, const_cast<char*>(((*(fManager3D->GetLOIFeeders()))[f].parDesc[i]).c_str()));
		AddPar(i+parOffset, buff);
	  }
      }
      parOffset+=(*(fManager3D->GetLOIFeeders()))[f].npars;
  }
  
  
  /// Contaminants
  int tmpOffset=0;
  for(unsigned int k=0; k<fManager3D->GetContVec()->size(); k++){
      vector<ContaminantsStruct>::iterator c = fManager3D->GetContVec()->begin()+k;
      
      
      /// -- Shapes
      AddShapeHeadline(k);
      if(FFrame->ShowShape[k+1]){
	  //parameters for the shape
	  for(int i=0; i<c->npars - fManager3D->GetNParsAngDist(); i++){    
		//add parameter fields
		if((*c).ShortLived) sprintf(buff, "%i) %s", i+parOffset+1, fManager3D->GetParDescriptionShortLived(i));
		else if((*c).LongLived) sprintf(buff, "%i) %s", i+parOffset+1, fManager3D->GetParDescriptionLongLived(i));
		else if((*c).Stopped) sprintf(buff, "%i) %s", i+parOffset+1, fManager3D->GetParDescriptionStopped(i));
		
		AddPar(i+parOffset, buff);
	  }
	  tmpOffset=c->npars - fManager3D->GetNParsAngDist();
	  //parameters for the AngDist
	  for(int i=0; i<fManager3D->GetNParsAngDist(); i++){    
		//add parameter fields
		sprintf(buff, "%i) %s", i+parOffset+tmpOffset+1, fManager3D->GetParDescriptionAngDist(i));
		
		AddPar(i+parOffset+tmpOffset, buff);
	  }
      }
      parOffset+=c->npars;
      
      /// -- Feeder
      for(unsigned int f=0; f<(*c).FeederVec.size(); f++){
	  AddShapeFeederHeadline(k, f);
	  if(FFrame->ShowShapeFeeder[k+1][f]){
	      for(int i=0; i<((*c).FeederVec)[f].npars; i++){    
		    //add parameter fields
		    sprintf(buff, "%i) %s",i+parOffset+1, const_cast<char*>(((*c).FeederVec)[f].parDesc[i].c_str())); 
		    AddPar(i+parOffset, buff);
	      }
	  }
	  parOffset+=((*c).FeederVec)[f].npars;
      }
  }
  
  mother_gf->MapSubwindows();    
  mother_gf->Layout();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitFrameContent::AddPar(int ParNo, char* ParDescription){  
    ParHFrameVec.push_back(new TGHorizontalFrame(Fit_pars_VFrame));
    Fit_pars_VFrame->AddFrame(ParHFrameVec.back(), new TGLayoutHints(kLHintsFillX|kLHintsExpandX|kLHintsTop,0,0,0,0));
	
	LabelVec.push_back(new TGLabel(ParHFrameVec.back(), ParDescription));
	ParHFrameVec.back()->AddFrame(LabelVec.back(), new TGLayoutHints(kLHintsLeft|kLHintsCenterY, UIS(10),0,0,0));
	
	FitValVec.push_back(new TGNumberEntryField(ParHFrameVec.back(), -1, fManager3D->GetStartPar(ParNo) , TGNumberFormat::kNESReal,TGNumberFormat::kNEAAnyNumber));
	FitValVec.back()->Resize(UIS(80), UIS(20));
	FitValVec.back()->SetAlignment(kTextLeft);
	ParHFrameVec.back()->AddFrame(FitValVec.back(), new TGLayoutHints(kLHintsRight|kLHintsCenterY,0,UIS(2),0,0));
	
	ButtonLimitedVec.push_back(new TGTextButton(ParHFrameVec.back(), "L"));
	ParHFrameVec.back()->AddFrame(ButtonLimitedVec.back(), new TGLayoutHints(kLHintsRight|kLHintsCenterY,0,0,UIS(1),0));
	ButtonLimitedVec.back()->SetFont(fClient->GetFont(UIFont("-*-*-bold-r-*-*-*-*-*-*-*-*-*-*"))->GetFontStruct());
	sprintf(buff, "ToggleLimit(=%i)", ParNo);
	ButtonLimitedVec.back()->Connect("Clicked()","FitFrameContent",this, buff);
	
	ButtonFixedVec.push_back(new TGTextButton(ParHFrameVec.back(), "F"));
	ParHFrameVec.back()->AddFrame(ButtonFixedVec.back(), new TGLayoutHints(kLHintsRight|kLHintsCenterY,0,0,UIS(1),0));
	ButtonFixedVec.back()->SetFont(fClient->GetFont(UIFont("-*-*-bold-r-*-*-*-*-*-*-*-*-*-*"))->GetFontStruct());
	sprintf(buff, "ToggleFixed(=%i)", ParNo);
	ButtonFixedVec.back()->Connect("Clicked()","FitFrameContent",this, buff);
   
	if(fManager3D->IsFixed(ParNo)){
	    ButtonFixedVec.back()->ChangeBackground(red);
	    FitValVec.back()->SetLimits(TGNumberFormat::kNELLimitMinMax, fManager3D->GetStartPar(ParNo),  fManager3D->GetStartPar(ParNo)); 
	}
	else{
	    ButtonFixedVec.back()->ChangeBackground(green);
	}
	
	if(fManager3D->IsRanged(ParNo)){
	    ButtonLimitedVec.back()->ChangeBackground(yellow);
	    if(!(fManager3D->IsFixed(ParNo))) FitValVec.back()->SetLimits(TGNumberFormat::kNELLimitMinMax, (fManager3D->GetRangeLO(ParNo)), (fManager3D->GetRangeHI(ParNo))); 
	}
	else{
	    ButtonLimitedVec.back()->ChangeBackground(gray);
	}
	
	//add entry to map showing which parameter is stored in which gui field
	//store a value one too high
	//value of 0 is returned if hat field doesn't exist
	ParNoFieldMap.insert(IntIntPair(ParNo, int(FitValVec.size())));
	
	//add entry to map showing which gui field holds which parameter
	//store a value one too high
	//value of 0 is returned if hat field doesn't exist
	FieldParNoMap.insert(IntIntPair(int(FitValVec.size()-1), ParNo+1));
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitFrameContent::AddMessage(char* Message, bool IsGray){
    HFrameVec.push_back(new TGHorizontalFrame(Fit_pars_VFrame));
    Fit_pars_VFrame->AddFrame(HFrameVec.back(), new TGLayoutHints(kLHintsFillX|kLHintsExpandX|kLHintsTop,0,0,UIS(3),UIS(3)));
	
	LabelVec.push_back(new TGLabel(HFrameVec.back(), Message));
	LabelVec.back()->SetTextFont(fClient->GetFont(UIFont("-*-helvetica-bold-*-*-*-13-*-*-*-*-*-*-*"))->GetFontStruct());
	if(IsGray) LabelVec.back()->SetTextColor(0x707070); 
	else LabelVec.back()->SetTextColor(0x700000);
	HFrameVec.back()->AddFrame(LabelVec.back(), new TGLayoutHints(kLHintsLeft|kLHintsCenterY, UIS(5),0,0,0));
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitFrameContent::AddHLine(bool IsShort){    
	if(IsShort){
	  HLineVec.push_back(new TGHorizontal3DLine(Fit_pars_VFrame,UIS(150),UIS(5)));
	  Fit_pars_VFrame->AddFrame(HLineVec.back(), new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(28),UIS(28),UIS(2),0));
	  HLineVec.back()->Resize(UIS(150),UIS(5));
	}else{
	  HLineVec.push_back(new TGHorizontal3DLine(Fit_pars_VFrame,UIS(150),UIS(5)));
	  Fit_pars_VFrame->AddFrame(HLineVec.back(), new TGLayoutHints(kLHintsLeft | kLHintsTop| kLHintsExpandX,UIS(28),UIS(28),UIS(2),0));
	}
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitFrameContent::AddAlignHeadline(){  
    AlignHeadNo=HFrameVec.size();
    
    HFrameVec.push_back(new TGHorizontalFrame(Fit_pars_VFrame));
    Fit_pars_VFrame->AddFrame(HFrameVec.back(), new TGLayoutHints(kLHintsFillX|kLHintsExpandX|kLHintsTop,0,0,0,0));
    
    int HFrameIndex=int(HFrameVec.size())-1;
    
	LabelVec.push_back(new TGLabel(HFrameVec[HFrameIndex], (char*) "Energy Alignment:"));
	LabelVec.back()->SetTextFont(fClient->GetFont(UIFont("-*-helvetica-bold-*-*-*-13-*-*-*-*-*-*-*"))->GetFontStruct());
	LabelVec.back()->SetTextColor(0x700000);
	HFrameVec[HFrameIndex]->AddFrame(LabelVec.back(), new TGLayoutHints(kLHintsLeft|kLHintsCenterY, UIS(5),0,0,0));
	
	HFrameVec.push_back(new TGHorizontalFrame(HFrameVec[HFrameIndex], frameWidth, UIS(20), kFixedWidth));
	HFrameVec[HFrameIndex]->AddFrame(HFrameVec.back(), new TGLayoutHints(kLHintsRight|kLHintsTop,0,0,0,0));
	
		AlignButtonNo=ExtraButtonVec.size();
	
		ExtraButtonVec.push_back(new TGTextButton(HFrameVec.back(), "Fix Alignment"));
		if(FFrame->AlignFixed) ExtraButtonVec.back()->SetText("Free Alignment");
		ExtraButtonVec.back()->Connect("Clicked()","FitFrameContent",this,"FixAlign()");
		HFrameVec.back()->AddFrame(ExtraButtonVec.back(), new TGLayoutHints(kLHintsExpandX | kLHintsCenterY,0,0,0,0));
		
		ExtraButtonVec.push_back(new TGTextButton(HFrameVec.back(), "Show Alignment"));
		if(FFrame->ShowAlign) ExtraButtonVec.back()->SetText("Hide Alignment");
		ExtraButtonVec.back()->Connect("Clicked()","FitFrameContent",this,"ToggleShowAlign()");
		HFrameVec.back()->AddFrame(ExtraButtonVec.back(), new TGLayoutHints(kLHintsExpandX | kLHintsCenterY,0,UIS(2),0,0));
	
    if(FFrame->ShowAlign && FFrame->HaveExclAngles){
	HFrameVec.push_back(new TGHorizontalFrame(Fit_pars_VFrame, frameWidth, UIS(20), kFixedWidth));
	Fit_pars_VFrame->AddFrame(HFrameVec.back(), new TGLayoutHints(kLHintsRight|kLHintsTop,0,0,0,0));
	
	    ExtraButtonVec.push_back(new TGTextButton(HFrameVec.back(), "Show excluded angles"));
	    if(FFrame->ShowAlignExcl) ExtraButtonVec.back()->SetText("Hide excluded angles");
	    ExtraButtonVec.back()->Connect("Clicked()","FitFrameContent",this,"ToggleShowAlignExcl()");
	    HFrameVec.back()->AddFrame(ExtraButtonVec.back(), new TGLayoutHints(kLHintsExpandX|kLHintsTop,0,UIS(2),0,0));
    }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitFrameContent::AddRespHeadline(){  
    RespHeadNo=HFrameVec.size();
    
    HFrameVec.push_back(new TGHorizontalFrame(Fit_pars_VFrame));
    Fit_pars_VFrame->AddFrame(HFrameVec.back(), new TGLayoutHints(kLHintsFillX|kLHintsExpandX|kLHintsTop,0,0,0,0));
    
    int HFrameIndex=int(HFrameVec.size())-1;
    
	LabelVec.push_back(new TGLabel(HFrameVec[HFrameIndex], (char*) "Detector Response Function:"));
	LabelVec.back()->SetTextFont(fClient->GetFont(UIFont("-*-helvetica-bold-*-*-*-13-*-*-*-*-*-*-*"))->GetFontStruct());
	LabelVec.back()->SetTextColor(0x700000);
	HFrameVec[HFrameIndex]->AddFrame(LabelVec.back(), new TGLayoutHints(kLHintsLeft|kLHintsCenterY, UIS(5),0,0,0));
	
	HFrameVec.push_back(new TGHorizontalFrame(HFrameVec[HFrameIndex], frameWidth, UIS(20), kFixedWidth));
	HFrameVec[HFrameIndex]->AddFrame(HFrameVec.back(), new TGLayoutHints(kLHintsRight|kLHintsTop,0,0,0,0));
	
		RespButtonNo=ExtraButtonVec.size();
	
		ExtraButtonVec.push_back(new TGTextButton(HFrameVec.back(), "Fix Response"));
		if(FFrame->DetParFixed) ExtraButtonVec.back()->SetText("Free Response");
		ExtraButtonVec.back()->Connect("Clicked()","FitFrameContent",this,"FixResp()");
		HFrameVec.back()->AddFrame(ExtraButtonVec.back(), new TGLayoutHints(kLHintsExpandX | kLHintsCenterY,0,0,0,0));
		
		ExtraButtonVec.push_back(new TGTextButton(HFrameVec.back(), "Show Response"));
		if(FFrame->ShowDetPar) ExtraButtonVec.back()->SetText("Hide Response");
		ExtraButtonVec.back()->Connect("Clicked()","FitFrameContent",this,"ToggleShowResp()");
		HFrameVec.back()->AddFrame(ExtraButtonVec.back(), new TGLayoutHints(kLHintsExpandX | kLHintsCenterY,0,UIS(2),0,0));
	
    if(FFrame->ShowDetPar && FFrame->HaveExclAngles){
	HFrameVec.push_back(new TGHorizontalFrame(Fit_pars_VFrame, frameWidth, UIS(20), kFixedWidth));
	Fit_pars_VFrame->AddFrame(HFrameVec.back(), new TGLayoutHints(kLHintsRight|kLHintsTop,0,0,0,0));
	
	    ExtraButtonVec.push_back(new TGTextButton(HFrameVec.back(), "Show excluded angles"));
	    if(FFrame->ShowDetParExcl) ExtraButtonVec.back()->SetText("Hide excluded angles");
	    ExtraButtonVec.back()->Connect("Clicked()","FitFrameContent",this,"ToggleShowRespExcl()");
	    HFrameVec.back()->AddFrame(ExtraButtonVec.back(), new TGLayoutHints(kLHintsExpandX|kLHintsTop,0,UIS(2),0,0));
    }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitFrameContent::AddBGheadline(){  
    BGheadNo=HFrameVec.size();
    
    HFrameVec.push_back(new TGHorizontalFrame(Fit_pars_VFrame));
    Fit_pars_VFrame->AddFrame(HFrameVec.back(), new TGLayoutHints(kLHintsFillX|kLHintsExpandX|kLHintsTop,0,0,0,0));
    
    int HFrameIndex=int(HFrameVec.size())-1;
    
	LabelVec.push_back(new TGLabel(HFrameVec[HFrameIndex], (char*) "Background:"));
	LabelVec.back()->SetTextFont(fClient->GetFont(UIFont("-*-helvetica-bold-*-*-*-13-*-*-*-*-*-*-*"))->GetFontStruct());
	LabelVec.back()->SetTextColor(0x700000);
	HFrameVec[HFrameIndex]->AddFrame(LabelVec.back(), new TGLayoutHints(kLHintsLeft|kLHintsCenterY, UIS(5),0,0,0));
	
	HFrameVec.push_back(new TGHorizontalFrame(HFrameVec[HFrameIndex], frameWidth, UIS(20), kFixedWidth));
	HFrameVec[HFrameIndex]->AddFrame(HFrameVec.back(), new TGLayoutHints(kLHintsRight|kLHintsTop,0,0,0,0));
	
		BGbuttonNo=ExtraButtonVec.size();
	
		ExtraButtonVec.push_back(new TGTextButton(HFrameVec.back(), "Fix BG"));
		if(FFrame->BGFixed) ExtraButtonVec.back()->SetText("Free BG");
		ExtraButtonVec.back()->Connect("Clicked()","FitFrameContent",this,"FixBG()");
		HFrameVec.back()->AddFrame(ExtraButtonVec.back(), new TGLayoutHints(kLHintsExpandX | kLHintsCenterY,0,0,0,0));
		
		ExtraButtonVec.push_back(new TGTextButton(HFrameVec.back(), "Show BG"));
		if(FFrame->ShowBG) ExtraButtonVec.back()->SetText("Hide BG");
		ExtraButtonVec.back()->Connect("Clicked()","FitFrameContent",this,"ToggleShowBG()");
		HFrameVec.back()->AddFrame(ExtraButtonVec.back(), new TGLayoutHints(kLHintsExpandX | kLHintsCenterY,0,UIS(2),0,0));
	
    if(FFrame->ShowBG && FFrame->HaveExclAngles){
	HFrameVec.push_back(new TGHorizontalFrame(Fit_pars_VFrame, frameWidth, UIS(20), kFixedWidth));
	Fit_pars_VFrame->AddFrame(HFrameVec.back(), new TGLayoutHints(kLHintsRight|kLHintsTop,0,0,0,0));
	
	    ExtraButtonVec.push_back(new TGTextButton(HFrameVec.back(), "Show excluded angles"));
	    if(FFrame->ShowBGexcl) ExtraButtonVec.back()->SetText("Hide excluded angles");
	    ExtraButtonVec.back()->Connect("Clicked()","FitFrameContent",this,"ToggleShowBGexcl()");
	    HFrameVec.back()->AddFrame(ExtraButtonVec.back(), new TGLayoutHints(kLHintsExpandX|kLHintsTop,0,UIS(2),0,0));
    }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitFrameContent::AddShapeHeadline(int i){  
  //i=-1 -> LOI
  //i=x -> Cont. x+1
  
  ShapeHeadNo.push_back(HFrameVec.size());
  
  HFrameVec.push_back(new TGHorizontalFrame(Fit_pars_VFrame));
  Fit_pars_VFrame->AddFrame(HFrameVec.back(), new TGLayoutHints(kLHintsFillX|kLHintsExpandX|kLHintsTop,0,0,0,0));
  
  int HFrameIndex=int(HFrameVec.size())-1;
  
      if(i==-1) LabelVec.push_back(new TGLabel(HFrameVec[HFrameIndex], (char*) "Lineshape of Interest:"));
      else{
	sprintf(buff, "Contaminant Lineshape %i:", i+1);
	LabelVec.push_back(new TGLabel(HFrameVec[HFrameIndex], buff));
      }
      LabelVec.back()->SetTextFont(fClient->GetFont(UIFont("-*-helvetica-bold-*-*-*-13-*-*-*-*-*-*-*"))->GetFontStruct());
      LabelVec.back()->SetTextColor(0x700000);
      HFrameVec[HFrameIndex]->AddFrame(LabelVec.back(), new TGLayoutHints(kLHintsLeft|kLHintsCenterY, UIS(5),0,0,0));
      
      HFrameVec.push_back(new TGHorizontalFrame(HFrameVec[HFrameIndex], frameWidth, UIS(20), kFixedWidth));
      HFrameVec[HFrameIndex]->AddFrame(HFrameVec.back(), new TGLayoutHints(kLHintsRight|kLHintsTop,0,0,0,0));
      
	      ShapeButtonNo.push_back(ExtraButtonVec.size());
	      
	      if(i==-1){
		if(FFrame->ShapeFixed[0]) sprintf(buff, "Free LOI");
		else sprintf(buff, "Fix LOI");
	      }else{
		if(FFrame->ShapeFixed[i+1]) sprintf(buff, "Free Cont. %i", i+1);
		else sprintf(buff, "Fix Cont. %i", i+1);
	      }	      
	      ExtraButtonVec.push_back(new TGTextButton(HFrameVec.back(), buff));	      
	      sprintf(buff, "FixShape(=%i)",i);
	      ExtraButtonVec.back()->Connect("Clicked()","FitFrameContent",this,buff);
	      HFrameVec.back()->AddFrame(ExtraButtonVec.back(), new TGLayoutHints(kLHintsExpandX | kLHintsCenterY,0,0,0,0));
	      
	      
	      if(i==-1){
		if(FFrame->ShowShape[0]) sprintf(buff, "Hide LOI");
		else sprintf(buff, "Show LOI");
	      }else{
		if(FFrame->ShowShape[i+1]) sprintf(buff, "Hide Cont. %i", i+1);
		else sprintf(buff, "Show Cont. %i", i+1);
	      }
	      ExtraButtonVec.push_back(new TGTextButton(HFrameVec.back(), buff));
	      sprintf(buff, "ToggleShowShape(=%i)", i);
	      ExtraButtonVec.back()->Connect("Clicked()","FitFrameContent",this,buff);
	      HFrameVec.back()->AddFrame(ExtraButtonVec.back(), new TGLayoutHints(kLHintsExpandX | kLHintsCenterY,0,UIS(2),0,0));
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitFrameContent::AddShapeFeederHeadline(int i, int j){  
  //i=-1 -> LOI
  //i=x -> Cont. x+1
  
  ShapeFeederHeadNo[i+1].push_back(HFrameVec.size());
  
  HFrameVec.push_back(new TGHorizontalFrame(Fit_pars_VFrame));
  Fit_pars_VFrame->AddFrame(HFrameVec.back(), new TGLayoutHints(kLHintsFillX|kLHintsExpandX|kLHintsTop,0,0,0,0));
  
  int HFrameIndex=int(HFrameVec.size())-1;
  
      if(i==-1){
	if((*(fManager3D->GetLOIFeeders()))[j].IsLongLived) sprintf(buff, "LOI feeder %i/%i (Long-lived):", j+1,int(fManager3D->GetLOIFeeders()->size()));
	else sprintf(buff, "LOI feeder %i/%i (Short-lived):", j+1,int(fManager3D->GetLOIFeeders()->size()));
      }else{
	if((*(fManager3D->GetContVec()))[i].FeederVec[j].IsLongLived) sprintf(buff, "Cont %i feeder %i/%i (Long-lived):", i+1, j+1, int(((*(fManager3D->GetContVec()))[i]).FeederVec.size()));
	else sprintf(buff, "Cont %i feeder %i/%i (Short-lived):", i+1, j+1, int(((*(fManager3D->GetContVec()))[i]).FeederVec.size()));
      }
      LabelVec.push_back(new TGLabel(HFrameVec[HFrameIndex], buff));
      LabelVec.back()->SetTextFont(fClient->GetFont(UIFont("-*-helvetica-bold-*-*-*-12-*-*-*-*-*-*-*"))->GetFontStruct());
      HFrameVec[HFrameIndex]->AddFrame(LabelVec.back(), new TGLayoutHints(kLHintsLeft|kLHintsCenterY, UIS(15),0,0,0));
      
      HFrameVec.push_back(new TGHorizontalFrame(HFrameVec[HFrameIndex], frameWidth, UIS(20), kFixedWidth));
      HFrameVec[HFrameIndex]->AddFrame(HFrameVec.back(), new TGLayoutHints(kLHintsRight|kLHintsTop,0,0,0,0));
      
	      ShapeFeederButtonNo[i+1].push_back(ExtraButtonVec.size());
	      
	      if(i==-1){
		if(FFrame->ShapeFeederFixed[0][j]) sprintf(buff, "Free LOI feeder %i", j+1);
		else sprintf(buff, "Fix LOI feeder %i", j+1);
	      }else{
		if(FFrame->ShapeFeederFixed[i+1][j]) sprintf(buff, "Free Cont. %i feeder %i", i+1, j+1);
		else sprintf(buff, "Fix Cont. %i feeder %i", i+1, j+1);
	      }	      
	      ExtraButtonVec.push_back(new TGTextButton(HFrameVec.back(), buff));	      
	      sprintf(buff, "FixShapeFeeder(=%i, %i)",i,j);
	      ExtraButtonVec.back()->Connect("Clicked()","FitFrameContent",this,buff);
	      HFrameVec.back()->AddFrame(ExtraButtonVec.back(), new TGLayoutHints(kLHintsExpandX | kLHintsCenterY,0,0,0,0));
	      
	      
	      if(i==-1){
		if(FFrame->ShowShapeFeeder[0][j]) sprintf(buff, "Hide LOI feeder %i", j+1);
		else sprintf(buff, "Show LOI feeder %i", j+1);
	      }else{
		if(FFrame->ShowShapeFeeder[i+1][j]) sprintf(buff, "Hide Cont. %i feeder %i", i+1, j+1);
		else sprintf(buff, "Show Cont. %i feeder %i", i+1, j+1);
	      }
	      ExtraButtonVec.push_back(new TGTextButton(HFrameVec.back(), buff));
	      sprintf(buff, "ToggleShowShapeFeeder(=%i, %i)",i,j);
	      ExtraButtonVec.back()->Connect("Clicked()","FitFrameContent",this,buff);
	      HFrameVec.back()->AddFrame(ExtraButtonVec.back(), new TGLayoutHints(kLHintsExpandX | kLHintsCenterY,0,UIS(2),0,0));
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitFrameContent::FixAlign(){
  int FieldNo=0;
  if(FFrame->AlignFixed){
      for(int i=0; i < fManager3D->GetNParsAlignment(); i++){
	    if(!fManager3D->IsExcluded(i)){
		fManager3D->UnFixPar(i);
		//change button color to green, remove limits of the number entry field
		if(ParNoFieldMap[i]){ //this particular parameter is displayed
		  FieldNo = ParNoFieldMap[i]-1;
		  ButtonFixedVec[FieldNo]->ChangeBackground(green);
		  FitValVec[FieldNo]->SetLimits(TGNumberFormat::kNELNoLimits);
		}
	    }
      }
      ExtraButtonVec[AlignButtonNo]->SetText((char*) "Fix Align");
  }
  else{
      for(int i=0; i < fManager3D->GetNParsAlignment(); i++){
	    fManager3D->FixPar(i, fManager3D->GetStartPar(i));
	    //change button color to red, set limits of the number entry field
	    if(ParNoFieldMap[i]){ //this particular parameter is displayed
	      FieldNo = ParNoFieldMap[i]-1;
	      ButtonFixedVec[FieldNo]->ChangeBackground(red);
	      FitValVec[FieldNo]->SetLimits(TGNumberFormat::kNELLimitMinMax, fManager3D->GetStartPar(i),  fManager3D->GetStartPar(i));
	    }
      }
      ExtraButtonVec[AlignButtonNo]->SetText((char*) "Free Align");
  }
  
  //recalc chiSq/FCN
  FFrame->SetFCN(fManager3D->GetLastFCN());
  
  FFrame->AlignFixed = !(FFrame->AlignFixed);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitFrameContent::FixResp(){
  
    int ParOffset=fManager3D->GetNParsAlignment();
    int FieldNo=0;
    
    if(FFrame->DetParFixed){
	for(int i=ParOffset; i < ParOffset + fManager3D->GetNParsDet(); i++){
	      if(!fManager3D->IsExcluded(int((i-ParOffset)/fManager3D->GetNParsResp()))){
		  fManager3D->UnFixPar(i);
		  //change button color to green, remove limits of the number entry field
		  if(ParNoFieldMap[i]){ //this particular parameter is displayed
		    FieldNo = ParNoFieldMap[i]-1;
		    ButtonFixedVec[FieldNo]->ChangeBackground(green);
		    FitValVec[FieldNo]->SetLimits(TGNumberFormat::kNELNoLimits);
		  }
	      }
	}
	ExtraButtonVec[RespButtonNo]->SetText((char*) "Fix Response");
    }
    else{
	for(int i=ParOffset; i < ParOffset + fManager3D->GetNParsDet(); i++){
	      fManager3D->FixPar(i, fManager3D->GetStartPar(i));
	      //change button color to red, set limits of the number entry field
	      if(ParNoFieldMap[i]){ //this particular parameter is displayed
		FieldNo = ParNoFieldMap[i]-1;
		ButtonFixedVec[FieldNo]->ChangeBackground(red);
		FitValVec[FieldNo]->SetLimits(TGNumberFormat::kNELLimitMinMax, fManager3D->GetStartPar(i),  fManager3D->GetStartPar(i));
	      }
	}
	ExtraButtonVec[RespButtonNo]->SetText((char*) "Free Response");
    }
  
  //recalc chiSq/FCN
  FFrame->SetFCN(fManager3D->GetLastFCN());
  
  FFrame->DetParFixed = !(FFrame->DetParFixed);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitFrameContent::FixBG(){
  
  ///usually like this, but excluded angles should not be affected
  
      /*int firstPar = fManager3D->GetNParsAlignment() + fManager3D->GetNParsDet();
      int lastPar = firstPar + fManager3D->GetNParsBG() - 1;
      
      if(FFrame->BGFixed){
	UnFixPars(firstPar, lastPar);
	ExtraButtonVec[BGbuttonNo]->SetText((char*) "Fix BG");
      }else{
	FixPars(firstPar, lastPar);
	ExtraButtonVec[BGbuttonNo]->SetText((char*) "Free BG");
      }*/
    /// special case...
    int ParOffset=fManager3D->GetNParsDet() + fManager3D->GetNParsAlignment();
    int FieldNo=0;
    if(FFrame->BGFixed){
	for(int i=ParOffset; i < ParOffset + fManager3D->GetNParsBG(); i++){
	      if(!fManager3D->IsExcluded(fManager3D->GetBGLUT(i-ParOffset,0))){
		  fManager3D->UnFixPar(i);
		  //change button color to green, remove limits of the number entry field
		  if(ParNoFieldMap[i]){ //this particular parameter is displayed
		    FieldNo = ParNoFieldMap[i]-1;
		    ButtonFixedVec[FieldNo]->ChangeBackground(green);
		    FitValVec[FieldNo]->SetLimits(TGNumberFormat::kNELNoLimits);
		  }
	      }
	}
	ExtraButtonVec[BGbuttonNo]->SetText((char*) "Fix BG");
    }
    else{
	for(int i=ParOffset; i < ParOffset + fManager3D->GetNParsBG(); i++){
	      fManager3D->FixPar(i, fManager3D->GetStartPar(i));
	      //change button color to red, set limits of the number entry field
	      if(ParNoFieldMap[i]){ //this particular parameter is displayed
		FieldNo = ParNoFieldMap[i]-1;
		ButtonFixedVec[FieldNo]->ChangeBackground(red);
		FitValVec[FieldNo]->SetLimits(TGNumberFormat::kNELLimitMinMax, fManager3D->GetStartPar(i),  fManager3D->GetStartPar(i));
	      }
	}
	ExtraButtonVec[BGbuttonNo]->SetText((char*) "Free BG");
    }
  
  //recalc chiSq/FCN
  FFrame->SetFCN(fManager3D->GetLastFCN());
  
  FFrame->BGFixed = !(FFrame->BGFixed);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitFrameContent::FixShape(int i){
  int firstPar = fManager3D->GetNParsAlignment() + fManager3D->GetNParsDet() + fManager3D->GetNParsBG();
  if(i>=0){ //it's not the LOI
    firstPar+=fManager3D->GetNParsShapeShortLived() + fManager3D->GetNParsAngDist();
    for(unsigned int f=0; f<fManager3D->GetLOIFeeders()->size(); f++) firstPar+=(*(fManager3D->GetLOIFeeders()))[f].npars;
    
    //pars for preceding contaminants
    for(int s=0; s<i; s++){
      firstPar+=(*(fManager3D->GetContVec()))[s].npars;
      for(unsigned int f=0; f<((*(fManager3D->GetContVec()))[s].FeederVec).size(); f++) firstPar+=((*(fManager3D->GetContVec()))[s].FeederVec)[f].npars;
    }
  }
  int lastPar=0;
  if(i>=0) lastPar = firstPar + (*(fManager3D->GetContVec()))[i].npars - 1;
  else lastPar = firstPar + fManager3D->GetNParsShapeShortLived() + fManager3D->GetNParsAngDist() - 1;
  
  if(FFrame->ShapeFixed[i+1]){
    UnFixPars(firstPar, lastPar);
    
    if(i==-1) sprintf(buff, "Fix LOI");
    else sprintf(buff, "Fix Cont. %i", i+1);
  }else{
    FixPars(firstPar, lastPar);
    
    if(i==-1) sprintf(buff, "Free LOI");
    else sprintf(buff, "Free Cont. %i", i+1);
  }
  ExtraButtonVec[ShapeButtonNo[i+1]]->SetText(buff);
  
  FFrame->ShapeFixed[i+1] = !(FFrame->ShapeFixed[i+1]);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitFrameContent::FixShapeFeeder(int i, int j){
  
  int firstPar = fManager3D->GetNParsAlignment() + fManager3D->GetNParsDet() + fManager3D->GetNParsBG() + fManager3D->GetNParsShapeShortLived() + fManager3D->GetNParsAngDist();
  if(i>=0){ //it's not the LOI
    //add pars for LOI feeders
    for(unsigned int f=0; f<fManager3D->GetLOIFeeders()->size(); f++) firstPar+=(*(fManager3D->GetLOIFeeders()))[f].npars;
    
    //pars for preceding contaminants
    for(int s=0; s<i; s++){
      firstPar+=(*(fManager3D->GetContVec()))[s].npars;
      for(unsigned int f=0; f<((*(fManager3D->GetContVec()))[s].FeederVec).size(); f++) firstPar+=((*(fManager3D->GetContVec()))[s].FeederVec)[f].npars;
    }
    //pars for this contaminant shape  and preceding feeders
    firstPar+=(*(fManager3D->GetContVec()))[i].npars;
    for(int f=0; f<j; f++) firstPar+=((*(fManager3D->GetContVec()))[i].FeederVec)[f].npars;
  }else{ //it's the LOI
    //preceding LOI feeders
    for(int f=0; f<j; f++) firstPar+=(*(fManager3D->GetLOIFeeders()))[f].npars;
  }
  int lastPar=0;
  if(i>=0) lastPar = firstPar + ((*(fManager3D->GetContVec()))[i].FeederVec)[j].npars - 1;
  else lastPar = firstPar + (*(fManager3D->GetLOIFeeders()))[j].npars - 1;
  
  if(FFrame->ShapeFeederFixed[i+1][j]){
    UnFixPars(firstPar, lastPar);
    
    if(i==-1) sprintf(buff, "Fix LOI feeder %i", j+1);
    else sprintf(buff, "Fix Cont. %i feeder %i", i+1, j+1);
  }else{
    FixPars(firstPar, lastPar);
    
    if(i==-1) sprintf(buff, "Free LOI feeder %i", j+1);
    else sprintf(buff, "Free Cont. %i feeder %i", i+1, j+1);
  }
  ExtraButtonVec[ShapeFeederButtonNo[i+1][j]]->SetText(buff);
  
  FFrame->ShapeFeederFixed[i+1][j] = !(FFrame->ShapeFeederFixed[i+1][j]);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitFrameContent::FixPars(int first, int last){
  int FieldNo=0;
  
  //first apply, then fixed
  ApplyPars(false);
  
  for(int par=first; par<=last; par++){
      //also possible to fix pars that are not accessible in the fit frame - but they should be fixed from other functions anyways!
      fManager3D->FixPar(par, fManager3D->GetStartPar(par));      
      
      //check if there is a parameter field for this parameter, otherwise continue
      if(ParNoFieldMap[par]) FieldNo = ParNoFieldMap[par]-1;
      else continue;
      
      //change button color to green, remove limits of the number entry field
      ButtonFixedVec[FieldNo]->ChangeBackground(red);
      FitValVec[FieldNo]->SetLimits(TGNumberFormat::kNELLimitMinMax, fManager3D->GetStartPar(par),  fManager3D->GetStartPar(par)); 
  }
  
  //recalc chiSq/FCN
  FFrame->SetFCN(fManager3D->GetLastFCN());
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitFrameContent::UnFixPars(int first, int last){
  
  int FieldNo=0;
  for(int par=first; par<=last; par++){
      //check if there is a parameter field for this parameter, otherwise continue
      if(ParNoFieldMap[par]) FieldNo = ParNoFieldMap[par]-1;
      else continue;
      
      //can only unfix parameters that have a field in the fit frame
      fManager3D->UnFixPar(par);
      
      //change button color to green, remove limits of the number entry field
      ButtonFixedVec[FieldNo]->ChangeBackground(green);
      
      //if there is still a limiting condition, set limit for the number entry field accordingly
      if(fManager3D->IsRanged(par)) FitValVec[FieldNo]->SetLimits(TGNumberFormat::kNELLimitMinMax, (fManager3D->GetRangeLO(par)), (fManager3D->GetRangeHI(par)));
      else FitValVec[FieldNo]->SetLimits(TGNumberFormat::kNELNoLimits);
  }
  
  //recalc chiSq/FCN
  FFrame->SetFCN(fManager3D->GetLastFCN());
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitFrameContent::ToggleFixed(int par){
  //check if there is a parameter field for this parameter, otherwise return
  if(ParNoFieldMap[par]==0) return;
  
  if(fManager3D->IsFixed(par)){
      UnFixPars(par, par);      
  }else{
      ApplyPars(false);
      FixPars(par, par);
  }
  
  //recalc chiSq/FCN
  FFrame->SetFCN(fManager3D->GetLastFCN());
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitFrameContent::ToggleLimit(int par){
  int FieldNo=0;
  //check if there is a parameter field for this parameter, otherwise return
  if(ParNoFieldMap[par]) FieldNo = ParNoFieldMap[par]-1;
  else return;

  if(fManager3D->IsRanged(par)){
    fManager3D->UnRangePar(par);
    ButtonLimitedVec[FieldNo]->ChangeBackground(gray);
    
    //if not fixed, no limits for the number entry field
    if(!fManager3D->IsFixed(par)) FitValVec[FieldNo]->SetLimits(TGNumberFormat::kNELNoLimits); 
  }else{
    if(LimitP) delete LimitP;
    LimitP = new LimitPar(FFrame->GetTGwin(), FFrame, par);
    gClient->WaitForUnmap(LimitP);
    if(fManager3D->IsRanged(par)){	//limitPar window wasn't cancelled...
	ButtonLimitedVec[FieldNo]->ChangeBackground(yellow);
		
	Double_t oldValue=FitValVec[FieldNo]->GetNumber();
	
	//if not fixed, set limits for the number entry field
	if(!fManager3D->IsFixed(par)) FitValVec[FieldNo]->SetLimits(TGNumberFormat::kNELLimitMinMax, (fManager3D->GetRangeLO(par)), (fManager3D->GetRangeHI(par)));
	
	//values of the parameters may have changed due to limits
	if(FitValVec[FieldNo]->GetNumber() != oldValue) ApplyPars(true);
    }
  }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitFrameContent::ToggleShowAlign(){
  
  FFrame->ShowAlign = !(FFrame->ShowAlign);
  //remove the frame with the Hide/Show BG button -> it calls this function, otherwise seg fault if I remove the button
  Fit_pars_VFrame->RemoveFrame(HFrameVec[AlignHeadNo]);
  PlaceContent();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitFrameContent::ToggleShowResp(){
  
  FFrame->ShowDetPar = !(FFrame->ShowDetPar);
  //remove the frame with the Hide/Show BG button -> it calls this function, otherwise seg fault if I remove the button
  Fit_pars_VFrame->RemoveFrame(HFrameVec[RespHeadNo]);
  PlaceContent();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitFrameContent::ToggleShowBG(){
  
  FFrame->ShowBG = !(FFrame->ShowBG);
  //remove the frame with the Hide/Show BG button -> it calls this function, otherwise seg fault if I remove the button
  Fit_pars_VFrame->RemoveFrame(HFrameVec[BGheadNo]);
  PlaceContent();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitFrameContent::ToggleShowShape(int i){
  
  FFrame->ShowShape[i+1] = !(FFrame->ShowShape[i+1]);
  //remove the frame with the Hide/Show BG button -> it calls this function, otherwise seg fault if I remove the button
  Fit_pars_VFrame->RemoveFrame(HFrameVec[ShapeHeadNo[i+1]]);
  PlaceContent();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitFrameContent::ToggleShowShapeFeeder(int i, int j){
  
  FFrame->ShowShapeFeeder[i+1][j] = !(FFrame->ShowShapeFeeder[i+1][j]);
  //remove the frame with the Hide/Show BG button -> it calls this function, otherwise seg fault if I remove the button
  Fit_pars_VFrame->RemoveFrame(HFrameVec[ShapeFeederHeadNo[i+1][j]]);
  PlaceContent();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitFrameContent::ToggleShowAlignExcl(){
  
  FFrame->ShowAlignExcl = !(FFrame->ShowAlignExcl);
  //remove the frame with the Hide/Show BG button -> it calls this function, otherwise seg fault if I remove the button
  Fit_pars_VFrame->RemoveFrame(HFrameVec[AlignHeadNo+2]);
  PlaceContent();
}
//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitFrameContent::ToggleShowRespExcl(){
  
  FFrame->ShowDetParExcl = !(FFrame->ShowDetParExcl);
  //remove the frame with the Hide/Show BG button -> it calls this function, otherwise seg fault if I remove the button
  Fit_pars_VFrame->RemoveFrame(HFrameVec[RespHeadNo+2]);
  PlaceContent();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitFrameContent::ToggleShowBGexcl(){
  
  FFrame->ShowBGexcl = !(FFrame->ShowBGexcl);
  //remove the frame with the Hide/Show BG button -> it calls this function, otherwise seg fault if I remove the button
  Fit_pars_VFrame->RemoveFrame(HFrameVec[BGheadNo+2]);
  PlaceContent();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitFrameContent::ApplyPars(bool DoCalc){
  for(unsigned int i=0; i<FitValVec.size(); i++){
    fManager3D->SetStartPar(FieldParNoMap[i]-1, FitValVec[i]->GetNumber());
  }
 
  //distribute the parameters
  fManager3D->DistributeCommonParList();
  fManager3D->ApplyPars();
 
  if(DoCalc){
    Double_t fcn=fManager3D->GetFCN();
    FFrame->SetFCN(fcn);
  }
  
  if(fManager3D->GetFitFramPlotWin()) fManager3D->GetFitFramPlotWin()->Update(false);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitFrameContent::ReadPars(){
  for(unsigned int i=0; i<FitValVec.size(); i++){
    FitValVec[i]->SetNumber(fManager3D->GetStartPar(FieldParNoMap[i]-1));
  }
  
  FFrame->SetFCN(fManager3D->GetLastFCN());
}