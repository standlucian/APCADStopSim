/// ****************************************************************
/// ** FILE: GUIresponseFunc.cxx
/// ** provides GUI for setting detector response functions
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#include "GUIresponseFunc.h"
#include "uiscale.h"
#include "detResponse.h"

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

ResponseFuncFrame::ResponseFuncFrame(TGCompositeFrame* cont) : TGVerticalFrame(cont){
  
  InitFriends();
  histoResp=NULL;
  histoGauss=NULL;
  histoTail=NULL;
  histoStep=NULL;
  container=cont;
  
  curAngle = 0;
  
  //test spectrum
  testSpec = new gammaSpec(1, 1000.-20.5, 1000.+20.5, 0.25);
  
  //array for response parameters
  RespPars = new Double_t[fManager3D->GetMaxNParsResp()];
  
  cont->AddFrame(this, new TGLayoutHints(kLHintsExpandX | kLHintsExpandY | kLHintsFillY | kLHintsFillX, 0,0,0,0));
  
  //Fit Function Type
  gf = new TGGroupFrame(this, new TGString("Response Function Type"));
  AddFrame(gf, new TGLayoutHints(kLHintsExpandX | kLHintsTop, UIS(5),UIS(5),UIS(5),0));

          hf = new TGHorizontalFrame(gf, UIS(220), UIS((fManager3D->n_RespFuncTypes/4)*20+60), kFixedSize);
          gf->AddFrame(hf, new TGLayoutHints(kLHintsLeft | kLHintsCenterY | kLHintsExpandX | kLHintsExpandY, 0,0,0,0));
                  
		 type_vf = new TGVerticalFrame(hf, UIS(375), UIS(56));
                  hf->AddFrame(type_vf, new TGLayoutHints(kLHintsLeft| kLHintsCenterY | kLHintsExpandY, 0,0,0,0));
	  
                  Bgroup = new TGVButtonGroup(type_vf);
                          type_vf->AddFrame(Bgroup, new TGLayoutHints(kLHintsLeft | kLHintsCenterY | kLHintsExpandY, 0,0,0,0));
			  
			  //there are 3 basic response function types. for each of them, a stepf-function can be added and the width can be a function of energy.
			  //each of the cases is treated as a seperate response-function.
			  
			  //first quarter of step-functions: 	No step-function, No energy-dependence
			  //second quarter:			step-function, No energy-dependence
			  //third quarter:			No step-function, energy-dependence
			  //fourth quarter:			step-function, energy-dependence
			  
                          for(int i=0; i<fManager3D->n_RespFuncTypes/4; i++){	//loop over basic response function types
                            ChoiceVec.push_back(new TGRadioButton(Bgroup, fManager3D->GetRespFuncTypeDescription(i), i));
                            ChoiceVec.back()->Associate(Bgroup);
			    if((*sInfo).respFtype%(fManager3D->n_RespFuncTypes/4) == i) ChoiceVec.back()->SetState(kButtonDown); //select buton for basic response function type
                          }
		  
		  efunc_check = new TGCheckButton(type_vf, "Peak width is function of energy: w=w0+w1*sqrt(E)");
		  type_vf->AddFrame(efunc_check, new TGLayoutHints(kLHintsLeft | kLHintsBottom,UIS(15),0,0,0));
		  
			  if((*sInfo).respFtype >= fManager3D->n_RespFuncTypes/2) efunc_check->SetState(kButtonDown, kTRUE);      
			  else efunc_check->SetState(kButtonUp, kTRUE);
                  
		  Step_check = new TGCheckButton(type_vf, "Add step-function");
		  type_vf->AddFrame(Step_check, new TGLayoutHints(kLHintsLeft | kLHintsBottom,UIS(15),0,0,0));
		  
			  if((*sInfo).respFtype%(fManager3D->n_RespFuncTypes/2) >= fManager3D->n_RespFuncTypes/4) Step_check->SetState(kButtonDown, kTRUE);      
			  else Step_check->SetState(kButtonUp, kTRUE);
			  
                  button_vf = new TGVerticalFrame(hf, UIS(120), UIS(56), kFixedSize);
                  hf->AddFrame(button_vf, new TGLayoutHints(kLHintsCenterX| kLHintsCenterY, 0,0,0,0));
                                          
                          buttonSetType = new TGTextButton(button_vf, "Set Function Type");
                          button_vf->AddFrame(buttonSetType, new TGLayoutHints(kLHintsCenterX|kLHintsExpandX|kLHintsFillX|kLHintsCenterY,UIS(5),0,UIS(3),UIS(3)));
                          buttonSetType->Connect("Clicked()","ResponseFuncFrame",this,"SetRespFuncType()");
                          buttonSetType->Resize(UIS(120), UIS(20));
  
  LowerHF = new TGHorizontalFrame(this,UIS(100),UIS(26),kHorizontalFrame);
  AddFrame(LowerHF, new TGLayoutHints(kLHintsExpandX | kLHintsFillX| kLHintsExpandY,UIS(2),UIS(2),UIS(2),UIS(2)));
      
       //Frame for Parameters and Buttons
       LeftVF = new TGVerticalFrame(LowerHF,UIS(10),UIS(10),kVerticalFrame);
    
           // Top Labels
           TGHorizontalFrame *LabelHF = new TGHorizontalFrame(LeftVF,UIS(100),UIS(22),kHorizontalFrame);
            
               TGLabel *VarLabel = new TGLabel(LabelHF,"Variable");
               VarLabel->SetTextFont(fClient->GetFont(UIFont("-*-helvetica-bold-*-*-*-14-*-*-*-*-*-*-*"))->GetFontStruct());
               LabelHF->AddFrame(VarLabel, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(51),UIS(2),UIS(2),UIS(2)));
            
               TGLabel *ValLabel = new TGLabel(LabelHF,"Value");
               ValLabel->SetTextFont(fClient->GetFont(UIFont("-*-helvetica-bold-*-*-*-14-*-*-*-*-*-*-*"))->GetFontStruct());
               LabelHF->AddFrame(ValLabel, new TGLayoutHints(kLHintsRight | kLHintsTop,UIS(2),UIS(52),UIS(2),UIS(2)));
            
           LeftVF->AddFrame(LabelHF, new TGLayoutHints(kLHintsTop | kLHintsExpandX,UIS(2),UIS(2),UIS(2),UIS(2)));
           
           ParsVF = new TGVerticalFrame(LeftVF,UIS(10),UIS(10),kVerticalFrame);
	   
	  int offset=fManager3D->GetNParsAlignment();
  
           // Parameter Names and Values
           for(int i=0; i<fManager3D->GetNParsResp((*sInfo).respFtype); i++){
             VarHFvec.push_back(new TGHorizontalFrame(ParsVF,UIS(100),UIS(26),kHorizontalFrame));
                VarLabelVec.push_back(new TGLabel(VarHFvec.back(),fManager3D->GetRespParDescription((*sInfo).respFtype,i)));
                VarHFvec.back()->AddFrame(VarLabelVec.back(), new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(27),UIS(2),UIS(2),UIS(2)));
             
                VarNumberVec.push_back(new TGNumberEntryField(VarHFvec.back(), -1,fManager3D->GetStartPar(curAngle*fManager3D->GetNParsResp() + i + offset), TGNumberFormat::kNESReal,TGNumberFormat::kNEANonNegative));
                VarNumberVec.back()->SetWidth(UIS(75));
                VarHFvec.back()->AddFrame(VarNumberVec.back(), new TGLayoutHints(kLHintsCenterX | kLHintsRight | kLHintsTop,UIS(2),UIS(25),UIS(2),UIS(2)));
          
             ParsVF->AddFrame(VarHFvec.back(), new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsExpandX,UIS(2),UIS(2),UIS(2),UIS(2)));
           }
           
           LeftVF->AddFrame(ParsVF, new TGLayoutHints(kLHintsExpandX | kLHintsExpandY,0,0,0,0));
           
           // The Text Buttons
           TGHorizontalFrame *ButtonHF1 = new TGHorizontalFrame(LeftVF,UIS(100),UIS(22),kHorizontalFrame);
               
               TGTextButton *ImportButton = new TGTextButton(ButtonHF1,"Import Pars");
               ImportButton->SetTextJustify(36);
               ImportButton->SetMargins(0,0,0,0);
               ImportButton->SetWrapLength(-1);
               ImportButton->Resize(UIS(117),UIS(22));
               ImportButton->Connect("Clicked()","ResponseFuncFrame",this,"ImportPars()");
               ButtonHF1->AddFrame(ImportButton, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsExpandX,0,0,0,0));
           
               TGTextButton *ExportButton = new TGTextButton(ButtonHF1,"Export Pars");
               ExportButton->SetTextJustify(36);
               ExportButton->SetMargins(0,0,0,0);
               ExportButton->SetWrapLength(-1);
               ExportButton->Resize(UIS(118),UIS(22));
               ExportButton->Connect("Clicked()","ResponseFuncFrame",this,"ExportPars()");
               ButtonHF1->AddFrame(ExportButton, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsExpandX,0,0,0,0));
        
           LeftVF->AddFrame(ButtonHF1, new TGLayoutHints(kLHintsLeft | kLHintsBottom | kLHintsExpandX,UIS(2),UIS(2),UIS(2),UIS(2)));
           
               TGTextButton *SetAllButton = new TGTextButton(LeftVF, "Set Response for all Angles");
               SetAllButton->SetTextJustify(36);
               SetAllButton->SetMargins(0,0,0,0);
               SetAllButton->SetWrapLength(-1);
               SetAllButton->Resize(UIS(117),UIS(22));
               SetAllButton->Connect("Clicked()","ResponseFuncFrame",this,"SetResponseAll()");
               LeftVF->AddFrame(SetAllButton, new TGLayoutHints(kLHintsLeft | kLHintsBottom | kLHintsExpandX,UIS(2),UIS(2),UIS(2),0));
           
               TGTextButton *SetButton = new TGTextButton(LeftVF,"Set Response for this Angle");
               SetButton->SetTextJustify(36);
               SetButton->SetMargins(0,0,0,0);
               SetButton->SetWrapLength(-1);
               SetButton->Resize(UIS(118),UIS(22));
               SetButton->Connect("Clicked()","ResponseFuncFrame",this,"SetResponse()");
               LeftVF->AddFrame(SetButton, new TGLayoutHints(kLHintsLeft | kLHintsBottom | kLHintsExpandX,UIS(2),UIS(2),UIS(2),0));
	       
               TGTextButton *CheckButton = new TGTextButton(LeftVF,"Check Response");
               CheckButton->SetTextJustify(36);
               CheckButton->SetMargins(0,0,0,0);
               CheckButton->SetWrapLength(-1);
               CheckButton->Resize(UIS(117),UIS(22));
               CheckButton->Connect("Clicked()","ResponseFuncFrame",this,"CheckResponse()");
               LeftVF->AddFrame(CheckButton, new TGLayoutHints(kLHintsLeft | kLHintsBottom | kLHintsExpandX,UIS(2),UIS(2),UIS(2),0));

        
       //angle selector
       TGHorizontalFrame *angle_hf = new TGHorizontalFrame(LeftVF,UIS(100),UIS(22),kHorizontalFrame);
           // one angle back button
           
             TGTextButton* GoThetaBack_button = new TGTextButton(angle_hf,"<");
             GoThetaBack_button->SetTextJustify(36);
             GoThetaBack_button->SetMargins(0,0,0,0);
             GoThetaBack_button->SetWrapLength(-1);
             GoThetaBack_button->Resize(UIS(15),UIS(22));
             GoThetaBack_button->Connect("Clicked()","ResponseFuncFrame",this,"SelectAngle(=-1)");
             angle_hf->AddFrame(GoThetaBack_button, new TGLayoutHints(kLHintsCenterX | kLHintsTop,UIS(2),UIS(2),UIS(2),0));
            
             // combo box
             Combo = new TGComboBox(angle_hf,-1,kHorizontalFrame | kSunkenFrame | kDoubleBorder | kOwnBackground);
             Combo->Resize(UIS(120),UIS(22));
             for (int i = 0; i < fManager3D->GetThetaBins(); i++) {
                char tmp[20];
                sprintf(tmp, "%i) %.2f deg",i+1, fManager3D->GetTheta(i));
                Combo->AddEntry(tmp, i);
             }         
             Combo->Select(0);
             Combo->Connect("Selected(Int_t)", "ResponseFuncFrame", this, "SelectAngle(Int_t)");
             angle_hf->AddFrame(Combo, new TGLayoutHints(kLHintsCenterX | kLHintsTop,UIS(4),UIS(4),UIS(1),0));
             
             // one angle forward button
             TGTextButton* GoThetaForward_button = new TGTextButton(angle_hf,">");
             GoThetaForward_button->SetTextJustify(36);
             GoThetaForward_button->SetMargins(0,0,0,0);
             GoThetaForward_button->SetWrapLength(-1);
             GoThetaForward_button->Resize(UIS(15),UIS(22));
             GoThetaForward_button->Connect("Clicked()","ResponseFuncFrame",this,"SelectAngle(=-2)");
             angle_hf->AddFrame(GoThetaForward_button, new TGLayoutHints(kLHintsLeft | kLHintsCenterX | kLHintsTop,UIS(1),0,UIS(1),0));
           
           LeftVF->AddFrame(angle_hf, new TGLayoutHints(kLHintsLeft | kLHintsBottom | kLHintsExpandX,UIS(2),UIS(2),UIS(2),UIS(2)));
           



   LowerHF->AddFrame(LeftVF, new TGLayoutHints(kLHintsLeft | kLHintsExpandY,UIS(2),UIS(2),UIS(2),UIS(2)));

   // embedded canvas
   TRootEmbeddedCanvas *EmbCanvas = new TRootEmbeddedCanvas(0,LowerHF);
   LowerHF->AddFrame(EmbCanvas, new TGLayoutHints(kLHintsFillX | kLHintsFillY | kLHintsExpandX | kLHintsExpandY,UIS(2),UIS(2),UIS(2),UIS(2)));
   
   plot_canvas = EmbCanvas->GetCanvas();
   plot_canvas->SetBorderMode(0);
  
   CheckResponse();
  
  MapSubwindows();    
  Layout();
  MapWindow();  
  
  cont->Layout();
  
  plot_canvas->Modified();
  plot_canvas->Update();
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

