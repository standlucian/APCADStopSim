/// ****************************************************************
/// ** FILE: GUIbgFit.cxx
/// ** provides GUI for fitting background
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#include "GUIbgFit.h"
#include "uiscale.h"
#include "shapeCalculator.h"

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

BGfitFrame::BGfitFrame(TGCompositeFrame* cont) : TGVerticalFrame(cont){
    
  InitFriends();
  
  datahist=NULL;
  bghist=NULL;
  
  X1=0;
  Y1=0.;
   
  cont->AddFrame(this, new TGLayoutHints(kLHintsExpandX | kLHintsExpandY | kLHintsFillY | kLHintsFillX, 0,0,0,0));
            
          FitBGaction_embcanvas = new TRootEmbeddedCanvas("3D-Plot",this, UIS(200),UIS(400)); 
          AddFrame(FitBGaction_embcanvas, new TGLayoutHints(kLHintsExpandX|kLHintsFillX|kLHintsExpandY|kLHintsTop,0,0,0,0));
          
          FitBGaction_canvas = FitBGaction_embcanvas->GetCanvas();
          FitBGaction_canvas->SetBorderMode(0);
	  FitBGaction_canvas->Connect("RangeAxisChanged()", "BGfitFrame", this, "GetSize()");
          FitBGaction_canvas->cd();
          
          FitBGaction_canvas->Connect("ProcessedEvent(Int_t,Int_t,Int_t,TObject*)", "BGfitFrame", this, "SetBGFitRegions(Int_t,Int_t,Int_t,TObject*)");
          gPad->Connect("RangeChanged()", "BGfitFrame", this, "UpdateBGFitRegionLines(=kTRUE)");
          
          //slider
          Hslider = new TGDoubleHSlider(this, 190, kDoubleScaleNo, -1,
                                       kHorizontalFrame);
                Hslider->Connect("PositionChanged()", "BGfitFrame", this, "SliderMoved()");
                Hslider->SetRange(0,fManager3D->GetEBins());
                Hslider->SetPosition(0,fManager3D->GetEBins());
          
          AddFrame(Hslider, new TGLayoutHints(kLHintsExpandX|kLHintsFillX|kLHintsTop,UIS(5),UIS(5),0,0));
  
	  Int_t firstActive=0;
	  while(fManager3D->IsExcluded(firstActive) && firstActive<fManager3D->GetThetaBins()){
	    firstActive++;		   
	  }
	  
          if(datahist) delete datahist;
          datahist = fManager3D->GetData(firstActive);
	  char title[256];
	  sprintf(title, "Exp. Data, angular bin #%i", firstActive+1);
          datahist->SetTitle(title);
          datahist->SetStats(0);
          datahist->Draw(); 
          if(bghist) delete bghist;
	  sprintf(title, "Exp. Data + Background, angular bin #%i", firstActive+1);
          bghist = HistoHandler::getInstance()->exportSpec(fManager3D->GetSCalc()->GetBGspec(), "bghist", title, 0);
          bghist->SetLineColor(2);
          bghist->SetStats(0);
          bghist->Draw("same");
	  
	  // "Background region" group frame
	  TGGroupFrame *BGregionsGFrame = new TGGroupFrame(this,"Background Regions");
	  BGregionsGFrame->SetLayoutManager(new TGVerticalLayout(BGregionsGFrame));
	  
	      TGHorizontalFrame *BGregionsHFrame = new TGHorizontalFrame(BGregionsGFrame,UIS(612),UIS(23),kHorizontalFrame);
	      BGregionsGFrame->AddFrame(BGregionsHFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsExpandX,0,0,0,0));
	      
			  TGLabel* BGRegionLabel = new TGLabel(BGregionsHFrame, "BG region: ");
                          BGregionsHFrame->AddFrame(BGRegionLabel, new TGLayoutHints(kLHintsLeft|kLHintsCenterY,0,0,0,0));
			  
			  // one region back button
                          TGTextButton* GoRegionBack_button = new TGTextButton(BGregionsHFrame,"<");
                          GoRegionBack_button->SetTextJustify(36);
                          GoRegionBack_button->SetMargins(0,0,0,0);
                          GoRegionBack_button->SetWrapLength(-1);
                          GoRegionBack_button->Resize(UIS(15),UIS(22));
                          GoRegionBack_button->Connect("Clicked()", "BGfitFrame", this, "BGregionChange(=1)");
                          BGregionsHFrame->AddFrame(GoRegionBack_button, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(2),0));
			  
                          BG_AngleSel = 0;              
			  BGregionsSel = new TGComboBox(BGregionsHFrame, -1,kHorizontalFrame | kSunkenFrame | kDoubleBorder | kOwnBackground);
                          BGregionsHFrame->AddFrame(BGregionsSel, new TGLayoutHints(kLHintsLeft|kLHintsCenterY,0,0,0,0));
                          BGregionsSel->Resize(UIS(48), UIS(22));
			  UpdateBGregionCombo();
			  
			  // one region forward button
                          TGTextButton* GoRegionForward_button = new TGTextButton(BGregionsHFrame,">");
                          GoRegionForward_button->SetTextJustify(36);
                          GoRegionForward_button->SetMargins(0,0,0,0);
                          GoRegionForward_button->SetWrapLength(-1);
                          GoRegionForward_button->Resize(UIS(15),UIS(22));
                          GoRegionForward_button->Connect("Clicked()", "BGfitFrame", this, "BGregionChange(=2)");
                          BGregionsHFrame->AddFrame(GoRegionForward_button, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(12),UIS(2),0));
			  
			  TGTextButton* BGregionsAddButton = new TGTextButton(BGregionsHFrame, "Add BG region");
                          BGregionsHFrame->AddFrame( BGregionsAddButton, new TGLayoutHints(kLHintsTop|kLHintsFillX|kLHintsExpandX,0,UIS(5),0,0));
                          BGregionsAddButton->Connect("Clicked()","BGfitFrame",this,"AddBGregion()");
                          BGregionsAddButton->Resize(UIS(100), BGregionsAddButton->GetDefaultHeight());
			  
			  TGTextButton* BGregionsRemButton = new TGTextButton(BGregionsHFrame, "Rem BG region");
                          BGregionsHFrame->AddFrame( BGregionsRemButton, new TGLayoutHints(kLHintsTop|kLHintsFillX|kLHintsExpandX,0,UIS(5),0,0));
                          BGregionsRemButton->Connect("Clicked()","BGfitFrame",this,"RemoveBGregionButton()");
                          BGregionsRemButton->Resize(UIS(100), BGregionsRemButton->GetDefaultHeight());
			  
			  TGTextButton* BGregionsUseForAllButton = new TGTextButton(BGregionsHFrame, "Use r. for all angles");
                          BGregionsHFrame->AddFrame( BGregionsUseForAllButton, new TGLayoutHints(kLHintsTop|kLHintsFillX|kLHintsExpandX,0,0,0,0));
                          BGregionsUseForAllButton->Connect("Clicked()","BGfitFrame",this,"CopyBGregions()");
                          BGregionsUseForAllButton->Resize(UIS(150), BGregionsUseForAllButton->GetDefaultHeight());
	      
	  this->AddFrame(BGregionsGFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsExpandX,UIS(5),UIS(5),0,0));
	  
	  TGGroupFrame *BGfitRegionsGFrame = new TGGroupFrame(this,"Fit Regions");
	  BGfitRegionsGFrame->SetLayoutManager(new TGVerticalLayout(BGfitRegionsGFrame));
	  
	      TGHorizontalFrame *BGfitRegionsHFrame = new TGHorizontalFrame(BGfitRegionsGFrame,UIS(612),UIS(23),kHorizontalFrame);
	      BGfitRegionsGFrame->AddFrame(BGfitRegionsHFrame, new TGLayoutHints(kLHintsTop |  kLHintsFillX | kLHintsExpandX,0,0,0,0));
			  
			  FitBGaction_LabelAngle = new TGLabel(BGfitRegionsHFrame, "Polar Angle Theta: ");
                          BGfitRegionsHFrame->AddFrame(FitBGaction_LabelAngle, new TGLayoutHints(kLHintsLeft|kLHintsCenterY,0,0,0,0));
                                  
                          // one angle back button
                          FitBGaction_GoThetaBack_button = new TGTextButton(BGfitRegionsHFrame,"<");
                          FitBGaction_GoThetaBack_button->SetTextJustify(36);
                          FitBGaction_GoThetaBack_button->SetMargins(0,0,0,0);
                          FitBGaction_GoThetaBack_button->SetWrapLength(-1);
                          FitBGaction_GoThetaBack_button->Resize(UIS(15),UIS(22));
                          FitBGaction_GoThetaBack_button->Connect("Clicked()", "BGfitFrame", this, "SetBGangle(=-1)");
                          BGfitRegionsHFrame->AddFrame(FitBGaction_GoThetaBack_button, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(2),0));
                                  
                          // Combo Box
			  char tmp[20];
                          FitBGaction_selAngle = new TGComboBox(BGfitRegionsHFrame, -1,kHorizontalFrame | kSunkenFrame | kDoubleBorder | kOwnBackground);
                          BGfitRegionsHFrame->AddFrame(FitBGaction_selAngle, new TGLayoutHints(kLHintsLeft|kLHintsCenterY,0,0,0,0));
			  
                          for (int i = firstActive; i < fManager3D->GetThetaBins(); i++) {
				while(fManager3D->IsExcluded(i) && i<fManager3D->GetThetaBins()+1) i++;       //don't use excluded angluar bins
				if(i>= fManager3D->GetThetaBins()){
				  break;
				}
			    
                                sprintf(tmp, "%i) %.2f deg", i+1, fManager3D->GetTheta(i));
                                FitBGaction_selAngle->AddEntry(tmp, i);
                          }
                          FitBGaction_selAngle->Resize(UIS(88), UIS(22));
			  
			  if(firstActive<fManager3D->GetThetaBins()){
			      FitBGaction_selAngle->Select(firstActive);
			      BG_AngleSel = firstActive; 
			  } 
			  
                          FitBGaction_selAngle->Connect("Selected(Int_t)", "BGfitFrame", this, "SetBGangle(Int_t)");
                                  
                          // one angle forward button
                          FitBGaction_GoThetaForward_button = new TGTextButton(BGfitRegionsHFrame,">");
                          FitBGaction_GoThetaForward_button->SetTextJustify(36);
                          FitBGaction_GoThetaForward_button->SetMargins(0,0,0,0);
                          FitBGaction_GoThetaForward_button->SetWrapLength(-1);
                          FitBGaction_GoThetaForward_button->Resize(UIS(15),UIS(22));
                          FitBGaction_GoThetaForward_button->Connect("Clicked()", "BGfitFrame", this, "SetBGangle(=-2)");
                          BGfitRegionsHFrame->AddFrame(FitBGaction_GoThetaForward_button, new TGLayoutHints(kLHintsLeft|kLHintsCenterY,0,0,0,0));
				  
                          FitBGaction_CopyFitRegionsButton = new TGTextButton(BGfitRegionsHFrame, "Use R. for all angles");
                          BGfitRegionsHFrame->AddFrame(FitBGaction_CopyFitRegionsButton, new TGLayoutHints(kLHintsCenterY|kLHintsFillX|kLHintsExpandX,UIS(10),UIS(10),0,0));
                          FitBGaction_CopyFitRegionsButton->Connect("Clicked()","BGfitFrame",this,"CopyFitRegions()");
	      
                          FitBGaction_DeleteFitRegionsButton = new TGTextButton(BGfitRegionsHFrame, "Remove all regions");
                          BGfitRegionsHFrame->AddFrame(FitBGaction_DeleteFitRegionsButton, new TGLayoutHints(kLHintsCenterY|kLHintsFillX|kLHintsExpandX,0,0,0,0));
                          FitBGaction_DeleteFitRegionsButton->Connect("Clicked()","BGfitFrame",this,"DeleteFitRegions()");
	  
	  
	  this->AddFrame(BGfitRegionsGFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsExpandX,UIS(5),UIS(5),0,0));
	  
	  TGGroupFrame *BGfitGFrame = new TGGroupFrame(this,"Background Fit");
	  BGfitGFrame->SetLayoutManager(new TGVerticalLayout(BGfitGFrame));
	  
          FitBGaction_hf = new TGHorizontalFrame(BGfitGFrame);
          BGfitGFrame->AddFrame(FitBGaction_hf, new TGLayoutHints(kLHintsExpandX|kLHintsFillX|kLHintsTop,0,0,0,0));
           
		FitBGaction_FitButton = new TGTextButton(FitBGaction_hf, "Fit");
                FitBGaction_hf->AddFrame(FitBGaction_FitButton, new TGLayoutHints(kLHintsCenterY|kLHintsFillX|kLHintsExpandX,0,0,0,0));
                FitBGaction_FitButton->Connect("Clicked()","BGfitFrame",this,"FitBG()");
                FitBGaction_FitButton->Resize(UIS(100), FitBGaction_FitButton->GetDefaultHeight());
		
		FitBGaction_EstimateButton = new TGTextButton(FitBGaction_hf, "Estimate Start Values");
                FitBGaction_hf->AddFrame(FitBGaction_EstimateButton, new TGLayoutHints(kLHintsCenterY|kLHintsFillX|kLHintsExpandX,UIS(10),0,0,0));
                FitBGaction_EstimateButton->Connect("Clicked()","BGfitFrame",this,"EstimateStartVals()");
                FitBGaction_EstimateButton->Resize(UIS(150), FitBGaction_EstimateButton->GetDefaultHeight());
		
		SimFitBGcheck=new TGCheckButton(FitBGaction_hf, "Fit simultaneously\nwith Lineshape");
                if(sHandler->GetSInfoPointer()->SimFitBG) SimFitBGcheck->SetState(kButtonDown, kTRUE);
                else SimFitBGcheck->SetState(kButtonUp, kTRUE);
                SimFitBGcheck->Connect("Clicked()","BGfitFrame",this,"ToggleSimFit()");
                FitBGaction_hf->AddFrame(SimFitBGcheck, new TGLayoutHints(kLHintsCenterY|kLHintsFillX|kLHintsExpandX,UIS(10),0,0,0));
		
		
	  
          FitBGaction_hf2 = new TGHorizontalFrame(BGfitGFrame);
          BGfitGFrame->AddFrame(FitBGaction_hf2, new TGLayoutHints(kLHintsExpandX|kLHintsFillX|kLHintsTop,0,0,0,0));
           
		FitBGaction_FitAllRegionsButton = new TGTextButton(FitBGaction_hf2, "Fit all regions for this angle");
                FitBGaction_hf2->AddFrame(FitBGaction_FitAllRegionsButton, new TGLayoutHints(kLHintsCenterY|kLHintsFillX|kLHintsExpandX,0,0,0,0));
                FitBGaction_FitAllRegionsButton->Connect("Clicked()","BGfitFrame",this,"FitBGallRegions()");
                FitBGaction_FitAllRegionsButton->Resize(UIS(100), FitBGaction_FitAllRegionsButton->GetDefaultHeight());
		
		FitBGaction_FitAllRegionsAllAnglesButton = new TGTextButton(FitBGaction_hf2, "Fit all regions for all angles");
                FitBGaction_hf2->AddFrame(FitBGaction_FitAllRegionsAllAnglesButton, new TGLayoutHints(kLHintsCenterY|kLHintsFillX|kLHintsExpandX,UIS(10),0,0,0));
                FitBGaction_FitAllRegionsAllAnglesButton->Connect("Clicked()","BGfitFrame",this,"FitBGallRegionsAllAngles()");
                FitBGaction_FitAllRegionsAllAnglesButton->Resize(UIS(150), FitBGaction_FitAllRegionsAllAnglesButton->GetDefaultHeight());
                  
          this->AddFrame(BGfitGFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsExpandX,UIS(5),UIS(5),0,0));
	  
	  BGfitFunctionGFrame = new TGGroupFrame(this,"Background Function");
	  BGfitFunctionGFrame->SetLayoutManager(new TGVerticalLayout(BGfitFunctionGFrame));
	      
              FitBGaction_hf2 = new TGHorizontalFrame(BGfitFunctionGFrame);
              BGfitFunctionGFrame->AddFrame(FitBGaction_hf2, new TGLayoutHints(kLHintsExpandX|kLHintsFillX|kLHintsCenterY,0,0,0,0));
                        
                  FitBGaction_LabelAngle = new TGLabel(FitBGaction_hf2, "Polynome order: ");
                  FitBGaction_hf2->AddFrame(FitBGaction_LabelAngle, new TGLayoutHints(kLHintsLeft| kLHintsCenterY,0,0,0,0));
  
                  FitBGaction_bgo = new TGNumberEntry(FitBGaction_hf2, fManager3D->GetBGorder(0, BG_RegionSel), 1, -1,
                     TGNumberFormat::kNESInteger,
                     TGNumberFormat::kNEANonNegative,
                     TGNumberFormat::kNELLimitMinMax, 0,15);
                  FitBGaction_bgo->Resize(UIS(35), UIS(20));
                  FitBGaction_hf2->AddFrame(FitBGaction_bgo, new TGLayoutHints(kLHintsLeft | kLHintsCenterY,0,0,0,0));
		  
                  FitBGaction_ApplyButton = new TGTextButton(FitBGaction_hf2, "Apply");
                  FitBGaction_hf2->AddFrame(FitBGaction_ApplyButton, new TGLayoutHints(kLHintsCenterY | kLHintsFillX | kLHintsExpandX,UIS(10),0,0,0));
                  FitBGaction_ApplyButton->Connect("Clicked()","BGfitFrame",this,"ApplyBGpars()");
                  FitBGaction_ApplyButton->Resize(UIS(100), FitBGaction_ApplyButton->GetDefaultHeight());
                  FitBGaction_ApplyButton->SetToolTipText("Take these values");
                          
                  FitBGaction_SetForAllButton = new TGTextButton(FitBGaction_hf2, "Set this BG for all Angles");
                  FitBGaction_hf2->AddFrame(FitBGaction_SetForAllButton, new TGLayoutHints(kLHintsCenterY | kLHintsFillX | kLHintsExpandX,UIS(5),0,0,0));
                  FitBGaction_SetForAllButton->Connect("Clicked()","BGfitFrame",this,"SetBGallAngles(");
                  FitBGaction_SetForAllButton->Resize(UIS(150), FitBGaction_SetForAllButton->GetDefaultHeight());
	      
	      FitBGaction_hf3 = new TGHorizontalFrame(BGfitFunctionGFrame);
	      BGfitFunctionGFrame->AddFrame(FitBGaction_hf3, new TGLayoutHints(kLHintsFillX | kLHintsExpandX|kLHintsTop,0,0,UIS(8),0));
                  
                  FitBGaction_LabelFFunc = new TGLabel(FitBGaction_hf3, "bg(E) = ");
                  FitBGaction_hf3->AddFrame(FitBGaction_LabelFFunc, new TGLayoutHints(kLHintsLeft|kLHintsCenterY,0,0,0,0));
                  
                  FitBGaction_BGpars.clear();
                  FitBGaction_BGparsText.clear();
                  for(int i =0; i < fManager3D->GetBGorder(0, BG_RegionSel)+1; i++){
                            FitBGaction_BGpars.push_back(new TGNumberEntryField(FitBGaction_hf3, -1, (fManager3D->GetBGstartpars(0, BG_RegionSel))[i], TGNumberFormat::kNESReal,TGNumberFormat::kNEAAnyNumber));
                            FitBGaction_hf3->AddFrame(FitBGaction_BGpars[i], new TGLayoutHints(kLHintsLeft|kLHintsCenterY,0,0,0,0));
                            FitBGaction_BGpars[i]->Resize(UIS(50), UIS(20));
                            FitBGaction_BGpars[i]->SetAlignment(kTextLeft);
                            tmp_string=" *E^";
                            tmp_string+=stringify(i);
                            if(i!=fManager3D->GetBGorder(0, BG_RegionSel)) tmp_string+="+ ";
                            else tmp_string+=" ";
                            FitBGaction_BGparsText.push_back(new TGLabel(FitBGaction_hf3,const_cast<char*>(tmp_string.c_str())));
                            FitBGaction_hf3->AddFrame(FitBGaction_BGparsText[i], new TGLayoutHints(kLHintsLeft | kLHintsCenterY,0,0,0,0));
                  }
	      
	  this->AddFrame(BGfitFunctionGFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsExpandX,UIS(5),UIS(5),0,0));
	  
	  BGregionsSel->Connect("Selected(Int_t)","BGfitFrame",this,"UpdateGUIvalues()");
                  
  MapSubwindows();    
  Layout();
  MapWindow();  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

