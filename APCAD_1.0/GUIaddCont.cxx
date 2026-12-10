/// ****************************************************************
/// ** FILE: GUIaddCont.cxx
/// ** provides GUI for adding contaminants
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#include "GUIaddCont.h"
#include "uiscale.h"
#include "shapeCalculator.h"

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

AddContFrame::AddContFrame(TGCompositeFrame* cont) : TGVerticalFrame(cont){
  
  InitFriends();
  
  datahist=NULL;
  fithist=NULL;
  bghist=NULL;
  temphist1D=NULL;
  CheckContHist=NULL;
  
  X1=0;
  Y1=0.;
  
  GetHistos();
   
  cont->AddFrame(this, new TGLayoutHints(kLHintsExpandX | kLHintsExpandY | kLHintsFillY | kLHintsFillX, 0,0,0,0));  
 
        // horizontal frame
        cont_upper_hf = new TGHorizontalFrame(this,kHorizontalFrame);
        AddFrame(cont_upper_hf, new TGLayoutHints(kLHintsCenterX | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
        
                // vertical frame
                TGVerticalFrame *cont_choice_vf = new TGVerticalFrame(cont_upper_hf, kVerticalFrame);
                cont_upper_hf->AddFrame(cont_choice_vf, new TGLayoutHints(kLHintsCenterX | kLHintsTop,0,0,0,0));
                
                        TGVButtonGroup *cont_choice_Bgroup = new TGVButtonGroup(cont_choice_vf);
                        cont_choice_vf->AddFrame(cont_choice_Bgroup, new TGLayoutHints(kLHintsLeft| kLHintsTop, 0,0,0,0));
                        cont_choice_Bgroup->Connect("Clicked(Int_t)","AddContFrame",this,"ChooseContShortLived(Int_t)");
                          	  
                                  ShortLivedRadio = new TGRadioButton(cont_choice_Bgroup, "shortlived", 0);
                                  ShortLivedRadio->Associate(cont_choice_Bgroup); 
				  
				  LongLivedRadio = new TGRadioButton(cont_choice_Bgroup, "longlived (but flying)", 1);
                                  LongLivedRadio->Associate(cont_choice_Bgroup);  
				  
                                  StoppedRadio = new TGRadioButton(cont_choice_Bgroup, "stopped", 2);
                                  StoppedRadio->Associate(cont_choice_Bgroup); 
                                  
                                  LongLivedRadio->SetState(kButtonDown);
                        
                        TGHorizontalFrame *cont_button_hf = new TGHorizontalFrame(cont_choice_vf,kHorizontalFrame);
                        cont_choice_vf->AddFrame(cont_button_hf, new TGLayoutHints(kLHintsCenterX | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
                        
                                TGTextButton *cont_check_button = new TGTextButton(cont_button_hf,"Check shape");
                                cont_button_hf->AddFrame(cont_check_button, new TGLayoutHints(kLHintsTop,UIS(2),UIS(2),0,UIS(2)));
                                cont_check_button->Connect("Clicked()","AddContFrame",this,"SetContaminants(=kFALSE)");
                                
                                TGTextButton *cont_add_button = new TGTextButton(cont_button_hf,"Add");
                                cont_button_hf->AddFrame(cont_add_button, new TGLayoutHints(kLHintsTop,UIS(2),UIS(2),0,UIS(2)));
                                cont_add_button->Connect("Clicked()","AddContFrame",this,"SetContaminants(=kTRUE)");
                                
                                cont_check_button->Resize(UIS(90),UIS(25));
                                cont_add_button->Resize(UIS(90),UIS(25));
                                
                cont_parameter_hf.clear();
                cont_parameter_label.clear();
                cont_parameter_number.clear();
                cont_par_show.clear();
                
                // Parameters for contaminant lineshape
                cont_parameter_vf = new TGVerticalFrame(cont_upper_hf,kVerticalFrame);
                cont_upper_hf->AddFrame(cont_parameter_vf, new TGLayoutHints(kLHintsCenterX | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(20)));
                
                        for(int i=0; i<fManager3D->GetNParsShapeShortLived() + fManager3D->GetNParsAngDist(); i++){
                                cont_parameter_hf.push_back(new TGHorizontalFrame(cont_parameter_vf,kHorizontalFrame));
                                    cont_parameter_label.push_back(new TGLabel(cont_parameter_hf[i],""));
                                    cont_parameter_label[i]->SetTextJustify(36);
                                    cont_parameter_label[i]->SetMargins(0,0,0,0);
                                 cont_parameter_hf[i]->AddFrame(cont_parameter_label[i], new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));

                                    cont_parameter_number.push_back(new TGNumberEntryField(cont_parameter_hf[i], -1, 0, TGNumberFormat::kNESReal,TGNumberFormat::kNEAPositive));
                                    cont_parameter_number[i]->Resize(UIS(90), UIS(20));
                                    cont_parameter_number[i]->SetAlignment(kTextLeft);
                                 cont_parameter_hf[i]->AddFrame(cont_parameter_number[i], new TGLayoutHints(kLHintsRight | kLHintsTop,UIS(8),UIS(2),UIS(2),UIS(2)));

                                 cont_par_show.push_back(false);
                        }
                        
               ChooseContShortLived(1);
                
        cont_embcanvas = new TRootEmbeddedCanvas("Data-Plot",this, UIS(200),UIS(400)); 
        AddFrame(cont_embcanvas, new TGLayoutHints(kLHintsExpandX|kLHintsFillX|kLHintsExpandY|kLHintsTop,0,0,0,UIS(5)));
        
        //slider
        Hslider = new TGDoubleHSlider(this, 190, kDoubleScaleNo, -1,
                                       kHorizontalFrame);
                Hslider->Connect("PositionChanged()", "AddContFrame", this, "SliderMoved()");
                Hslider->SetRange(0,fManager3D->GetEBins());
                Hslider->SetPosition(0,fManager3D->GetEBins());
          
        AddFrame(Hslider, new TGLayoutHints(kLHintsExpandX|kLHintsFillX|kLHintsTop,UIS(5),UIS(5),0,0));

        cont_canvas = cont_embcanvas->GetCanvas();
        cont_canvas->SetBorderMode(0);
        cont_canvas->cd();
        cont_canvas->Connect("RangeAxisChanged()", "AddContFrame", this, "GetSize()");
        
        // Buttons for selecting the polar angle displayed
        cont_anglechoice_hf = new TGHorizontalFrame(this,kHorizontalFrame);
                
                 // one angle back button
                 cont_GoThetaBack_button = new TGTextButton(cont_anglechoice_hf,"<");
                 cont_GoThetaBack_button->SetTextJustify(36);
                 cont_GoThetaBack_button->SetMargins(0,0,0,0);
                 cont_GoThetaBack_button->SetWrapLength(-1);
                 cont_GoThetaBack_button->Resize(UIS(15),UIS(22));
                 cont_GoThetaBack_button->Connect("Clicked()","AddContFrame",this,"ContSelectAngle(=-1)");
                 cont_anglechoice_hf->AddFrame(cont_GoThetaBack_button, new TGLayoutHints(kLHintsCenterX | kLHintsTop,UIS(2),UIS(2),UIS(2),0));
                
                 // combo box
                 cont_Combo = new TGComboBox(cont_anglechoice_hf,-1,kHorizontalFrame | kSunkenFrame | kDoubleBorder | kOwnBackground);
                 cont_Combo->Resize(UIS(120),UIS(22));
		 
		 Int_t firstActive=0;
		 while(fManager3D->IsExcluded(firstActive) && firstActive<fManager3D->GetThetaBins()){
		   firstActive++;		   
		 }
		 
                 for (int i = firstActive; i < fManager3D->GetThetaBins(); i++) {
                    char tmp[20];
		    while(fManager3D->IsExcluded(i) && i<fManager3D->GetThetaBins()+1) i++;       //don't use excluded angluar bins
		    if(i>= fManager3D->GetThetaBins()){
		      break;
		    }
			    
                    sprintf(tmp, "%i) %.2f deg", i+1, fManager3D->GetTheta(i));
		    
                    cont_Combo->AddEntry(tmp, i);
                 }         
                 cont_Combo->Select(firstActive);
                 cont_Combo->Connect("Selected(Int_t)", "AddContFrame", this, "ContSelectAngle(Int_t)");
                 cont_anglechoice_hf->AddFrame(cont_Combo, new TGLayoutHints(kLHintsCenterX | kLHintsTop,UIS(4),UIS(4),UIS(1),0));
         
                 // one angle forward button
                 cont_GoThetaForward_button = new TGTextButton(cont_anglechoice_hf,">");
                 cont_GoThetaForward_button->SetTextJustify(36);
                 cont_GoThetaForward_button->SetMargins(0,0,0,0);
                 cont_GoThetaForward_button->SetWrapLength(-1);
                 cont_GoThetaForward_button->Resize(UIS(15),UIS(22));
                 cont_GoThetaForward_button->Connect("Clicked()","AddContFrame",this,"ContSelectAngle(=-2)");
                 cont_anglechoice_hf->AddFrame(cont_GoThetaForward_button, new TGLayoutHints(kLHintsLeft | kLHintsCenterX | kLHintsTop,UIS(1),0,UIS(1),0));
 
           AddFrame(cont_anglechoice_hf, new TGLayoutHints(kLHintsCenterX,UIS(2),UIS(2),UIS(2),UIS(5)));
           
           ContSelectAngle(firstActive);
                        
  MapSubwindows();    
  Layout();
  MapWindow();  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

AddContFrame::~AddContFrame(){
    SetCleanup(kDeepCleanup);
    Cleanup();
    if(datahistVec.size()>0){
      for(int i=0; i<fManager3D->GetThetaBins(); i++){
        delete datahistVec[i];
        delete fithistVec[i];
        delete bghistVec[i];
      }
      datahistVec.clear();
      fithistVec.clear();
      bghistVec.clear();
    }
    if(temphist1D) delete temphist1D;
    if(CheckContHist) delete CheckContHist;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void AddContFrame::InitFriends(){
    sHandler = SessionHandler::getInstance();
    fManager3D = FitManager3D::getInstance();
    histo = HistoHandler::getInstance();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void AddContFrame::ChooseContShortLived(Int_t sel){ 
  //function to set wether contaminant is shortlived, longlived or stopped.
  //strangly, this funtion also sets wether is has an own angular distribution or not
  //sel=-1: toggle own ang dist
  //sel= 0 short - lived || 1 long - lived  || 2 stopped
  
 for(int i=0; i<fManager3D->GetNParsShapeShortLived() + fManager3D->GetNParsAngDist(); i++){ 
   if(cont_par_show[i]){
     cont_parameter_vf->RemoveFrame(cont_parameter_hf[i]);
   }
 }
 
 if(CheckContHist) delete CheckContHist;
 CheckContHist = NULL;
 
 int nParas=0;
 
 if(sel==0){  /// short-lived contaminant
    nParas=fManager3D->GetNParsShapeShortLived();
   
    //Parameter fields for the lineshape
    for(int i=0; i<nParas; i++){
		cont_parameter_label[i]->SetText(fManager3D->GetParDescriptionShortLived(i));
		cont_par_show[i]=true;
		cont_parameter_vf->AddFrame(cont_parameter_hf[i], new TGLayoutHints(kLHintsRight | kLHintsTop,UIS(30),UIS(2),UIS(2),UIS(2)));
		cont_parameter_number[i]->SetFormat(TGNumberFormat::kNESReal,TGNumberFormat::kNEAPositive);
    }
    
    //Parameter fields for the angular distribution
    for(int i=0; i<fManager3D->GetNParsAngDist(); i++){
		cont_parameter_label[nParas+i]->SetText(fManager3D->GetParDescriptionAngDist(i));
		cont_par_show[nParas+i]=true;
		cont_parameter_vf->AddFrame(cont_parameter_hf[nParas+i], new TGLayoutHints(kLHintsRight | kLHintsTop,UIS(30),UIS(2),UIS(2),UIS(2)));
		cont_parameter_number[nParas+i]->SetFormat(TGNumberFormat::kNESReal,TGNumberFormat::kNEAAnyNumber);
    }
 }else if(sel==1){ /// long-lived contaminant
    nParas=fManager3D->GetNParsShapeLongLived();
   
    //Parameter fields for the lineshape
    for(int i=0; i<nParas; i++){
		cont_parameter_label[i]->SetText(fManager3D->GetParDescriptionLongLived(i));
		cont_par_show[i]=true;
		cont_parameter_vf->AddFrame(cont_parameter_hf[i], new TGLayoutHints(kLHintsRight | kLHintsTop,UIS(30),UIS(2),UIS(2),UIS(2)));
		cont_parameter_number[i]->SetFormat(TGNumberFormat::kNESReal,TGNumberFormat::kNEAPositive);
    }
    
    //Parameter fields for the angular distribution
    for(int i=0; i<fManager3D->GetNParsAngDist(); i++){
		cont_parameter_label[nParas+i]->SetText(fManager3D->GetParDescriptionAngDist(i));
		cont_par_show[nParas+i]=true;
		cont_parameter_vf->AddFrame(cont_parameter_hf[nParas+i], new TGLayoutHints(kLHintsRight | kLHintsTop,UIS(30),UIS(2),UIS(2),UIS(2)));
		cont_parameter_number[nParas+i]->SetFormat(TGNumberFormat::kNESReal,TGNumberFormat::kNEAAnyNumber);
    }
 }else if(sel==2){ /// stopped contaminant
    nParas=fManager3D->GetNParsShapeStopped();
   
    //Parameter fields for the lineshape
    for(int i=0; i<nParas; i++){
		cont_parameter_label[i]->SetText(fManager3D->GetParDescriptionStopped(i));
		cont_par_show[i]=true;
		cont_parameter_vf->AddFrame(cont_parameter_hf[i], new TGLayoutHints(kLHintsRight | kLHintsTop,UIS(30),UIS(2),UIS(2),UIS(2)));
		cont_parameter_number[i]->SetFormat(TGNumberFormat::kNESReal,TGNumberFormat::kNEAPositive);
    }
    
    //Parameter fields for the angular distribution
    for(int i=0; i<fManager3D->GetNParsAngDist(); i++){
		cont_parameter_label[nParas+i]->SetText(fManager3D->GetParDescriptionAngDist(i));
		cont_par_show[nParas+i]=true;
		cont_parameter_vf->AddFrame(cont_parameter_hf[nParas+i], new TGLayoutHints(kLHintsRight | kLHintsTop,UIS(30),UIS(2),UIS(2),UIS(2)));
		cont_parameter_number[nParas+i]->SetFormat(TGNumberFormat::kNESReal,TGNumberFormat::kNEAAnyNumber);
    }
 }
 
 Layout();
 MapSubwindows(); 
 MapWindow();       
}  

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void AddContFrame::SetContaminants(bool permanent){
  vector<Double_t> newPars;
  //add contaminants parameters
  // 0 - Contaminant is shortlived (0), longlived (1) or stopped (2)
  // 1 - rest energy
  // 2 - n_counts
  // 3 - (lifetime)
  // 4 - angDist A20
  // 5 - angDist A40
  
  //remember current histogram range
  GetSize();
  
  if(CheckContHist) delete CheckContHist;
  CheckContHist = NULL;
  
  //find out the functype and #parameters
  int nParas = 0;
  if(ShortLivedRadio->IsDown()) {	//short lived contaminant
    newPars.push_back(0);
    nParas=fManager3D->GetNParsShapeShortLived();
  }
  else if(LongLivedRadio->IsDown()) {	//long lived contaminant
    newPars.push_back(1);
    nParas=fManager3D->GetNParsShapeLongLived();
  }
  else if(StoppedRadio->IsDown()) {	//stopped contaminant
    newPars.push_back(2);
    nParas=fManager3D->GetNParsShapeStopped();
  }
  
  //add number of parameters for the angular distribution
  nParas+=fManager3D->GetNParsAngDist();
  
  for(int i=0; i<nParas; i++){
    newPars.push_back(cont_parameter_number[i]->GetNumber());
     cout << "   par " << i << "=" << newPars[i+1] << endl;
  }
  
  if(newPars[2]==0){
      new ShowMessage(fClient->GetRoot(), this, (char*) "No events.. Canceling.");
      return;     //do nothing if there's no counts in the peak
  }
    
  if(permanent){        //add the contaminant
        fManager3D->AddContaminant(newPars);
        GetHistos();
  }else{                ///check the contaminant
        
        CheckContHist = new gammaSpec(fManager3D->GetSumSpec());  //use copy constructor
	
	CalcCheckCont(newPars);
  }
  
  ContSelectAngle(cont_Combo->GetSelected()); //refresh plot
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void AddContFrame::SliderMoved(){
  datahist->GetXaxis()->SetRange(Hslider->GetMinPosition(), Hslider->GetMaxPosition());
  
  cont_canvas->Modified();
  cont_canvas->Update();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void AddContFrame::GetSize(){
      X1=datahist->GetXaxis()->GetFirst();
      X2=datahist->GetXaxis()->GetLast();
      if(datahist->GetMinimumStored() == -1111) Y1=0;   //if view is zoomed out, MinimumStored is -1111
      else{
        Y1=datahist->GetMinimum();
        Y2=datahist->GetMaximum();
      }
      Hslider->SetPosition(X1, X2);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void AddContFrame::GetHistos(){
  
   if(datahistVec.size()>0){
      for(int i=0; i<fManager3D->GetThetaBins(); i++){
        delete datahistVec[i];
        delete fithistVec[i];
        delete bghistVec[i];
      }
      datahistVec.clear();
      fithistVec.clear();
      bghistVec.clear();
  }
  
  datahist=NULL;
  
  fManager3D->GetFCN();
  
  vector<TH1F*> aHistoVec;
  char txt[100];
  char txt2[100];
  
  for(int i=0; i<fManager3D->GetThetaBins(); i++){
    datahistVec.push_back(fManager3D->GetData(i));
    datahistVec.back()->SetStats(0);
    datahistVec.back()->SetLineColor(15);
    datahistVec.back()->SetLineWidth(2);
    
    sprintf(txt, "bghist%i", i);
    sprintf(txt2, "Background %i", i);
    bghistVec.push_back(histo->exportSpec(fManager3D->GetSCalc()->GetBGspec(), txt, txt2, i));
    bghistVec.back()->SetLineColor(2);
    bghistVec.back()->SetLineWidth(2);
    bghistVec.back()->SetStats(0);
    
    
    if((MatrixReader::getInstance())->GetProjections() != NULL){
      fithistVec.push_back(fManager3D->GetFitHisto(i, false));
      fithistVec.back()->SetStats(0);
      fithistVec.back()->SetLineColor(4);
      fithistVec.back()->SetLineWidth(2);
    }
  }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void AddContFrame::ContSelectAngle(int i){
  
  int sel=cont_Combo->GetSelected();
  
  if(i==-1){   //go back one angle
      if(sel>0){
	  Int_t call=sel-1;
	  while(fManager3D->IsExcluded(call) && call>=0) call--; 
          if(call>=0) cont_Combo->Select(call);  //this calls this funtion again
      }
      return; 
  }
  else if(i==-2){  //go forward one angle
      if(sel<fManager3D->GetThetaBins()-1){
	  Int_t call=sel+1;
	  while(fManager3D->IsExcluded(call) && call<fManager3D->GetThetaBins()) call++; 
          if(call<fManager3D->GetThetaBins()) cont_Combo->Select(call);  //this calls this funtion again
      }
      return; 
  }
  
  cont_canvas->cd();
  
  if(datahist) GetSize();
  
  //the data
  datahist = datahistVec[sel];
  datahist->Draw();  
  
  //any temporary contaminant or the fit first to define the y-range
  if(CheckContHist){
     if(temphist1D) delete temphist1D;
     temphist1D = histo->exportSpec(CheckContHist, "ContHist", "Contaminant Lineshape", sel); 
     temphist1D->SetLineColor(8);
     temphist1D->SetStats(0);
     temphist1D->Draw("sames"); 
  }
   
  //the fit
  fithist = fithistVec[sel];
  fithist->Draw("sames");
  
  //the background
  bghist = bghistVec[sel];
  bghist->Draw("sames");
    
  //plot the fit / test histo on top again
  if(CheckContHist) temphist1D->Draw("sames"); 
  fithist->Draw("sames");
  bghist->Draw("sames");
 
  //re-set the plot zoom
  if(X1){
	  datahist->GetXaxis()->SetRange(X1, X2);
  }
  if(Y1){
	  datahist->SetMinimum(Y1);
	  datahist->SetMaximum(Y2);
  }
  
  cont_canvas->Modified();
  cont_canvas->Update();
  
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void AddContFrame::CalcCheckCont(vector<Double_t> pars){
  
  //Create a ShapeInfo object (defined in ShapeCalculator.h)
  ShapeInfo* testSI = new ShapeInfo(true, pars[0]==1, pars[0]==0, pars[0]==2);
  testSI->E0=pars[1];
  testSI->Norm=pars[2];
  if(testSI->ShortLived) testSI->tau=pars[3];
  else testSI->tau=-1.;
  testSI->AngDist->A20=pars[pars.size()-2];
  testSI->AngDist->A40=pars[pars.size()-1];
  fManager3D->GetSCalc()->CalcDecays(testSI);
  fManager3D->GetSCalc()->CalcAngDist(testSI->AngDist);
  
  //calculate lineshape
  for(int i=0; i<fManager3D->GetThetaBins(); i++){
    ShapeCalcTask(testSI, i, true);
  }
  
  //sum spectrum of new contaminant and former sum spectrum
  *CheckContHist = *(testSI->s3D);
  *CheckContHist += *(fManager3D->GetSumSpec());
  
  delete testSI;
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....