ResponseFuncFrame::~ResponseFuncFrame(){
    SetCleanup(kDeepCleanup);
    Cleanup();
    delete testSpec;
    delete[] RespPars;
    if(histoResp) delete histoResp;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void ResponseFuncFrame::SetRespFuncType(){
  bool goOn=true;
  int i=-1;
  int addType=0;
  if(Step_check->IsDown()) addType+=fManager3D->n_RespFuncTypes/4;
  if(efunc_check->IsDown()) addType+=fManager3D->n_RespFuncTypes/2;
  
  while(goOn){
    i++;
    if(ChoiceVec[i]->IsOn()){
      goOn=false;
      if((*sInfo).respFtype!=i+addType){
	  int oldRType=(*sInfo).respFtype;
          (*sInfo).respFtype=i+addType;
          fManager3D->InitDetPars(oldRType);
          fManager3D->ConstructCommonParList();
          Update();
          CheckResponse();
      }
    }
  }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void ResponseFuncFrame::Update(){
  
  for(unsigned int i=0; i<VarHFvec.size(); i++){
    VarHFvec[i]->SetCleanup(kDeepCleanup);
    VarHFvec[i]->Cleanup();
  }

  ParsVF->SetCleanup(kDeepCleanup);
  ParsVF->Cleanup();

  VarLabelVec.clear();
  VarNumberVec.clear();
  VarHFvec.clear();
  
  LeftVF->RemoveFrame(ParsVF);
  delete ParsVF;
  
  ParsVF = new TGVerticalFrame(LeftVF,UIS(10),UIS(10),kVerticalFrame);
  
	  int offset=fManager3D->GetNParsAlignment();
  
           // Parameter Names and Values
           for(int i=0; i<fManager3D->GetNParsResp(); i++){
             VarHFvec.push_back(new TGHorizontalFrame(ParsVF,UIS(100),UIS(26),kHorizontalFrame));
                VarLabelVec.push_back(new TGLabel(VarHFvec.back(),fManager3D->GetRespParDescription((*sInfo).respFtype,i)));
                VarHFvec.back()->AddFrame(VarLabelVec.back(), new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(27),UIS(2),UIS(2),UIS(2)));
             
                VarNumberVec.push_back(new TGNumberEntryField(VarHFvec.back(), -1,fManager3D->GetStartPar(curAngle*fManager3D->GetNParsResp() + i + offset), TGNumberFormat::kNESReal,TGNumberFormat::kNEANonNegative));
                VarNumberVec.back()->SetWidth(UIS(75));
                VarHFvec.back()->AddFrame(VarNumberVec.back(), new TGLayoutHints(kLHintsCenterX | kLHintsRight | kLHintsTop,UIS(2),UIS(25),UIS(2),UIS(2)));
          
             ParsVF->AddFrame(VarHFvec.back(), new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsExpandX,UIS(2),UIS(2),UIS(2),UIS(2)));
           }
           
           LeftVF->AddFrame(ParsVF, new TGLayoutHints(kLHintsExpandX | kLHintsExpandY,0,0,0,0));
           
  container->MapSubwindows();    
  container->Layout();
  container->MapWindow();  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void ResponseFuncFrame::CheckResponse(){
  
  // Copy Parameters
  for(unsigned int i=0; i<VarNumberVec.size(); i++){
      RespPars[i]=VarNumberVec[i]->GetNumber();
  }
  
  Double_t fwhm=RespPars[0];
  Int_t offset=0;
  if(efunc_check->IsDown()){
    fwhm+=sqrt(1000.)*RespPars[1];
    offset=1;
  }
  Double_t erf_norm=1.6651092222/fwhm;
  
  //clear test Spectrum
  testSpec->Clear();
  
  //Calculate Full Response
  if(ChoiceVec[0]->IsOn()){	//Gaussian response selected
    GaussianResponse GaussResp(RespPars, 0, offset);
    GaussResp.Response(1000.,1, fwhm, erf_norm, testSpec);
    if(Step_check->IsDown()) GaussResp.StepFunc(1000.,RespPars[VarNumberVec.size()-1]/100., fwhm, erf_norm, testSpec);
  }else if(ChoiceVec[1]->IsOn()){	//GAMANAL-type response selected
      GamanalResponse GamanalResp(RespPars, 0, offset);
      GamanalResp.Response(1000., 1, fwhm, erf_norm, testSpec);
    if(Step_check->IsDown()) GamanalResp.StepFunc(1000.,RespPars[VarNumberVec.size()-1]/100., fwhm, erf_norm, testSpec);
  }else if(ChoiceVec[2]->IsOn()){	//HYPERMET-type response selected
      HypermetResponse HypermetResp(RespPars, 0, offset);
      HypermetResp.Response(1000., 1, fwhm, erf_norm, testSpec);
    if(Step_check->IsDown()) HypermetResp.StepFunc(1000.,RespPars[VarNumberVec.size()-1]/100., fwhm, erf_norm, testSpec);
  }
  
  //export testSpec into root histogram
  if(histoResp) delete histoResp;
  histoResp=histoHandler->exportSpec(testSpec, "RespFunc", "", 0);
  
  //plot it
  plot_canvas->cd();
  histoResp->SetLineColor(2);
  histoResp->SetLineWidth(2);
  histoResp->SetStats(0);
  histoResp->SetMinimum(0.0001);
  histoResp->Draw();
  
  //plot componenets of the Response function
  if(!ChoiceVec[0]->IsOn() || Step_check->IsDown()){	//only multiple components if response is NOT gaussian OR have step-function
    
    ///Gaussian Part
    //Set Tail fraction to zero
    RespPars[1+offset]=0.;
    
    //clear test Spectrum
    testSpec->Clear();
    
    //calculate peak
    if(ChoiceVec[0]->IsOn()){	//Gaussian response selected
      GaussianResponse GaussResp(RespPars, 0, offset);
      GaussResp.Response(1000.,1, fwhm, erf_norm, testSpec);
    }else if(ChoiceVec[1]->IsOn()){ // GAMANAL-type response
      GamanalResponse GamanalResp(RespPars, 0, offset);
      GamanalResp.Response(1000., 1-VarNumberVec[1+offset]->GetNumber(), fwhm, erf_norm, testSpec);//Peak Area: 1 - fractionTail
    }else if(ChoiceVec[2]->IsOn()){ // HYPERMET-type response
      HypermetResponse HypermetResp(RespPars, 0, offset);
      HypermetResp.Response(1000., 1-VarNumberVec[1+offset]->GetNumber(), fwhm, erf_norm, testSpec);//Peak Area: 1 - fractionTail
    }
    
    //export testSpec into root histogram
    if(histoGauss) delete histoGauss;
    histoGauss=histoHandler->exportSpec(testSpec, "RespFunc - Gauss", "", 0);
    
    histoGauss->SetLineColor(4);
    histoGauss->SetLineWidth(1);
    histoGauss->SetLineStyle(2);
    histoGauss->SetStats(0);
    histoGauss->Draw("same");
    
    ///Tail
    //SetTail to 100%
    RespPars[1+offset]=1;
    
    //clear test Spectrum
    testSpec->Clear();
    
    //calculate peak
    if(ChoiceVec[1]->IsOn()){ // GAMANAL-type response
      GamanalResponse GamanalResp(RespPars, 0, offset);
      GamanalResp.Response(1000., VarNumberVec[1+offset]->GetNumber(), fwhm, erf_norm, testSpec);//Peak Area: fractionTail
    }else if(ChoiceVec[2]->IsOn()){ // HYPERMET-type response
      HypermetResponse HypermetResp(RespPars, 0, offset);
      HypermetResp.Response(1000., VarNumberVec[1+offset]->GetNumber(), fwhm, erf_norm, testSpec);//Peak Area: fractionTail
    }
    
    if(histoTail) delete histoTail;
    histoTail=histoHandler->exportSpec(testSpec, "RespFunc - Tail", "", 0);

    histoTail->SetLineColor(1);
    histoTail->SetLineWidth(1);
    histoTail->SetLineStyle(2);
    histoTail->SetStats(0);
    histoTail->Draw("same");
    
    
    ///Step-Function
    if(Step_check->IsDown()){
      //clear test Spectrum
      testSpec->Clear();
      
      //re-set parameter
      RespPars[VarNumberVec.size()-1] = VarNumberVec.back()->GetNumber();
    
      if(ChoiceVec[0]->IsOn()){	//Gaussian response selected
	GaussianResponse GaussResp(RespPars, 0, offset);
	GaussResp.StepFunc(1000.,RespPars[VarNumberVec.size()-1]/100., fwhm, erf_norm, testSpec);
      }else if(ChoiceVec[1]->IsOn()){ // GAMANAL-type response
	GamanalResponse GamanalResp(RespPars, 0, offset);
	GamanalResp.StepFunc(1000.,RespPars[VarNumberVec.size()-1]/100., fwhm, erf_norm, testSpec);
      }else if(ChoiceVec[2]->IsOn()){ // HYPERMET-type response
	HypermetResponse HypermetResp(RespPars, 0, offset);
	HypermetResp.StepFunc(1000.,RespPars[VarNumberVec.size()-1]/100., fwhm, erf_norm, testSpec);
      }
      
      if(histoStep) delete histoStep;
      histoStep=histoHandler->exportSpec(testSpec, "RespFunc - Tail", "", 0);

      histoStep->SetLineColor(3);
      histoStep->SetLineWidth(1);
      histoStep->SetLineStyle(2);
      histoStep->SetStats(0);
      histoStep->Draw("same");
    }
    
    //Draw again - line should be on top, but also give the heigt of the spectrum
//     histoResp->Draw("same");
    
  }
  
  plot_canvas->Modified();
  plot_canvas->Update();  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void ResponseFuncFrame::SetResponse(){
  
  int ThisAngle = Combo->GetSelected();
  int offset=fManager3D->GetNParsAlignment();
  
  for(int i=0; i<fManager3D->GetNParsResp(); i++){
    fManager3D->SetStartPar(ThisAngle*fManager3D->GetNParsResp() + i + offset, VarNumberVec[i]->GetNumber());
  }
  
  fManager3D->DistributeCommonParList();
  
  //update plot
  CheckResponse();
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void ResponseFuncFrame::SetResponseAll(){
  int offset=fManager3D->GetNParsAlignment();
  
  for(int t=0; t<fManager3D->GetThetaBins(); t++){
    for(int i=0; i<fManager3D->GetNParsResp(); i++){
      fManager3D->SetStartPar(t*fManager3D->GetNParsResp() + i + offset, VarNumberVec[i]->GetNumber());
    }
  }
  
  fManager3D->DistributeCommonParList();
  
  //update plot
  CheckResponse();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void ResponseFuncFrame::ExportPars(){
  const char *filetypes[] = {  "ACPAD response function files",    "*.resp",
                                        "All files",     "*",
                                        0,               0 };
  TGFileInfo fi;
  fi.fFileTypes = filetypes;
  fi.fIniDir    = StrDup(sHandler->GetCWD());
  fi.fOverwrite = kFALSE;
  new TGFileDialog(fClient->GetRoot(), this, kFDSave, &fi);
  
  string tmp_string;
  if(fi.fFilename){
      tmp_string = string(fi.fFilename);
                
      //check for file ending - must be "*.dsam"
      if(tmp_string.substr(tmp_string.length() -5,5)!= ".resp"){
          tmp_string.append(".resp");
      }
      
      cout << "** Exporting response function parameters to file '" << tmp_string << "'" << endl;
      
      int offset=fManager3D->GetNParsAlignment();
      
      ofstream of(const_cast<char*>(tmp_string.c_str()), ios::out | ios::trunc); // output file
      of << (*sInfo).respFtype << endl;
      for(int i=0; i<fManager3D->GetNParsDet(); i++){
        of << fManager3D->GetTheta(int(i/fManager3D->GetNParsResp())) << "  " << fManager3D->GetStartPar(i+offset) << endl;
      }
      of. close();
      
      
  }else{
      new ShowMessage(0,0, (char*) "Didn't receive a valid filename, parameters not exported!");
      return;
  }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void ResponseFuncFrame::ImportPars(){
  const char *filetypes[] = {  "ACPAD response function files",    "*.resp",
                                        "All files",     "*",
                                        0,               0 };
					
  TGFileInfo fi;
  fi.fFileTypes = filetypes;
  fi.fIniDir    = StrDup(sHandler->GetCWD());
  new TGFileDialog(fClient->GetRoot(), this, kFDOpen, &fi);
  
  if(fi.fFilename){
      ifstream fs;
      string tmp_string(fi.fFilename);
      
      cout << "** Importing response function parameters from file '" << tmp_string << "'" << endl;
      fs.open(const_cast<char*>(tmp_string.c_str())); // data file
      
      string OneLine;
      Int_t linecount=0;
      
      //read first line (contains the response function type)
      getline(fs, OneLine);
      istringstream isst;
      isst.clear();
      isst.str(OneLine);
      
      //Read the first line as an integer
      Int_t new_respType=0;
      isst >> new_respType;
      
      //check if number read from the file can be a response function type
      if(new_respType < 0 || new_respType>FitManager3D::n_RespFuncTypes){
        new ShowMessage(gClient->GetRoot(), this, (char*) "An unknown Response Function type was specified in the file.");
        return;
      }
      
      char mess[200];
      
      //set the response function type      
      ChoiceVec[(*sInfo).respFtype%(fManager3D->n_RespFuncTypes/4)]->SetState(kButtonUp); 
      
      if(new_respType%(fManager3D->n_RespFuncTypes/2) >= (fManager3D->n_RespFuncTypes/4)){
	Step_check->SetState(kButtonDown);
      }else{
	Step_check->SetState(kButtonUp);
      }
      
      if(new_respType >= fManager3D->n_RespFuncTypes/2){
	efunc_check->SetState(kButtonDown);
      }else{
	efunc_check->SetState(kButtonUp);
      }
      
      ChoiceVec[new_respType%(fManager3D->n_RespFuncTypes/4)]->SetState(kButtonDown); 
         
      SetRespFuncType();
      
      //read the parameters line by line
      // lines contain 'angle \t paramter'
      Double_t angle;
      Double_t par;
      isst.clear();
      
      bool problems_angle=false;
      bool problems_npars=false;
      Int_t parcount=0;
      Double_t lastangle=0;
      
      int offset=fManager3D->GetNParsAlignment();
      
      while(!fs.eof() && linecount < fManager3D->GetNParsDet()){
          getline(fs, OneLine);
          if(!OneLine.empty()){   //drop empty lines
            isst.str(OneLine);
            isst >> angle >> par;
            isst.clear();
            
            //Set paramter in FitManager3D's common parameterlist
            fManager3D->FixPar(offset+linecount, par);
            
            //check if number of parameters in the file given for one angle equals the number of parameters expected for the respective response function type
            if(linecount){  //makes sense only after the second parameter / angle has been read from the file
              if(lastangle!=angle){ //now reading parameter for a new angle bin
                if(parcount != fManager3D->GetNParsResp()) problems_npars=true;
                parcount=0;
              }
            }
            parcount++;
            
            //check if angles given in the file coincide with the angles in this session
            //check only for the first paramter for one angle
            if(linecount%fManager3D->GetNParsResp() == 0) if(fabs(angle - fManager3D->GetTheta(int(linecount/fManager3D->GetNParsResp()))) > 1e-4) problems_angle=true;
            
            
            linecount++;
            lastangle=angle;
          }
      }
      fs.close();
      
      if(problems_npars){
        sprintf(mess, "The number of paramters per angle bin in the file doesn't match the number\nof parameters expected for the Response Function Type specified in the file\n(Expected %i parameters for Response Function Type '%s')", fManager3D->GetNParsResp(new_respType), fManager3D->GetRespFuncTypeDescription(new_respType));
        new ShowMessage(gClient->GetRoot(), this, mess);
      }else if(problems_angle){
        new ShowMessage(gClient->GetRoot(), this, (char*) "At least one of the angles given in the parameter doesn't coincide with the angles in this session.");
      }
      
      //Distribute Parameters
      fManager3D->DistributeCommonParList();
      
      //update values
      SelectAngle(Combo->GetSelected());
      
  }else{
      new ShowMessage(0,0, (char*) "Didn't receive a valid filename, parameters not imported!");
      return;
  }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void ResponseFuncFrame::SelectAngle(int i){

  int sel=Combo->GetSelected();
   
  if(i==-1){   //go back one angle
      if(sel>0){
          Combo->Select(sel-1);  //this calls this funtion again
      }
      return; 
  }
  else if(i==-2){  //go forward one angle
      if(sel<fManager3D->GetThetaBins()-1){
          Combo->Select(sel+1);  //this calls this funtion again
      }
      return; 
  }
  
  curAngle=sel;
  Update();
  CheckResponse();
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void ResponseFuncFrame::InitFriends(){
  fManager3D = FitManager3D::getInstance();
    sHandler = SessionHandler::getInstance();
    sInfo = sHandler->GetSInfoPointer();
    histoHandler = HistoHandler::getInstance();
}

