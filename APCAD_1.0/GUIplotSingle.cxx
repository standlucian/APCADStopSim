/// ****************************************************************
/// ** FILE: GUIplotSingle.cxx
/// ** provides GUI for plotting exp. data and fits for single
/// ** angular bins
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#include "GUIplotSingle.h"
#include "uiscale.h"
#include "shapeCalculator.h"

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

PlotSingleFrame::PlotSingleFrame(TGCompositeFrame* cont) : TGVerticalFrame(cont){
    
  InitFriends();
  
  container=cont;
  datahist=NULL;
  datahistRange=NULL;
  fithist=NULL;
  bghist=NULL;
  reshist=NULL;
  resDistHist=NULL;
  reshistRange=NULL;
  
  datahistTotalProj=NULL;
  fithistTotalProj=NULL;
  bghistTotalProj=NULL;
  
  pad1=NULL;
  pad2=NULL;
  
  w1=NULL;
  w2=NULL;
  w3=NULL;
  w4=NULL;
  w5=NULL;
  w6=NULL;
  w7=NULL;
  
  nDataPoints=0;
  
  meanRes=0.;
  
  for(int i=0; i<fManager3D->GetThetaBins(); i++){
    datahistVec.push_back(fManager3D->GetData(i));
    datahistVec.back()->SetStats(0);
    datahistVec.back()->SetLineColor(17);
    datahistVec.back()->SetLineWidth(2);
    nDataPoints+=datahistVec.back()->Integral();
    
    if(!fManager3D->IsExcluded(i)){
      if(datahistTotalProj) hHandler->Add2First(datahistTotalProj, datahistVec.back());
      else datahistTotalProj=new TH1F(*(datahistVec.back()));
    }
  }
  
  X1=0;
  Y1=0.;
   
  cont->AddFrame(this, new TGLayoutHints(kLHintsExpandX | kLHintsExpandY | kLHintsFillY | kLHintsFillX, 0,0,0,0));
  
        Plot_single_embcanvas = new TRootEmbeddedCanvas("Data-Plot",this, UIS(200),UIS(400)); 
        AddFrame(Plot_single_embcanvas, new TGLayoutHints(kLHintsExpandX|kLHintsFillX|kLHintsExpandY|kLHintsTop,0,0,0,0));
        
        Plot_single_canvas = Plot_single_embcanvas->GetCanvas();
        Plot_single_canvas->SetBorderMode(0);
        Plot_single_canvas->Connect("RangeAxisChanged()", "PlotSingleFrame", this, "GetSize()");        
        Plot_single_canvas->Connect("ProcessedEvent(Int_t,Int_t,Int_t,TObject*)", "PlotSingleFrame", this, "UpdatePos(Int_t,Int_t,Int_t,TObject*)");
	
	//slider
	Hslider = new TGDoubleHSlider(this, 190, kDoubleScaleNo, -1,
                                   kHorizontalFrame);
	    Hslider->Connect("PositionChanged()", "PlotSingleFrame", this, "SliderMoved()");
	    Hslider->SetRange(0,fManager3D->GetEBins());
            Hslider->SetPosition(0,fManager3D->GetEBins());
	    
	AddFrame(Hslider, new TGLayoutHints(kLHintsExpandX|kLHintsFillX|kLHintsTop,UIS(5),UIS(5),0,0));
	
        // horizontal frame
        Plot_single_hf = new TGHorizontalFrame(this,kHorizontalFrame);
                 
                 //item select
                 P3D_pData = new TGCheckButton(Plot_single_hf, "Exp. Data");
                 //check if there's events in the data file
		 if(nDataPoints>0) P3D_pData->SetState(kButtonDown, kTRUE);
		 else P3D_pData->SetState(kButtonUp, kTRUE);
                 Plot_single_hf->AddFrame(P3D_pData, new TGLayoutHints(kLHintsLeft|kLHintsCenterY,0,0,0,0));
                 P3D_pData->Connect("Clicked()","PlotSingleFrame",this,"SelectAngle(=0)");
                                
                 P3D_pBG = new TGCheckButton(Plot_single_hf, "Background");
                 P3D_pBG->SetState(kButtonDown, kTRUE);
                 P3D_pBG->SetTextColor(0x0000F0);
                 Plot_single_hf->AddFrame(P3D_pBG, new TGLayoutHints(kLHintsLeft|kLHintsCenterY,0,0,0,0));
                 P3D_pBG->Connect("Clicked()","PlotSingleFrame",this,"SelectAngle(=0)");
                
                 P3D_pFit = new TGCheckButton(Plot_single_hf, "Fit");
                 P3D_pFit->SetState(kButtonDown, kTRUE);
                 P3D_pFit->SetTextColor(0xF00000);
                 Plot_single_hf->AddFrame(P3D_pFit, new TGLayoutHints(kLHintsLeft|kLHintsCenterY,0,0,0,0));
                 P3D_pFit->Connect("Clicked()","PlotSingleFrame",this,"SelectAngle(=0)");
		 
                 P3D_pComp = new TGCheckButton(Plot_single_hf, "Components");
                 P3D_pComp->SetState(kButtonUp, kTRUE);
                 P3D_pComp->SetTextColor(0xF00000);
                 Plot_single_hf->AddFrame(P3D_pComp, new TGLayoutHints(kLHintsLeft|kLHintsCenterY,0,0,0,0));
                 P3D_pComp->Connect("Clicked()","PlotSingleFrame",this,"SelectAngle(=0)");
                 
                 // one angle back button
                 Plot_single_GoThetaBack_button = new TGTextButton(Plot_single_hf,"<");
                 Plot_single_GoThetaBack_button->SetTextJustify(36);
                 Plot_single_GoThetaBack_button->SetMargins(0,0,0,0);
                 Plot_single_GoThetaBack_button->SetWrapLength(-1);
                 Plot_single_GoThetaBack_button->Resize(UIS(15),UIS(22));
                 Plot_single_GoThetaBack_button->Connect("Clicked()","PlotSingleFrame",this,"SelectAngle(=-2)");
                 Plot_single_hf->AddFrame(Plot_single_GoThetaBack_button, new TGLayoutHints(kLHintsCenterX | kLHintsTop,UIS(2),UIS(2),UIS(2),0));
                
                 // combo box
                 Plot_single_Combo = new TGComboBox(Plot_single_hf,-1,kHorizontalFrame | kSunkenFrame | kDoubleBorder | kOwnBackground);
                 Plot_single_Combo->Resize(UIS(120),UIS(22));
                 Int_t firstActive=0;
		 while(fManager3D->IsExcluded(firstActive) && firstActive<fManager3D->GetThetaBins()){
		   firstActive++;		   
		 }
		 
		 Plot_single_Combo->AddEntry("sum", -1);
		 for (int i = firstActive; i < fManager3D->GetThetaBins(); i++) {
		    while(fManager3D->IsExcluded(i) && i<fManager3D->GetThetaBins()+1) i++;       //don't use excluded angluar bins
		    if(i>= fManager3D->GetThetaBins()){
		      break;
		    }
                    char tmp[20];
                    sprintf(tmp, "%i) %.2f deg",i+1, fManager3D->GetTheta(i));
                    Plot_single_Combo->AddEntry(tmp, i);
                 }
                 if(firstActive<fManager3D->GetThetaBins()){
		    Plot_single_Combo->Select(firstActive);
		 } 
                 Plot_single_Combo->Connect("Selected(Int_t)", "PlotSingleFrame", this, "SelectAngle(Int_t)");
                 Plot_single_hf->AddFrame(Plot_single_Combo, new TGLayoutHints(kLHintsCenterX | kLHintsTop,UIS(4),UIS(4),UIS(1),0));
                 
                 // one angle forward button
                 Plot_single_GoThetaForward_button = new TGTextButton(Plot_single_hf,">");
                 Plot_single_GoThetaForward_button->SetTextJustify(36);
                 Plot_single_GoThetaForward_button->SetMargins(0,0,0,0);
                 Plot_single_GoThetaForward_button->SetWrapLength(-1);
                 Plot_single_GoThetaForward_button->Resize(UIS(15),UIS(22));
                 Plot_single_GoThetaForward_button->Connect("Clicked()","PlotSingleFrame",this,"SelectAngle(=-3)");
                 Plot_single_hf->AddFrame(Plot_single_GoThetaForward_button, new TGLayoutHints(kLHintsLeft | kLHintsCenterX | kLHintsTop,UIS(1),0,UIS(1),0));
                 
                 P3D_pRes = new TGCheckButton(Plot_single_hf, "Residuals");
                 P3D_pRes->SetState(kButtonUp, kTRUE);
                 Plot_single_hf->AddFrame(P3D_pRes, new TGLayoutHints(kLHintsLeft|kLHintsCenterY,UIS(20),0,0,0));
                 P3D_pRes->Connect("Clicked()","PlotSingleFrame",this,"ToggleResidual()");
                 P3D_pRes->Connect("Clicked()","PlotSingleFrame",this,"SelectAngle(=0)");
		 
           AddFrame(Plot_single_hf, new TGLayoutHints(kLHintsCenterX,UIS(2),UIS(2),0,UIS(2)));
        
	// horizontal frame
        Status_hf = new TGHorizontalFrame(this,UIS(206),UIS(202),kHorizontalFrame | kSunkenFrame);
	    
	    CountsOverBGlabel1 = new TGLabel(Status_hf,"Counts over the Background");
	    CountsOverBGlabel1->SetTextJustify(36);
	    CountsOverBGlabel1->SetMargins(0,0,0,0);
	    CountsOverBGlabel1->SetWrapLength(-1);
	    Status_hf->AddFrame(CountsOverBGlabel1, new TGLayoutHints(kLHintsLeft | kLHintsBottom,UIS(2),UIS(2),UIS(2),UIS(2)));
	    
	    CountsOverBGlabel2 = new TGLabel(Status_hf,"0");
	    CountsOverBGlabel2->SetTextJustify(36);
	    CountsOverBGlabel2->SetMargins(0,0,0,0);
	    CountsOverBGlabel2->SetWrapLength(-1);
	    Status_hf->AddFrame(CountsOverBGlabel2, new TGLayoutHints(kLHintsLeft | kLHintsBottom,UIS(2),UIS(2),UIS(2),UIS(2)));
	    
	    PosYlabel2 = new TGLabel(Status_hf,"n0");
	    PosYlabel2->SetTextJustify(36);
	    PosYlabel2->SetMargins(0,0,0,0);
	    PosYlabel2->SetWrapLength(-1);
	    Status_hf->AddFrame(PosYlabel2, new TGLayoutHints(kLHintsRight | kLHintsBottom,0,UIS(12),UIS(2),UIS(2)));	
	    
	    PosYlabel1 = new TGLabel(Status_hf,"N=");
	    PosYlabel1->SetTextJustify(36);
	    PosYlabel1->SetMargins(0,0,0,0);
	    PosYlabel1->SetWrapLength(-1);
	    Status_hf->AddFrame(PosYlabel1, new TGLayoutHints(kLHintsRight | kLHintsBottom,UIS(7),0,UIS(2),UIS(2)));  
	    
	    PosXlabel2 = new TGLabel(Status_hf,"e0");
	    PosXlabel2->SetTextJustify(36);
	    PosXlabel2->SetMargins(0,0,0,0);
	    PosXlabel2->SetWrapLength(-1);
	    Status_hf->AddFrame(PosXlabel2, new TGLayoutHints(kLHintsRight | kLHintsBottom,0,0,UIS(2),UIS(2)));
	    
	    PosXlabel1 = new TGLabel(Status_hf,"E=");
	    PosXlabel1->SetTextJustify(36);
	    PosXlabel1->SetMargins(0,0,0,0);
	    PosXlabel1->SetWrapLength(-1);
	    Status_hf->AddFrame(PosXlabel1, new TGLayoutHints(kLHintsRight | kLHintsBottom,0,0,UIS(2),UIS(2)));
	
        AddFrame(Status_hf, new TGLayoutHints(kLHintsBottom | kLHintsFillX | kLHintsExpandX,0,0,0,0));
           
           fManager3D->SetRefresh(true);
	   UpdateHistos(true);  
           
           if(firstActive<fManager3D->GetThetaBins()){
		SelectAngle(firstActive);
	   }else{
	        P3D_pData->SetEnabled(kFALSE);
		P3D_pFit->SetEnabled(kFALSE);
		P3D_pBG->SetEnabled(kFALSE);
		P3D_pComp->SetEnabled(kFALSE);
		P3D_pRes->SetEnabled(kFALSE);
	   }
	   
           Plot_single_canvas->Resize();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

PlotSingleFrame::~PlotSingleFrame(){
  if(datahistVec.size()>0){
    for(unsigned int i=0; i<datahistVec.size(); i++){
      delete datahistVec[i];
    }
    datahistVec.clear();
  }
  
  if(datahistRangeVec.size()>0){
    for(unsigned int i=0; i<datahistRangeVec.size(); i++){
      delete datahistRangeVec[i];
    }
    datahistRangeVec.clear();
  }
  
  if(fithistVec.size()>0){
    for(unsigned int i=0; i<fithistVec.size(); i++){
      delete fithistVec[i];
    }
    fithistVec.clear();
  }
  
  if(bghistVec.size()>0){
    for(unsigned int i=0; i<bghistVec.size(); i++){
      delete bghistVec[i];
    }
    bghistVec.clear();
  }
  
  if(reshistVec.size()>0){
    for(unsigned int i=0; i<reshistVec.size(); i++){
      delete reshistVec[i];
    }
    reshistVec.clear();
  }
  
  if(reshistRangeVec.size()>0){
    for(unsigned int i=0; i<reshistRangeVec.size(); i++){
      delete reshistRangeVec[i];
    }
    reshistRangeVec.clear();
  }
   
   if(SingleShapeVec.size()>0){
     for(unsigned int i=0; i<SingleShapeVec.size(); i++){
       if(SingleShapeVec[i].size()>0){
         for(unsigned int j=0; j< SingleShapeVec[i].size(); j++){
           delete SingleShapeVec[i][j];
         }
         SingleShapeVec[i].clear();
       }
     }
     SingleShapeVec.clear();
   }
   
   if(CompsVec.size()>0){
    for(unsigned int i=0; i<CompsVec.size(); i++){
      if(CompsVec[i].size()>0){
	for(unsigned int j=0; j< CompsVec[i].size(); j++){
	  delete CompsVec[i][j];
	}
	CompsVec[i].clear();
      }
    }
    CompsVec.clear();
   }
   
    if(CompsTotalProjVec.size()>0){
      for(unsigned int i=0; i<CompsTotalProjVec.size(); i++) delete CompsTotalProjVec[i];
      CompsTotalProjVec.clear();
    }
  
    if(w1) delete w1;
    if(w2) delete w2;
    if(w3) delete w3;
    if(w4) delete w4;
    if(w5) delete w5;
    if(w6) delete w6;
    SetCleanup(kDeepCleanup);
    Cleanup();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void PlotSingleFrame::InitFriends(){
  fManager3D = FitManager3D::getInstance();
  sHandler = SessionHandler::getInstance();
  mReader=MatrixReader::getInstance();
  hHandler=HistoHandler::getInstance();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void PlotSingleFrame::ToggleResidual(){
  if(P3D_pRes->IsOn()){      
       P3D_pData->SetEnabled(kFALSE);
       P3D_pFit->SetEnabled(kFALSE);
       P3D_pBG->SetEnabled(kFALSE);
       P3D_pComp->SetEnabled(kFALSE);
       CountsOverBGlabel1->SetText("Residual Mean:");
       PosYlabel1->SetText("Resiudal=");
  }else{  
       P3D_pData->SetEnabled(kTRUE);
       P3D_pFit->SetEnabled(kTRUE);
       P3D_pBG->SetEnabled(kTRUE);
       P3D_pComp->SetEnabled(kTRUE);
       CountsOverBGlabel1->SetText("Counts over the Background");
       PosYlabel1->SetText("N=");
  }
  Y1=0;
  if(datahist) datahist->SetMinimum(-1111);
  if(fithist) fithist->SetMinimum(-1111);
  if(bghist) bghist->SetMinimum(-1111);
  if(reshist) reshist->SetMinimum(-1111);
      
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void PlotSingleFrame::UpdateHistos(bool CalcFCN){
  if(datahistRangeVec.size()>0){
    for(unsigned int i=0; i<datahistRangeVec.size(); i++){
      delete datahistRangeVec[i];
    }
    datahistRangeVec.clear();
  }
  
  if(fithistVec.size()>0){
    for(unsigned int i=0; i<fithistVec.size(); i++){
      delete fithistVec[i];
    }
    fithistVec.clear();
  }
  
  if(bghistVec.size()>0){
    for(unsigned int i=0; i<bghistVec.size(); i++){
      delete bghistVec[i];
    }
    bghistVec.clear();
  }
  
  if(reshistVec.size()>0){
    for(unsigned int i=0; i<reshistVec.size(); i++){
      delete reshistVec[i];
    }
    reshistVec.clear();
  }
  
  if(reshistRangeVec.size()>0){
    for(unsigned int i=0; i<reshistRangeVec.size(); i++){
      delete reshistRangeVec[i];
    }
    reshistRangeVec.clear();
  }
  
  //total projection histos
  if(fithistTotalProj) delete fithistTotalProj;
  fithistTotalProj=NULL;
  if(bghistTotalProj) delete bghistTotalProj;
  bghistTotalProj=NULL;
  
  for(unsigned int i=0; i<CompsTotalProjVec.size(); i++){
    delete CompsTotalProjVec[i];
  }
  CompsTotalProjVec.clear();
  
  for(unsigned int i=0; i<SingleShapeTotalProjVec.size(); i++){
    delete SingleShapeTotalProjVec[i];
  }
  SingleShapeTotalProjVec.clear();
  
  //refresh fit function
  if(CalcFCN) fManager3D->GetFCN();
  
  vector<TH1F*> aHistoVec;
  char txt[100];
  char txt2[100];
  
  for(int i=0; i<fManager3D->GetThetaBins(); i++){
    datahistRangeVec.push_back(fManager3D->GetDataRange(i));
    datahistRangeVec.back()->SetStats(0);
    datahistRangeVec.back()->SetLineColor(14);
    datahistRangeVec.back()->SetLineWidth(2);
    
    sprintf(txt, "bghist%i", i);
    sprintf(txt2, "Background %i", i);
    bghistVec.push_back(hHandler->exportSpec(fManager3D->GetSCalc()->GetBGspec(), txt, txt2, i));
    bghistVec.back()->SetLineColor(4);
    bghistVec.back()->SetLineWidth(2);
    bghistVec.back()->SetStats(0);
    if(!fManager3D->IsExcluded(i)){
      if(bghistTotalProj) hHandler->Add2First(bghistTotalProj, bghistVec.back());
      else{
	bghistTotalProj=new TH1F(*(bghistVec.back()));
	bghistTotalProj->SetTitle((char*) "Total projection");
      }
    }
    
    reshistVec.push_back(fManager3D->GetFitResidualHisto(i, false));
    reshistVec.back()->SetStats(0);
    reshistVec.back()->SetLineColor(17);
    reshistVec.back()->SetLineWidth(2);
    
    reshistRangeVec.push_back(fManager3D->GetFitResidualHistoRange(i, false));
    reshistRangeVec.back()->SetStats(0);
    reshistRangeVec.back()->SetLineColor(14);
    reshistRangeVec.back()->SetLineWidth(2);
    
    if(mReader->GetProjections() != NULL){
      fithistVec.push_back(fManager3D->GetFitHisto(i, false));
      fithistVec.back()->SetStats(0);
      fithistVec.back()->SetLineColor(2);
      fithistVec.back()->SetLineWidth(2);
      
      if(!fManager3D->IsExcluded(i)){
	if(fithistTotalProj) hHandler->Add2First(fithistTotalProj, fithistVec.back());
	else{
	  fithistTotalProj=new TH1F(*(fithistVec.back()));
	  fithistTotalProj->SetTitle((char*) "Total projection");
	}
      }
    }
    
  }
  
  if(mReader->GetProjections() != NULL){
      
      fManager3D->GetSingleShapeHistos(&SingleShapeVec);
      for(unsigned int i=0; i<SingleShapeVec.size(); i++){
        for(unsigned int j=0; j<SingleShapeVec[i].size(); j++){
          SingleShapeVec[i][j]->SetStats(0);
          SingleShapeVec[i][j]->SetLineColor(48);
          SingleShapeVec[i][j]->SetLineWidth(1);
	  
	  if(!fManager3D->IsExcluded(j)){
	    if(SingleShapeTotalProjVec.size()<=i){
	      SingleShapeTotalProjVec.push_back(new TH1F(*(SingleShapeVec[i][j])));
	      SingleShapeTotalProjVec.back()->SetTitle((char*) "Total projection");
	    }else hHandler->Add2First(SingleShapeTotalProjVec[i], SingleShapeVec[i][j]);
	  }
        }
      }
      
      if(CompsVec.size()>0){
	for(unsigned int i=0; i<CompsVec.size(); i++){
	  if(CompsVec[i].size()>0){
	    for(unsigned int j=0; j< CompsVec[i].size(); j++){
	      delete CompsVec[i][j];
	    }
	    CompsVec[i].clear();
	  }
	}
	CompsVec.clear();
      }
      if(CompsTotalProjVec.size()>0){
	for(unsigned int i=0; i<CompsTotalProjVec.size(); i++) delete CompsTotalProjVec[i];
	CompsTotalProjVec.clear();
      }
      
      if(P3D_pComp->IsOn()){
	  GetComponents();
      }
  }
    
//     fManager3D->GetSCalc()->GetLOIpeakAreas();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void PlotSingleFrame::GetComponents(){
  if(CompsVec.size()>0){
    for(unsigned int i=0; i<CompsVec.size(); i++){
      if(CompsVec[i].size()>0){
	for(unsigned int j=0; j< CompsVec[i].size(); j++){
	  delete CompsVec[i][j];
	}
	CompsVec[i].clear();
      }
    }
    CompsVec.clear();
  }
  if(CompsTotalProjVec.size()>0){
    for(unsigned int i=0; i<CompsTotalProjVec.size(); i++) delete CompsTotalProjVec[i];
    CompsTotalProjVec.clear();
  }
   
  fManager3D->GetComponents(&CompsVec);
  
  for(unsigned int i=0; i<CompsVec.size(); i++){
    for(unsigned int j=0; j<CompsVec[i].size(); j++){
      CompsVec[i][j]->SetStats(0);
      CompsVec[i][j]->SetLineColor(2);
      CompsVec[i][j]->SetLineStyle(3);
      CompsVec[i][j]->SetLineWidth(1);
      
      if(!fManager3D->IsExcluded(j)){
	if(CompsTotalProjVec.size()<=i){
	  CompsTotalProjVec.push_back(new TH1F(*(CompsVec[i][j])));
	  CompsTotalProjVec.back()->SetTitle((char*) "Total projection");
	}else hHandler->Add2First(CompsTotalProjVec[i], CompsVec[i][j]);
      }
    }
  }
   
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void PlotSingleFrame::SelectAngle(Int_t i){
  int sel=Plot_single_Combo->GetSelected();
  
  //selection -1 selects the sum-spectrum!!
  
  if(i==-2){   //go back one angle
      if(sel>=0){
	  Int_t call=sel-1;
	  while(fManager3D->IsExcluded(call) && call>=-1) call--; 
          if(call>=-1) Plot_single_Combo->Select(call);  //this calls this funtion again
      }
      return; 
  }
  else if(i==-3){  //go forward one angle
      if(sel<fManager3D->GetThetaBins()-1){
	  Int_t call=sel+1;
	  while(fManager3D->IsExcluded(call) && call<fManager3D->GetThetaBins()) call++; 
          if(call<fManager3D->GetThetaBins()) Plot_single_Combo->Select(call);  //this calls this funtion again
      }
      return; 
  }
  
  activeHistos.clear();
  
  Plot_single_canvas->Clear();
  Plot_single_canvas->cd();
    
  firstHist=0;
  
  if(sel==-1 && i==-1){	//selected sum-histogram
    P3D_pRes->SetState(kButtonUp, kTRUE);
    P3D_pRes->SetEnabled(kFALSE);
  }else if(!P3D_pRes->IsEnabled()) P3D_pRes->SetEnabled(kTRUE);
  
  if((sel>=0) && P3D_pRes->IsOn()){ // plot residuals
      Plot_single_canvas->Divide(2,1);
      
      
      Plot_single_canvas->cd(1);
      gPad->SetBorderMode(0);
      gPad->SetPad(0,0,0.7,1);
      pad1=dynamic_cast<TPad*> gPad;

      reshist=reshistVec[sel];
      reshist->Draw();
      firstHist=4;
      activeHistos.push_back(4);
      
      reshistRange=reshistRangeVec[sel];
      reshistRange->Draw("same");
      
      
      Plot_single_canvas->SetGridy(1);
      
      if(w1) delete w1;
      if(w2) delete w2;
      if(w3) delete w3;
      
      Double_t x1, x2;
      if(X1){
	x1=fManager3D->GetEMin() + (X1-1)*fManager3D->GetERes();
	x2=fManager3D->GetEMin() + X2*fManager3D->GetERes();
      }else{
	x1=fManager3D->GetEMin();
	x2=fManager3D->GetEMax();
      }
      
      meanRes=fManager3D->GetFitResidualMean(sel);
            
      w1 = new TLine(x1,meanRes,x2,meanRes);
      w1->SetLineColor(2);
      w1->SetLineStyle(2);
      w1->SetLineWidth(2);
      w1->Draw("same");
      
      w2 = new TLine(x1,1.,x2,1.);
      w2->SetLineColor(1);
      w2->SetLineStyle(7);
      w2->SetLineWidth(2);
      w2->Draw("same");
      
      w3 = new TLine(x1,-1.,x2,-1.);
      w3->SetLineColor(1);
      w3->SetLineStyle(7);
      w3->SetLineWidth(2);
      w3->Draw("same");
      
      reshist->SetMinimum(-5);
      reshist->SetMaximum(5);
      
      if(X1){
          reshist->GetXaxis()->SetRange(X1, X2);
       }
       pad1->Connect("RangeAxisChanged()", "PlotSingleFrame", this, "GetSize()");
       
      // pad 2 -> distribtion of squared residuals
      
      Plot_single_canvas->cd(2);
      gPad->SetBorderMode(0);
      gPad->SetPad(0.7,0,1,1);
      pad2=dynamic_cast<TPad*> gPad;
      
      if(resDistHist) delete resDistHist;
      if(X1) resDistHist = fManager3D->GetFitResidualDist(sel, x1, x2, false);
      else resDistHist = fManager3D->GetFitResidualDist(sel, false);
      
      Float_t ymin = 0;
      Float_t ymax = max(1.1, 1.1*resDistHist->GetMaximum());
      Int_t nbins = resDistHist->GetNbinsX();
      Float_t xmin = resDistHist->GetBinLowEdge(1);;
      Float_t xmax = resDistHist->GetBinLowEdge(nbins+1);
      Float_t width =2* (xmax-xmin)/nbins;
      
      gPad->DrawFrame(ymin,xmin,ymax,xmax);
      
      //loop on bins and draw a TPave
      Float_t xbinmin = ymin;
      
      resDistPave.clear();
      for (Int_t i=1; i<=nbins; i++) {
	  Float_t xbinmax = resDistHist->GetBinContent(i);
	  Float_t ybin = resDistHist->GetBinCenter(i);
	  Float_t ybinmin = ybin -width*resDistHist->GetBinWidth(i);
	  Float_t ybinmax = ybin +width*resDistHist->GetBinWidth(i);
	  resDistPave.push_back(new TPave(xbinmin,ybinmin,xbinmax,ybinmax));
	  resDistPave[i-1]->SetFillColor(17);
	  resDistPave[i-1]->SetLineColor(17);
	  resDistPave[i-1]->SetShadowColor(0);
	  resDistPave[i-1]->SetBorderSize(1);
	  resDistPave[i-1]->Draw();
      }
      
      if(w4) delete w4;
      if(w5) delete w5;
      if(w6) delete w6;
      if(w7) delete w7;
       
      w4 = new TLine(0,0,ymax,0);
      w4->SetLineColor(1);
      w4->SetLineStyle(1);
      w4->SetLineWidth(2);
      w4->Draw("same");
      
      w5 = new TLine(0,1,ymax,1);
      w5->SetLineColor(1);
      w5->SetLineStyle(2);
      w5->SetLineWidth(2);
      w5->Draw("same");
      
      w6 = new TLine(0,-1,ymax,-1);
      w6->SetLineColor(1);
      w6->SetLineStyle(2);
      w6->SetLineWidth(2);
      w6->Draw("same");
       
      w7 = new TLine(0,meanRes,ymax,meanRes);
      w7->SetLineColor(2);
      w7->SetLineStyle(1);
      w7->SetLineWidth(2);
      w7->Draw("same");
      
      pad2->SetEditable(kFALSE);
            
  }else{  
      Plot_single_canvas->SetGridy(0);
      //the data
      if(P3D_pData->IsOn()){
	  if(sel>=0) datahist=datahistVec[sel];
	  else datahist=datahistTotalProj;
	  
	  datahist->Draw();
	  firstHist=1;
	  activeHistos.push_back(1);
	  
	  if(sel>=0){
	    datahistRange=datahistRangeVec[sel];
	    datahistRange->Draw("same");
	  }
      }
      //the fit
      if(P3D_pFit->IsOn() && (mReader->GetProjections() != NULL)){
	  if(sel>=0) fithist=fithistVec[sel];
	  else fithist = fithistTotalProj;
	  
	  if(P3D_pData->IsOn()){
	      fithist->Draw("same");
	  }else{
	      fithist->Draw(); 
	      firstHist=2;   
	  }
	  activeHistos.push_back(2);
	  
	  if(P3D_pComp->IsOn()){
	      if(CompsVec.size()==0) GetComponents();
	      
 	      for(unsigned int i=0; i<CompsVec.size(); i++){
 		if(sel>=0) CompsVec[i][sel]->Draw("same");
		else CompsTotalProjVec[i]->Draw("same");
 	      }  
	      	      
 	      for(unsigned int i=0; i<SingleShapeVec.size(); i++){
 		if(sel>=0) SingleShapeVec[i][sel]->Draw("same");
		else SingleShapeTotalProjVec[i]->Draw("same");
 	      }
	      
	      //draw all thick again
	      fithist->Draw("same");
          }
      }
      
      //the background
      if(P3D_pBG->IsOn()){
	  if(sel>=0) bghist=bghistVec[sel];
	  else bghist=bghistTotalProj;
	  
	  if(P3D_pData->IsOn() || P3D_pFit->IsOn()){
	      bghist->SetStats(0);
	      bghist->Draw("same");      
	  }
	  else{
	    bghist->Draw();
	    firstHist=3;
	  }
	  activeHistos.push_back(3);
      }
  }
  
  if(X1){
       if(firstHist==1){
          datahist->GetXaxis()->SetRange(X1, X2);
       }else if(firstHist==2){
          fithist->GetXaxis()->SetRange(X1, X2);
       }else if(firstHist==3){
          bghist->GetXaxis()->SetRange(X1, X2);
       }else if(firstHist==4){
          reshist->GetXaxis()->SetRange(X1, X2);
       }   
  }
  if(Y1){
       if(firstHist==1){
	  datahist->SetMinimum(Y1);
	  datahist->SetMaximum(Y2);
       }else if(firstHist==2){
	  fithist->SetMinimum(Y1);
	  fithist->SetMaximum(Y2);
       }else if(firstHist==3){
	  bghist->SetMinimum(Y1);
	  bghist->SetMaximum(Y2);
       }else if(firstHist==4){
	  reshist->SetMinimum(Y1);
	  reshist->SetMaximum(Y2);
       }   
  }
  Plot_single_canvas->Modified();
  Plot_single_canvas->Update();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void PlotSingleFrame::SliderMoved(){
   int sel=Plot_single_Combo->GetSelected();
  
  for(unsigned int i=0; i<activeHistos.size(); i++){
    if(activeHistos[i]==1){
      datahist->GetXaxis()->SetRange(Hslider->GetMinPosition(), Hslider->GetMaxPosition());
      datahistRange->GetXaxis()->SetRange(Hslider->GetMinPosition(), Hslider->GetMaxPosition());
      Plot_single_canvas->Modified();
      Plot_single_canvas->Update();
    }else if(activeHistos[i]==2){
      fithist->GetXaxis()->SetRange(Hslider->GetMinPosition(), Hslider->GetMaxPosition());
      if(P3D_pComp->IsOn()){
	      for(unsigned int i=0; i<CompsVec.size(); i++){
		    if(sel>=0) CompsVec[i][sel]->GetXaxis()->SetRange(Hslider->GetMinPosition(), Hslider->GetMaxPosition());
		    else CompsTotalProjVec[i]->GetXaxis()->SetRange(Hslider->GetMinPosition(), Hslider->GetMaxPosition());
	      }  
	      for(unsigned int i=0; i<SingleShapeVec.size(); i++){
		    if(sel>=0) SingleShapeVec[i][sel]->GetXaxis()->SetRange(Hslider->GetMinPosition(), Hslider->GetMaxPosition());
		    else SingleShapeTotalProjVec[i]->GetXaxis()->SetRange(Hslider->GetMinPosition(), Hslider->GetMaxPosition());
	      }
      } 
      Plot_single_canvas->Modified();
      Plot_single_canvas->Update();
    }else if(activeHistos[i]==3){
      bghist->GetXaxis()->SetRange(Hslider->GetMinPosition(), Hslider->GetMaxPosition());
      Plot_single_canvas->Modified();
      Plot_single_canvas->Update();
    }else if(activeHistos[i]==4){
      reshist->GetXaxis()->SetRange(Hslider->GetMinPosition(), Hslider->GetMaxPosition());
      reshistRange->GetXaxis()->SetRange(Hslider->GetMinPosition(), Hslider->GetMaxPosition());
      pad1->cd();
      pad1->Modified();
      pad1->Update();
    }
  }  
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void PlotSingleFrame::UpdatePos(Int_t event, Int_t px, Int_t py, TObject *){
  if (event == kKeyPress) {
      if(py==4114){	// 'left' arrow on the keyboard
	SelectAngle(-1);
      }else if(py==4116){	//'right' arrow on the keyboard
	SelectAngle(-2);
      }
      return;
   }
  
  
  if(P3D_pRes->IsOn()) pad1->cd();

  int EvX = gPad->GetEventX();
  int EvY = gPad->GetEventY();
  
  Double_t pdx = gPad->AbsPixeltoX(EvX);
  Double_t pdy = gPad->AbsPixeltoY(EvY);
  
  pdy = gPad->PadtoY(pdy);
  
  char buff[50];
  
  if(pdx>=gPad->GetUxmin() && pdx<= gPad->GetUxmax() && pdy>=gPad->GetUymin() && pdy <= gPad->GetUymax()){
    sprintf(buff, "%.2f", pdx);
    PosXlabel2->SetText(buff);
  
    sprintf(buff, "%.2f", pdy);
    PosYlabel2->SetText(buff);
  }else{
    PosXlabel2->SetText("---");
    PosYlabel2->SetText("---");
    
  }
  
  Layout();
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void PlotSingleFrame::GetSize(){
 if(firstHist==1){
      X1=datahist->GetXaxis()->GetFirst();
      X2=datahist->GetXaxis()->GetLast();
      if(datahist->GetMinimumStored() == -1111) Y1=0;	//if view is zoomed out, MinimumStored is -1111
      else{
	Y1=datahist->GetMinimum();
	Y2=datahist->GetMaximum();
      }
   }else if(firstHist==2){
      X1=fithist->GetXaxis()->GetFirst();
      X2=fithist->GetXaxis()->GetLast();
      if(fithist->GetMinimumStored() == -1111) Y1=0;
      else{
	Y1=fithist->GetMinimum();
	Y2=fithist->GetMaximum();
      }
   }else if(firstHist==3){
      X1=bghist->GetXaxis()->GetFirst();
      X2=bghist->GetXaxis()->GetLast();
      if(bghist->GetMinimumStored() == -1111) Y1=0;
      else{
	Y1=bghist->GetMinimum();
	Y2=bghist->GetMaximum();
      }
   }else if(firstHist==4){
      if((X1!=reshist->GetXaxis()->GetFirst() || X2 !=reshist->GetXaxis()->GetLast() ) && reshist->GetMinimumStored() != -1111){
	  pad1->cd();
	  
	  X1=reshist->GetXaxis()->GetFirst();
	  X2=reshist->GetXaxis()->GetLast();
	  if(reshist->GetMinimumStored() == -1111) Y1=0;
	  else{
	    Y1=reshist->GetMinimum();
	    Y2=reshist->GetMaximum();
	  }
	  
	  Double_t x1, x2;
	  x1=fManager3D->GetEMin() + (X1-1)*fManager3D->GetERes();
	  x2=fManager3D->GetEMin() + X2*fManager3D->GetERes();
 	  meanRes=fManager3D->GetFitResidualMean(Plot_single_Combo->GetSelected(), x1, x2);
	  w1->SetX1(x1);
          w1->SetX2(x2);
          w1->SetY1(meanRes);
          w1->SetY2(meanRes);
          
	  w2->SetX1(x1);
          w2->SetX2(x2);
	  
	  w3->SetX1(x1);
          w3->SetX2(x2);
	  
	  pad1->Draw();
	  
	  /// squared residual distribution
	  
	  pad2->cd();
	  pad2->SetEditable(kTRUE);
 	  pad2->Clear();
	  
 	  if(resDistHist) delete resDistHist;
 	  resDistHist = fManager3D->GetFitResidualDist(Plot_single_Combo->GetSelected(), x1, x2, false);
	  
	  Float_t ymin = 0;
	  Float_t ymax = max(1.1, 1.1*resDistHist->GetMaximum());
	  Int_t nbins = resDistHist->GetNbinsX();
	  Float_t xmin = resDistHist->GetBinLowEdge(1);;
	  Float_t xmax = resDistHist->GetBinLowEdge(nbins+1);
	  Float_t width =2* (xmax-xmin)/nbins;
	  
 	  pad2->DrawFrame(ymin,xmin,ymax,xmax);
	  
	  //loop on bins and draw a TPave
	  Float_t xbinmin = ymin;
	  
	  resDistPave.clear();
	  for (Int_t i=1; i<=nbins; i++) {
	      Float_t xbinmax = resDistHist->GetBinContent(i);
	      Float_t ybin = resDistHist->GetBinCenter(i);
	      Float_t ybinmin = ybin -width*resDistHist->GetBinWidth(i);
	      Float_t ybinmax = ybin +width*resDistHist->GetBinWidth(i);
	      resDistPave.push_back(new TPave(xbinmin,ybinmin,xbinmax,ybinmax));
	      resDistPave[i-1]->SetFillColor(17);
	      resDistPave[i-1]->SetLineColor(17);
	      resDistPave[i-1]->SetShadowColor(0);
	      resDistPave[i-1]->SetBorderSize(1);
	      resDistPave[i-1]->Draw();
	  }	  
	  
 	  w4->SetX2(ymax);
 	  w4->Draw();
	  
	  w5->SetX2(ymax);
 	  w5->Draw("same");
	  
          w6->SetX2(ymax);
          w6->Draw("same");
	  
	  w7->SetX2(ymax);
          w7->SetY1(meanRes);
          w7->SetY2(meanRes);
 	  w7->Draw("same");
	  
          pad2->Modified();
	  pad2->Update();
	  pad2->SetEditable(kFALSE);
	  
      }
      
	  X1=reshist->GetXaxis()->GetFirst();
	  X2=reshist->GetXaxis()->GetLast();
	  if(reshist->GetMinimumStored() == -1111) Y1=0;
	  else{
	    Y1=reshist->GetMinimum();
	    Y2=reshist->GetMaximum();
	  }
   }
   char buff[50];
   if(P3D_pRes->IsOn()) sprintf(buff, "%.1f", meanRes);
   else{
     if(Plot_single_Combo->GetSelected()>=0) sprintf(buff, "(E=%.2f ... %.2f): %.1f", fManager3D->GetEMin() + (X1-1)*fManager3D->GetERes(), fManager3D->GetEMin() + (X2)*fManager3D->GetERes(), fManager3D->GetCountsOverBG(Plot_single_Combo->GetSelected(), X1-1, X2-1));
     else sprintf(buff, "(E=%.2f ... %.2f): %.1f", fManager3D->GetEMin() + (X1-1)*fManager3D->GetERes(), fManager3D->GetEMin() + (X2)*fManager3D->GetERes(), fManager3D->GetCountsOverBGtotal(X1-1, X2-1));
   }
   CountsOverBGlabel2->SetText(buff);
   Hslider->SetPosition(X1, X2);
   
   Layout();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....