BGfitFrame::~BGfitFrame(){
    SetCleanup(kDeepCleanup);
    Cleanup();
    if(datahist) delete datahist;
    if(bghist) delete bghist;
    
    //Let ShapeCalculator update its background spectrum on leave (especially important if not SimFitBG)
    
    //generate array of Doubles with fit parameters
    Double_t* parlist = new Double_t[fManager3D->GetNPars()]; 
    for(int i=0; i<fManager3D->GetNPars(); i++) parlist[i] = fManager3D->GetStartPars()[i];
    
    fManager3D->GetSCalc()->CalcFullBG(parlist);
    
    delete parlist;
    
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void BGfitFrame::InitFriends(){
    fManager3D = FitManager3D::getInstance();
    sHandler = SessionHandler::getInstance();
    sInfo = sHandler->GetSInfoPointer();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void BGfitFrame::ToggleSimFit(){
  if(sHandler->GetSInfoPointer()->SimFitBG){
      (*(sHandler->GetSInfoPointer())).SimFitBG=false;
      SimFitBGcheck->SetState(kButtonUp, kTRUE);
  }else{
      (*(sHandler->GetSInfoPointer())).SimFitBG=true;
      SimFitBGcheck->SetState(kButtonDown, kTRUE);
  }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void BGfitFrame::SetBGangle(Int_t id){
  
  int sel=FitBGaction_selAngle->GetSelected();
  
  if(id==-1){   //go back one angle
      if(sel>0){
	  Int_t call=sel-1;
	  while(fManager3D->IsExcluded(call) && call>=0) call--; 
          if(call>=0) FitBGaction_selAngle->Select(call);  //this calls this funtion again
      }
      return; 
  }
  else if(id==-2){  //go forward one angle
      if(sel<fManager3D->GetThetaBins()-1){
	  Int_t call=sel+1;
	  while(fManager3D->IsExcluded(call) && call<fManager3D->GetThetaBins()) call++; 
          if(call<fManager3D->GetThetaBins()) FitBGaction_selAngle->Select(call);  //this calls this funtion again
      }
      return; 
  }
  
  BG_AngleSel=id;
  
  //update number of bg polynome regions in the Combo Box
  UpdateBGregionCombo();
  
  //show current bgo for this angle
  FitBGaction_bgo->SetNumber(fManager3D->GetBGorder(id, BG_RegionSel));
  
  UpdateGUIvalues();
                 
  MapSubwindows();    
  Layout();
  
  //plot the data
  FitBGaction_canvas->cd();
  if(datahist) delete datahist;
  datahist = fManager3D->GetData(id);
  datahist->SetStats(0);
  datahist->Draw();

  //plot the background
  
  //get BG for currently selected angle (bin # id)
  if(bghist) delete bghist;
  
  char title[256];
  sprintf(title, "Exp. Data + Background, angular bin #%i", id+1);
  bghist = HistoHandler::getInstance()->exportSpec(fManager3D->GetSCalc()->GetBGspec(), "bghist", "Exp. Data + Background, 0 deg", id);
  bghist->SetLineColor(2);
  bghist->SetStats(0);
  bghist->Draw("same"); 
 
  if(X1){
       datahist->GetXaxis()->SetRange(X1, X2);
  }
  if(Y1){
      datahist->SetMinimum(Y1);
      datahist->SetMaximum(Y2);
  }
  
  FitBGaction_canvas->Modified();
  FitBGaction_canvas->Update();
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void BGfitFrame::GetSize(){
      X1=datahist->GetXaxis()->GetFirst();
      X2=datahist->GetXaxis()->GetLast();
      if(datahist->GetMinimumStored() == -1111) Y1=0;	//if view is zoomed out, MinimumStored is -1111
      else{
	Y1=datahist->GetMinimum();
	Y2=datahist->GetMaximum();
      }
      Hslider->SetPosition(X1, X2);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void BGfitFrame::BGregionChange(int dir){
    //dir=1 -> one region back
    //dir=2 -> one region forward
    
    if(dir==1 && BGregionsSel->GetSelected()>1){
      BGregionsSel->Select(BGregionsSel->GetSelected()-1);
    }
    
    if(dir==2 && static_cast<unsigned int>(BGregionsSel->GetSelected()) < (*(fManager3D->GetBGRegions()))[BG_AngleSel].size()+1){
      BGregionsSel->Select(BGregionsSel->GetSelected()+1);
    }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void BGfitFrame::UpdateGUIvalues(){
  int t=BG_AngleSel;
  BG_RegionSel = BGregionsSel->GetSelected();
  
  if(t<0)t=0;
  
        //update start values in TextEntry fiels according to new bg order
	FitBGaction_hf3->Cleanup();
	BGfitFunctionGFrame->RemoveFrame(FitBGaction_hf3);
        delete FitBGaction_hf3;
        
        FitBGaction_hf3 = new TGHorizontalFrame(BGfitFunctionGFrame);
	BGfitFunctionGFrame->AddFrame(FitBGaction_hf3, new TGLayoutHints(kLHintsFillX | kLHintsExpandX|kLHintsTop,0,0,UIS(8),0));
	      
        FitBGaction_LabelFFunc = new TGLabel(FitBGaction_hf3, "bg(E) = ");
	FitBGaction_hf3->AddFrame(FitBGaction_LabelFFunc, new TGLayoutHints(kLHintsLeft|kLHintsCenterY,0,0,0,0));
	      
        FitBGaction_BGpars.clear();
        FitBGaction_BGparsText.clear();
  
	for(int i =0; i < fManager3D->GetBGorder(t, BG_RegionSel)+1; i++){
		FitBGaction_BGpars.push_back(new TGNumberEntryField(FitBGaction_hf3, -1, (fManager3D->GetBGstartpars(t, BG_RegionSel))[i], TGNumberFormat::kNESReal,TGNumberFormat::kNEAAnyNumber));
		FitBGaction_hf3->AddFrame(FitBGaction_BGpars[i], new TGLayoutHints(kLHintsLeft|kLHintsCenterY,0,0,0,0));
		FitBGaction_BGpars[i]->Resize(UIS(50), UIS(20));
		FitBGaction_BGpars[i]->SetAlignment(kTextLeft);
		tmp_string=" *E^";
		tmp_string+=stringify(i);
		if(i!=fManager3D->GetBGorder(t, BG_RegionSel)) tmp_string+="+ ";
		else tmp_string+=" ";
		FitBGaction_BGparsText.push_back(new TGLabel(FitBGaction_hf3,const_cast<char*>(tmp_string.c_str())));
		FitBGaction_hf3->AddFrame(FitBGaction_BGparsText[i], new TGLayoutHints(kLHintsLeft|kLHintsCenterY,0,0,0,0));
	}
	
	FitBGaction_bgo->SetNumber(fManager3D->GetBGorder(t, BG_RegionSel));

        MapSubwindows();    
        Layout();
	MapWindow();  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void BGfitFrame::ApplyBGpars(){
  
  int t=BG_AngleSel;
  int region=BG_RegionSel;
  
  if(t<0)t=0;  
  
  //set bg order and startparameters for fitting BG
  vector<Double_t> tempPars = vector<Double_t> (FitBGaction_bgo->GetNumber()+1, 0);
        
  for(int k=0; k<min(Int_t(FitBGaction_bgo->GetNumber()), fManager3D->GetBGorder(t, region))+1; k++){
       tempPars[k]=FitBGaction_BGpars[k]->GetNumber();
  }
        
  fManager3D->SetBGstartpars(t, region, tempPars);
  tempPars.clear();
	
  UpdateGUIvalues();
  DrawBG();
  
  SetBGoneAngle(t, region, false);
	
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void BGfitFrame::DrawBG(){
  
  int t=BG_AngleSel;
  
  if(t<0)t=0;
  
  //remember plot zoom
  GetSize();
  
  //plot the data
  FitBGaction_canvas->cd();
  if(datahist) delete datahist;
  datahist = fManager3D->GetData(t);
  datahist->SetStats(0);
  datahist->Draw();
	
  //re-set the plot zoom
  if(X1){
    datahist->GetXaxis()->SetRange(X1, X2);
  }
  if(Y1){
    datahist->SetMinimum(Y1);
    datahist->SetMaximum(Y2);
  }
	
  FitBGaction_canvas->Update();
        
  //plot the background
  //calculate BG for currently selected angle (bin # t) with the parameters set in the TextEntryBoxes, store resulting spectrum in fManager3D - object 'bg_onetheta'
  fManager3D->ConstructCommonParList();
  
  //generate array of Doubles with fit parameters
  Double_t* parlist = new Double_t[fManager3D->GetNPars()]; 
  for(int i=0; i<fManager3D->GetNPars(); i++) parlist[i] = fManager3D->GetStartPars()[i];
  
  for(unsigned int i=1; i<=(*(fManager3D->GetBGRegions()))[t].size()+1; i++){
    fManager3D->GetSCalc()->CalcBG(t, i, parlist, fManager3D->GetBGoneTheta(), 0);
  }
  
  delete parlist;
  
  if(bghist) delete bghist;

  char title[256];
  sprintf(title, "Exp. Data + Background, angular bin #%i", t+1);
  
  bghist = HistoHandler::getInstance()->exportSpec(fManager3D->GetBGoneTheta(), "bghist", "Background", 0);
  bghist->SetLineColor(2);
  bghist->SetStats(0);
  bghist->Draw("same"); 
        
  //plot the fit gates
  UpdateBGFitRegionLines(false);

  //re-set the plot zoom
  if(X1){
    datahist->GetXaxis()->SetRange(X1, X2);
  }
  if(Y1){
    datahist->SetMinimum(Y1);
    datahist->SetMaximum(Y2);
  }
  
  FitBGaction_canvas->Modified();
  FitBGaction_canvas->Update();
  
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void BGfitFrame::FitBG(Int_t tBin, Int_t BGregion, Bool_t UseCurPars, Bool_t verbose){
  if(UseCurPars) ApplyBGpars();
  
  int t=BG_AngleSel;
  int region=BG_RegionSel;
  
  if(tBin>=0) t=tBin;
  if(BGregion>=0) region=BGregion;
  
  if(fManager3D->GetNBGFitRegions(t, region)<1){
              /*if(UseCurPars) new ShowMessage(fClient->GetRoot(), this, (char*) "Please select regions for the background fit in the active region by clicking into the histogram\nRight-Clicking on a set line will remove it.");
              else{
		char tmp[300];
		sprintf(tmp, "For angle bin %i BG-region %i:\nPlease select regions for the background fit in the active region by clicking into the histogram\nRight-Clicking on a set line will remove it.", t+1, region+1);
		new ShowMessage(fClient->GetRoot(), this, tmp);
	      }*/  
	      FitBGaction_canvas->Modified();
              FitBGaction_canvas->Update();
              return;
 }
 
 //perform fit, store resulting spectrum in fManager3D - object 'bg_onetheta'.
 fManager3D->FitBG(fManager3D->GetBGoneTheta(), t, region, verbose);      
            
 //update TextEntry Fields
 if(UseCurPars){
    for(int k =0; k < fManager3D->GetBGorder(t, region)+1; k++){
	FitBGaction_BGpars[k]->SetNumber((fManager3D->GetBGstartpars(t, region))[k]);
    }
    DrawBG();
 }
 
 SetBGoneAngle(t,region,false);
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void BGfitFrame::FitBGallRegions(){
  for(unsigned int i=1; i<=(*(fManager3D->GetBGRegions()))[BG_AngleSel].size()+1; i++){
      FitBG(BG_AngleSel, i, false, false);
  }
  DrawBG();
  UpdateGUIvalues();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void BGfitFrame::FitBGallRegionsAllAngles(){
  for(int t=0; t<fManager3D->GetThetaBins(); t++){
	if(!fManager3D->IsExcluded(t)){
    	      for(unsigned int i=1; i<=(*(fManager3D->GetBGRegions()))[t].size()+1; i++){
		  FitBG(t, i, false, false);
	      }
	}
  }
  DrawBG();
  UpdateGUIvalues();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void BGfitFrame::EstimateStartVals(){
  
  int t=BG_AngleSel;
  int region=BG_RegionSel;
  
  Int_t NfitRegions=fManager3D->GetNBGFitRegions(t, region);
	
  if(NfitRegions<1){
//       new ShowMessage(gClient->GetRoot(), this, (char*) "Please select regions for the background fit in the active region by clicking into the histogram\nRight-Clicking on a set line will remove it.");
      return;
  }
        
  //find Minimum and Maximum Energy of the BG polynome regionMax
  Double_t regionMin, regionMax;
  regionMin=fManager3D->GetEMin();

  if(region > 1) regionMin=(*(fManager3D->GetBGRegions()))[t][region-2];
  if(static_cast<unsigned int>(region) <= (*(fManager3D->GetBGRegions()))[t].size()) regionMax=(*(fManager3D->GetBGRegions()))[t][region-1];
  else regionMax=fManager3D->GetEMax();

  //find first fit region in the BG region
  Int_t firstRegion=0;
  while(static_cast<unsigned int>(firstRegion) < (*(fManager3D->GetBGFitRegions()))[t].size()-1){
      if((*(fManager3D->GetBGFitRegions()))[t][firstRegion+1]>regionMin && (*(fManager3D->GetBGFitRegions()))[t][firstRegion] < regionMax) break;
      firstRegion+=2;
  }

  Int_t lastRegion=firstRegion+(2*NfitRegions);

  //just put a line from value at left side of first fit region to right side of last region
  //if fit regions overlap bg region boundaries, use bin contents at the bg region boundaries
  //write the estimated values for axis intercept and slope to Text entry fiels, then perform an "apply"
  Double_t y1, y2, intercept, slope;
  Double_t lowerE=(*(fManager3D->GetBGFitRegions()))[BG_AngleSel][firstRegion];
  lowerE=max(lowerE, regionMin);
  y1=datahist->GetBinContent(fManager3D->GetSumSpec()->GetBin(lowerE)+1);
  // "apply" if bgo was changed to make dynamic arrays for the parameters big enough to store the 2 estimated parameters
  if(fManager3D->GetBGorder(t, region)!=FitBGaction_bgo->GetNumber()) ApplyBGpars();
	  
  if(FitBGaction_bgo->GetNumber()>0){ 
	  Double_t upperE=(*(fManager3D->GetBGFitRegions()))[BG_AngleSel][lastRegion-1];        //don't use the last entry of the vector
	  upperE=min(upperE, regionMax);
	  y2=datahist->GetBinContent(fManager3D->GetSumSpec()->GetBin(upperE)+1);
	  slope=(y2-y1)/((*(fManager3D->GetBGFitRegions()))[BG_AngleSel][lastRegion-1]-(*(fManager3D->GetBGFitRegions()))[BG_AngleSel][firstRegion]);              //the slope: (y2-y1)/(x2-x1)
	  
	  intercept = y1-(slope*(*(fManager3D->GetBGFitRegions()))[BG_AngleSel][firstRegion]);
	  
	  FitBGaction_BGpars[1]->SetNumber(slope);    
	  FitBGaction_BGpars[0]->SetNumber(intercept);
  }else{
	  FitBGaction_BGpars[0]->SetNumber(y1);               //intercept
  }
	  
  //all other start parameters shall be zero
  for(int k =2; k < FitBGaction_bgo->GetNumber()+1; k++){
    FitBGaction_BGpars[k]->SetNumber(0);
  }
	  
  // "apply"
  ApplyBGpars();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void BGfitFrame::SetBGoneAngle(Int_t tBin, Int_t BGregion, Bool_t draw){
    int t=BG_AngleSel;
    
    if(tBin>=0) t=tBin;
    
    for(unsigned int i=1; i<=(*(fManager3D->GetBGRegions()))[t].size()+1; i++){
	fManager3D->SetBGoneTheta(fManager3D->GetBGstartpars(t, i), t, i);
    }
    (*sInfo).bgtype=1;
    
    if(draw){
      DrawBG();
    }   
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void BGfitFrame::SetBGallAngles(){
    int t=BG_AngleSel;
    
    //make an "apply"
    ApplyBGpars();
    CopyBGregions();
    for(unsigned int i=1; i<=(*(fManager3D->GetBGRegions()))[t].size()+1; i++){
	fManager3D->SetBGoneforall(fManager3D->GetBGstartpars(t, i), i);
    }
    (*sInfo).bgtype=0;
    
    DrawBG();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void BGfitFrame::AddBGregion(){
  fManager3D->AddBGRegion(BG_AngleSel);
  
  //'apply'
  ApplyBGpars();

  UpdateBGregionCombo();
  (*sInfo).bgtype=1;  
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void BGfitFrame::RemoveBGregionButton(){  
  //you can only remove a region if there are more than 1 regions
  if((*(fManager3D->GetBGRegions()))[BG_AngleSel].size()==0) return;
  
  fManager3D->RemoveBGRegion(BG_AngleSel,BG_RegionSel , true);
  (*sInfo).bgtype=1;  
  UpdateBGregionCombo();
  UpdateBGFitRegionLines(false);
  ApplyBGpars();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void BGfitFrame::RemoveBGregion(Int_t index){  
  fManager3D->RemoveBGRegion(BG_AngleSel, index+2, false);
  (*sInfo).bgtype=1;  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void BGfitFrame::UpdateBGregionCombo(){
  unsigned int last_sel=BGregionsSel->GetSelected();
  
  BGregionsSel->RemoveAll();
  char tmp[20];
   BGregionsSel->AddEntry("1", 1);
  for (unsigned int i = 2; i <= (*(fManager3D->GetBGRegions()))[BG_AngleSel].size()+1; i++) {
      sprintf(tmp, "%i", i);
      BGregionsSel->AddEntry(tmp, i);
  }
  if(last_sel<=(*(fManager3D->GetBGRegions()))[BG_AngleSel].size()+1) BGregionsSel->Select(last_sel);
  else BGregionsSel->Select((*(fManager3D->GetBGRegions()))[BG_AngleSel].size()+1); 
  BG_RegionSel = BGregionsSel->GetSelected();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void BGfitFrame::SliderMoved(){
  datahist->GetXaxis()->SetRange(Hslider->GetMinPosition(), Hslider->GetMaxPosition());
  
  FitBGaction_canvas->Modified();
  FitBGaction_canvas->Update();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void BGfitFrame::UpdateBGFitRegionLines(bool resize){
  
  GetSize();
  
  FitBGaction_canvas->Modified();
  FitBGaction_canvas->Update();
  
  //re-set the plot zoom
  Double_t lowX=fManager3D->GetEMin();
  Double_t highX=fManager3D->GetEMax();
  if(X1){
    datahist->GetXaxis()->SetRange(X1, X2);
    lowX=fManager3D->GetEMin() + X1*fManager3D->GetERes();
    highX=fManager3D->GetEMin() + X2*fManager3D->GetERes();
  }
  if(Y1){
    datahist->SetMinimum(Y1);
    datahist->SetMaximum(Y2);
  }
  
  //get yrange
  float uymin = gPad->GetUymin();
  float uymax = gPad->GetUymax();
  
  FitBGaction_canvas->cd();
  
  //erase "old" lines   
  TList* li = gPad->GetListOfPrimitives();
  TIter next(li);               
  TObject* aLine;
  while ((aLine = next())){
      if(aLine->InheritsFrom("TLine")) aLine->Delete();
  }       
  ///create new verical lines for fit regions
  //vertical lines:
  for(vector<Double_t>::iterator it=(*(fManager3D->GetBGFitRegions()))[BG_AngleSel].begin(); it<(*(fManager3D->GetBGFitRegions()))[BG_AngleSel].end(); it++){
      //create the line object
      if((X1==0) || ((*it < highX) && (*it > lowX))){
	  TLine *w1;
	  if(resize) w1 = new TLine(*it,uymin+0.1*(uymax-uymin),*it,uymax-0.15*(uymax-uymin));
	  else  w1 = new TLine(*it,uymin,*it,uymax-0.05*(uymax-uymin));
	  w1->SetLineColor(4);
	  w1->SetLineStyle(1);
	  w1->SetLineWidth(2);
	  w1->Draw("same");
      }
  }  
  //create new horizontal lines
  if((*(fManager3D->GetBGFitRegions()))[BG_AngleSel].size()>1){
      for(vector<Double_t>::iterator it=(*(fManager3D->GetBGFitRegions()))[BG_AngleSel].begin(); it<(*(fManager3D->GetBGFitRegions()))[BG_AngleSel].end()-1; it+=2){
          //cout <<"line from "<< *it << " to "<< *(it+1) <<" at " <<uymax-0.05*(uymax-uymin)<< " line # " << int(it-(*(fManager3D->GetBGFitRegions()))[BG_AngleSel].begin())/2<< endl;          
          if((X1==0) || ((*it < highX) && (*(it+1) > lowX))){
	    TLine* aLine;
	    if(resize) aLine = new TLine(max(*it, lowX), uymax-0.15*(uymax-uymin), min(*(it+1), highX),uymax-0.15*(uymax-uymin));
	    else  aLine = new TLine(max(*it, lowX), uymax-0.05*(uymax-uymin),min(*(it+1), highX),uymax-0.05*(uymax-uymin));
	    aLine->SetHorizontal(kTRUE);
	    aLine->SetLineColor(4);
	    aLine->SetLineStyle(1);
	    aLine->SetLineWidth(5);
	    aLine->Draw("same");
	  }
      }
  }
  
  ///create new verical lines for polynome regions
  for (vector<Double_t>::iterator it=(*(fManager3D->GetBGRegions()))[BG_AngleSel].begin(); it<(*(fManager3D->GetBGRegions()))[BG_AngleSel].end(); it++) {
    if((X1==0) || ((*it < highX) && (*it > lowX))){
	TLine* w1;
	if(resize) w1 = new TLine(*it,uymin+0.1*(uymax-uymin),*it,uymax-0.1*(uymax-uymin));
	else  w1 = new TLine(*it,uymin,*it,uymax);
	w1->SetLineColor(2);
	w1->SetLineStyle(1);
	w1->SetLineWidth(2);
	w1->Draw("same");
    }
    
  }
  
  //re-set the plot zoom
  if(X1){
    datahist->GetXaxis()->SetRange(X1, X2);
  }
  if(Y1){
    datahist->SetMinimum(Y1);
    datahist->SetMaximum(Y2);
  }
  
  FitBGaction_canvas->Modified();
  FitBGaction_canvas->Update();
}
//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void BGfitFrame::DeleteFitRegions(){
  (*(fManager3D->GetBGFitRegions()))[BG_AngleSel].clear();
  UpdateBGFitRegionLines(false);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void BGfitFrame::SetBGFitRegions(Int_t event, Int_t px, Int_t py, TObject *){
  
  bool change = false;
  
  if (event == kKeyPress) {
      if(py==4114){	// 'left' arrow on the keyboard
	SetBGangle(-1);
      }else if(py==4116){	//'right' arrow on the keyboard
	SetBGangle(-2);
      }else if(py==4117){// 'up' arrow on the keyboard
	BGregionChange(1);
      }else if(py==4115){// 'down' arrow on the keyboard
	BGregionChange(2);
      }
      return;
   }
  
  gPad->GetFrame()->SetBit(TBox::kCannotMove);
  //  print event type and current cursor position

  TObject *select = gPad->GetSelected();
    if (!select) return;
    if (select->InheritsFrom("TFrame") || select->InheritsFrom("TH1F")) {
        gPad->SetCursor(kCross);
        if (event == 1) {       //left click to add border of a fit region = line
                SFR_moving = false;
                int x = gPad->GetEventX();
                Double_t pdx = gPad->PixeltoX(x);
                                
                //add the position to the vector (*(fManager3D->GetBGFitRegions()))[BG_AngleSel]
                (*(fManager3D->GetBGFitRegions()))[BG_AngleSel].push_back(pdx);
                // sort the elements of the vector in ascending order
                sort ((*(fManager3D->GetBGFitRegions()))[BG_AngleSel].begin(), (*(fManager3D->GetBGFitRegions()))[BG_AngleSel].end());
                
                //flag that there was a change
                change = true;
        }
    }else if(select->InheritsFrom("TLine")){
        // touching a fit region of bg polynome region line? decide by color: fit region lines are blue (color 4)
        bool IsFitRegion = (dynamic_cast<TLine*>(select)->GetLineColor()==4);
		
        if (event ==3){ //right click -> erase a border
                //find position of this element in the vector (*(fManager3D->GetBGFitRegions()))[BG_AngleSel]
                TLine* thisLine = dynamic_cast<TLine*>(select);
                
		if(IsFitRegion){	//It's a fit region line
		    vector<Double_t>::iterator it = find ((*(fManager3D->GetBGFitRegions()))[BG_AngleSel].begin(), (*(fManager3D->GetBGFitRegions()))[BG_AngleSel].end(), thisLine->GetX1());
		    if(it==(*(fManager3D->GetBGFitRegions()))[BG_AngleSel].end()){
		      new ShowMessage(gClient->GetRoot(), this, (char*) "Border position no recognized");
		      return;
		    }                
		    //erase the elemt with the line position from the vector
		    (*(fManager3D->GetBGFitRegions()))[BG_AngleSel].erase(it);
		}else{	//It's a BG region line
		    vector<Double_t>::iterator it = find ((*(fManager3D->GetBGRegions()))[BG_AngleSel].begin(), (*(fManager3D->GetBGRegions()))[BG_AngleSel].end(), thisLine->GetX1());
		    //erase the elemt with the line position from the vector
		    Int_t num=it-(*(fManager3D->GetBGRegions()))[BG_AngleSel].begin();
		    (*(fManager3D->GetBGRegions()))[BG_AngleSel].erase(it);
		    RemoveBGregion(num);
		    UpdateBGregionCombo();
		    //'apply'
		    ApplyBGpars();
		    
		    UpdateBGregionCombo();
		}
		
                //flag that there was a change
                change = true;
        }
        else if(event ==21){    //moving while clicked
                SFR_moving = true;
                
                //find out which line is beeing moved
                TLine* thisLine = dynamic_cast<TLine*>(select);
                if(IsFitRegion) SFR_moved_iter = find ((*(fManager3D->GetBGFitRegions()))[BG_AngleSel].begin(), (*(fManager3D->GetBGFitRegions()))[BG_AngleSel].end(), thisLine->GetX1());
		else SFR_moved_iter = find ((*(fManager3D->GetBGRegions()))[BG_AngleSel].begin(), (*(fManager3D->GetBGRegions()))[BG_AngleSel].end(), thisLine->GetX1());
		
        }else if(event == 11 && SFR_moving){    //Line was moved and now mouse button is released
                SFR_moving = false;
                
		if(IsFitRegion){
		      //delete entry with old position of the line from the vector (*(fManager3D->GetBGFitRegions()))[BG_AngleSel]
		      (*(fManager3D->GetBGFitRegions()))[BG_AngleSel].erase(SFR_moved_iter);
		      
		      //make an entry with the new position, if it is still in the range of the datahist
		      TLine* thisLine = dynamic_cast<TLine*>(select);
		      if((thisLine->GetX1() <=fManager3D->GetEMax()) && (thisLine->GetX1() >= fManager3D->GetEMin())){
			  (*(fManager3D->GetBGFitRegions()))[BG_AngleSel].push_back(thisLine->GetX1());
			  //re-sort the vector in ascending order
			  sort ((*(fManager3D->GetBGFitRegions()))[BG_AngleSel].begin(), (*(fManager3D->GetBGFitRegions()))[BG_AngleSel].end());
		      }
		}else{
		      //delete entry with old position of the line from the vector (*(fManager3D->GetBGRegions()))[BG_AngleSel]
		      (*(fManager3D->GetBGRegions()))[BG_AngleSel].erase(SFR_moved_iter);
		      
		      //make an entry with the new position
		      TLine* thisLine = dynamic_cast<TLine*>(select);
		      if((thisLine->GetX1() <=fManager3D->GetEMax()) && (thisLine->GetX1() >= fManager3D->GetEMin())){
			  (*(fManager3D->GetBGRegions()))[BG_AngleSel].push_back(thisLine->GetX1());
			  //re-sort the vector in ascending order
			  sort ((*(fManager3D->GetBGRegions()))[BG_AngleSel].begin(), (*(fManager3D->GetBGRegions()))[BG_AngleSel].end());
		      }else{
			Int_t num=SFR_moved_iter - (*(fManager3D->GetBGRegions()))[BG_AngleSel].begin();
			
			
			RemoveBGregion(num);
			UpdateBGregionCombo();
		      }
		      (*sInfo).bgtype=1;  
		      
		      //'apply'
		      ApplyBGpars();
		}
		
                //flag that there was a change
                change = true;
        }
    }
    
    if(change){         // a change was made by this event
       UpdateBGFitRegionLines(false);
    }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void BGfitFrame::CopyFitRegions(){
    //copy to all angle bins 
    for(int i=0; i<fManager3D->GetThetaBins(); i++){
	//leave out the currently selected angle
	if(i!=BG_AngleSel){
	    (*(fManager3D->GetBGFitRegions()))[i].clear();
	    for(unsigned int j=0; j<(*(fManager3D->GetBGFitRegions()))[BG_AngleSel].size(); j++){
		(*(fManager3D->GetBGFitRegions()))[i].push_back((*(fManager3D->GetBGFitRegions()))[BG_AngleSel][j]);      
	    }
	}
    }

}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void BGfitFrame::CopyBGregions(){
   //copy to all angle bins 
    for(int i=0; i<fManager3D->GetThetaBins(); i++){
	//leave out the currently selected angle
	if(i!=BG_AngleSel){
	    //init parameters for the same number of BG regions for all angles
	    //remove surplus bg regions
	    while((*(fManager3D->GetBGRegions()))[i].size()>(*(fManager3D->GetBGRegions()))[BG_AngleSel].size()){
		fManager3D->RemoveBGRegion(i, (*(fManager3D->GetBGRegions()))[i].size()+1, true);
	    }
	    //add missing bg regions
	    while((*(fManager3D->GetBGRegions()))[i].size()<(*(fManager3D->GetBGRegions()))[BG_AngleSel].size()){
	      fManager3D->AddBGRegion(i);
	    }
	    
	    (*(fManager3D->GetBGRegions()))[i].clear();
	    (*(fManager3D->GetBGRegions()))[i]=(*(fManager3D->GetBGRegions()))[BG_AngleSel];
	}
    }
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....
