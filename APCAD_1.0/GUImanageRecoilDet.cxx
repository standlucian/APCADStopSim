/// ****************************************************************
/// ** FILE: GUImanageRecoilDet.cxx
/// ** provides GUI for managing recoil detectors and setting hit-patterns
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#include "GUImanageRecoilDet.h"
#include "uiscale.h"

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

ManageRecoilDetFrame::ManageRecoilDetFrame(TGCompositeFrame* cont) : TGVerticalFrame(cont){
    
  InitFriends();
   
  cont->AddFrame(this, new TGLayoutHints(kLHintsExpandX | kLHintsExpandY | kLHintsFillY | kLHintsFillX, 0,0,0,0));
  
	  remove_recoil_label = new TGLabel(this,"Currently set Recoil Detectors");
	  remove_recoil_label->SetTextFont(fClient->GetFont(UIFont("-*-helvetica-*-*-*-*-12-*-*-*-*-*-*-*"))->GetFontStruct());
	  remove_recoil_label->SetTextJustify(36);
	  remove_recoil_label->SetMargins(0,0,0,0);
	  remove_recoil_label->SetWrapLength(-1);
	  this->AddFrame(remove_recoil_label, new TGLayoutHints(kLHintsCenterX | kLHintsTop,UIS(2),UIS(2),UIS(5),UIS(2)));
	
	  // list box
	  remove_recoil_listbox = new TGListBox(this);
	  char tmp[100];
	  for(unsigned int k=0; k<mReader->GetRecoilCondInfo()->size(); k++){          
		if((*(mReader->GetRecoilCondInfo()))[k][0]==1){   //circular detector
			  sprintf(tmp, "Detector %i: CIRCULAR", k+1);
		}else{
			  sprintf(tmp, "Detector %i: RECTANGULAR", k+1);
		}
		
		remove_recoil_listbox->AddEntry(tmp, k);
	  }
	  remove_recoil_listbox->Resize(UIS(480),UIS(160));
	  remove_recoil_listbox->Connect("Selected(Int_t)","ManageRecoilDetFrame",this,"DetSelect(Int_t)");
	  this->AddFrame(remove_recoil_listbox, new TGLayoutHints(kLHintsExpandX | kLHintsFillX | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
	
	  // horizontal frame
	  remove_recoil_hf = new TGHorizontalFrame(this,UIS(119),UIS(26),kHorizontalFrame);
	  this->AddFrame(remove_recoil_hf, new TGLayoutHints(kLHintsCenterX | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
	  
		    remove_recoil_remove_button = new TGTextButton(remove_recoil_hf,"Remove Detector");
		    remove_recoil_remove_button->SetTextJustify(36);
		    remove_recoil_remove_button->SetMargins(0,0,0,0);
		    remove_recoil_remove_button->SetWrapLength(-1);
		    remove_recoil_remove_button->Resize(UIS(53),UIS(22));
		    remove_recoil_remove_button->Connect("Clicked()","ManageRecoilDetFrame",this,"DeleteRecoilCond()");
		    remove_recoil_hf->AddFrame(remove_recoil_remove_button, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(5),UIS(2),UIS(2)));
		    
		    TGTextButton* assign_hitpat_button = new TGTextButton(remove_recoil_hf,"Assign Hit-Pattern");
		    assign_hitpat_button->SetTextJustify(36);
		    assign_hitpat_button->SetMargins(0,0,0,0);
		    assign_hitpat_button->SetWrapLength(-1);
		    assign_hitpat_button->Resize(UIS(53),UIS(28));
		    assign_hitpat_button->Connect("Clicked()","ManageRecoilDetFrame",this,"AssignHitPat()");
		    remove_recoil_hf->AddFrame(assign_hitpat_button, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(5),UIS(2),UIS(2)));
		    
		    TGTextButton* remove_hitpat_button = new TGTextButton(remove_recoil_hf,"Remove Hit-Pattern");
		    remove_hitpat_button->SetTextJustify(36);
		    remove_hitpat_button->SetMargins(0,0,0,0);
		    remove_hitpat_button->SetWrapLength(-1);
		    remove_hitpat_button->Resize(UIS(53),UIS(28));
		    remove_hitpat_button->Connect("Clicked()","ManageRecoilDetFrame",this,"RemoveHitPat()");
		    remove_recoil_hf->AddFrame(remove_hitpat_button, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(5),UIS(2),UIS(2)));
		    
	  InfoLabel = new TGLabel(this,"No detector selected");
	  InfoLabel->SetTextFont(fClient->GetFont(UIFont("-*-helvetica-*-*-*-*-12-*-*-*-*-*-*-*"))->GetFontStruct());
	  InfoLabel->SetTextJustify(36);
	  InfoLabel->SetMargins(0,0,0,0);
	  InfoLabel->SetWrapLength(-1);
	  this->AddFrame(InfoLabel, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(10),UIS(2),UIS(10),UIS(2)));
	  
	  InfoLabel2 = new TGLabel(this,"");
	  InfoLabel2->SetTextJustify(36);
	  InfoLabel2->SetMargins(0,0,0,0);
	  InfoLabel2->SetWrapLength(-1);
	  this->AddFrame(InfoLabel2, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(10),UIS(2),UIS(2),UIS(2)));
	  
	  //hit-pattern plot
	  gStyle = new TStyle();
	  gStyle->SetOptStat(0);

	  gStyle->SetPalette(1.);

	  const Int_t NRGBs = 5;
	  const Int_t NCont = 255;

	  Double_t stops[NRGBs] = { 0.00, 0.34, 0.61, 0.84, 1.00 };
	  Double_t red[NRGBs]   = { 0.00, 0.00, 0.87, 1.00, 0.51 };
	  Double_t green[NRGBs] = { 0.00, 0.81, 1.00, 0.20, 0.00 };
	  Double_t blue[NRGBs]  = { 0.51, 1.00, 0.12, 0.00, 0.00 };
	  TColor::CreateGradientColorTable(NRGBs, stops, red, green, blue, NCont);
	  gStyle->SetNumberContours(NCont);

	  Plot_HitPat_embcanvas = new TRootEmbeddedCanvas("HitPattern",this, UIS(200),UIS(300)); 
	  AddFrame(Plot_HitPat_embcanvas, new TGLayoutHints(kLHintsExpandX|kLHintsFillX|kLHintsBottom,0,0,0,0));
    
	      Plot_HitPat_canvas = Plot_HitPat_embcanvas->GetCanvas();
	      Plot_HitPat_canvas->SetBorderMode(0);
	    
	  HitPatHist=NULL;
	 
	 
	 
         remove_recoil_listbox->Select(mReader->GetRecoilCondInfo()->size()-1);
	 DetSelect(mReader->GetRecoilCondInfo()->size()-1);
                   
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

ManageRecoilDetFrame::~ManageRecoilDetFrame(){
    SetCleanup(kDeepCleanup);
    Cleanup();
    if(HitPatHist) delete HitPatHist;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....
   
void ManageRecoilDetFrame::DetSelect(Int_t id){
  if(id<0 || id>=int(mReader->GetRecoilCondInfo()->size())){
    InfoLabel->SetText("No Detector selected");
    InfoLabel2->SetText("  ");
    return;
  }
  
  vector<vector<Double_t> >::iterator i=mReader->GetRecoilCondInfo()->begin()+id;
  char tmp[1000];
  
  if((*i)[0]==1){   //circular detector
	if((*i)[1]==1){	//detector for beam-like ions
	    InfoLabel->SetText("CIRCULAR detector for BEAM-like ions:");
	    sprintf(tmp, "Polar angle from %.1f to %.1fdeg\nAzimuth angle from %.1f to %.1fdeg\nDistance to target %.1fmm\nLateral Position: (%.1fmm|%.1fmm)", (*i)[2], (*i)[3], (*i)[4], (*i)[5], (*i)[6], (*i)[7], (*i)[8]);
	}else{	//detector for target-like ions
	    InfoLabel->SetText("CIRCULAR detector for TARGET-like ions:");
	    sprintf(tmp, "Polar angle from %.1f to %.1fdeg\nAzimuth angle from %.1f to %.1fdeg\nDistance to target %.1fmm\nLateral Position: (%.1fmm|%.1fmm)", (*i)[2], (*i)[3], (*i)[4], (*i)[5], (*i)[6], (*i)[7], (*i)[8]);
	}
	if((*(mReader->GetRecoilHitPatHists()))[id]){	//hit pattern assigned
	    if((*(mReader->GetRecoilHitPatUseWhichAxis()))[id]==1){ //use both axes
	      sprintf(tmp, "%s\nRecoil Hit-Pattern assigned, using theta and phi", tmp);
	    }else if((*(mReader->GetRecoilHitPatUseWhichAxis()))[id]==2){ //use phi only
	      sprintf(tmp, "%s\nRecoil Hit-Pattern assigned, using phi only", tmp);
	    }else if((*(mReader->GetRecoilHitPatUseWhichAxis()))[id]==3){ //use theta only
	      sprintf(tmp, "%s\nRecoil Hit-Pattern assigned, using theta only", tmp);
	    }
	}else{	// no hit pattern assigned
	    sprintf(tmp, "%s\nNo Recoil Hit-Pattern assigned", tmp);
	}
  }else{
       if((*i)[1]==1){	//detector for beam-like ions
	    InfoLabel->SetText("RECTANGULAR detector for BEAM-like ions:");
	    sprintf(tmp, "Size in X-Direction: from %.1fmm to %.1fmm:\nSize in Y-Direction: from %.1fmm to %.1fmm\nDistance to target: %.1fmm\nOrientation: theta=%.1fdeg, phi=%.1fdeg\nRotation %.1fdeg",(*i)[2],(*i)[4],(*i)[3],(*i)[5],(*i)[9],(*i)[6],(*i)[7],(*i)[8]);
       }else{	//detector for target-like ions
	    InfoLabel->SetText("RECTANGULAR detector for TARGET-like ions:");
	    sprintf(tmp, "Size in X-Direction: from %.1fmm to %.1fmm:\nSize in Y-Direction: from %.1fmm to %.1fmm\nDistance to target: %.1fmm\nOrientation: theta=%.1fdeg, phi=%.1fdeg\nRotation %.1fdeg",(*i)[2],(*i)[4],(*i)[3],(*i)[5],(*i)[9],(*i)[6],(*i)[7],(*i)[8]);
	}
	if((*(mReader->GetRecoilHitPatHists()))[id]){	//hit pattern assigned
	    if((*(mReader->GetRecoilHitPatUseWhichAxis()))[id]==1){ //use both axes
	      sprintf(tmp, "%s\nRecoil Hit-Pattern assigned, using x and y", tmp);
	    }else if((*(mReader->GetRecoilHitPatUseWhichAxis()))[id]==2){ //use x only
	      sprintf(tmp, "%s\nRecoil Hit-Pattern assigned, using x only", tmp);
	    }else if((*(mReader->GetRecoilHitPatUseWhichAxis()))[id]==3){ //use y only
	      sprintf(tmp, "%s\nRecoil Hit-Pattern assigned, using y only", tmp);
	    }
	}else{	// no hit pattern assigned
	    sprintf(tmp, "%s\nNo Recoil Hit-Pattern assigned", tmp);
	}
  }
  
  InfoLabel2->SetText(tmp);
  
  //plot HitPattern, if any
  if((*(mReader->GetRecoilHitPatHists()))[id]){
    Plot_HitPat_canvas->cd();
    (*(mReader->GetRecoilHitPatHists()))[id]->Draw("COLZ");
  }else{	//No Hit Pattern for this detector
    Plot_HitPat_canvas->Clear();
  }
  
  Plot_HitPat_canvas->Modified();
  Plot_HitPat_canvas->Update();
  
  Layout();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....
   
void ManageRecoilDetFrame::DeleteRecoilCond(){
    
    int sel=remove_recoil_listbox->GetSelected();
    if(sel==-1) return;     //nothing selected
    
    mReader->GetRecoilCondInfo()->erase(mReader->GetRecoilCondInfo()->begin()+sel);
    
    //are there entries in the recoil gata ion trace vector?
    if(mReader->GetRecoilGatedData()->size()>0){
	mReader->GetRecoilGatedData()->erase(mReader->GetRecoilGatedData()->begin()+sel); 
    }
    //are there entries in the vector with parameters of the selected ions?
    if(mReader->GetAcceptedTraces()->size()>0){
	mReader->GetAcceptedTraces()->erase(mReader->GetAcceptedTraces()->begin()+sel); 
    }
    //are there entries in the vector with hit-patterns?
    if(mReader->GetRecoilHitPatHists()->size()>0){
	if((*(mReader->GetRecoilHitPatHists()))[sel]) delete (*(mReader->GetRecoilHitPatHists()))[sel];
	mReader->GetRecoilHitPatHists()->erase(mReader->GetRecoilHitPatHists()->begin()+sel); 
    }
    //remove entry for which axis of the Hit-Pattern to norm to (also exists if there is no Hit-Pattern assigend)
    mReader->GetRecoilHitPatUseWhichAxis()->erase(mReader->GetRecoilHitPatUseWhichAxis()->begin()+sel); 
    
    if(!(mReader->NeedNewProjections())){
        
      new ShowMessage(gClient->GetRoot(), this, (char*) "Projection of Ion Traces will have to be updated.");
	mReader->SetNeedNewProjections();
    }
    
    //fill the combo box again to keep the numbering
    remove_recoil_listbox->RemoveAll();
    int k=0;
    for(vector<vector<Double_t> >::iterator i=mReader->GetRecoilCondInfo()->begin() ; i<mReader->GetRecoilCondInfo()->end(); i++){
          char tmp[100];
          if((*i)[0]==1){   //circular detector
	        sprintf(tmp, "Detector %i: CIRCULAR", k+1);
          }else{
                sprintf(tmp, "Detector %i: RECTANGULAR", k+1);
          }
          
          remove_recoil_listbox->AddEntry(tmp, k);
          k++;
    }
    remove_recoil_listbox->Select(k-1);
    DetSelect(k-1);
            
    MapSubwindows();    
    Layout();
    MapWindow();  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void ManageRecoilDetFrame::AssignHitPat(){
    //remove old hit-pattern
    RemoveHitPat();
    
    int sel=remove_recoil_listbox->GetSelected();
    if(sel==-1) return;     //nothing selected

    //open file dialog
    const char *filetypes[] = { "ROOT files",    "*.root",
			      "All files",     "*",
			      0,               0 };
    string fname;
    TGFileInfo fi;
    fi.fFileTypes = filetypes;
    fi.fIniDir    = StrDup(sHandler->GetCWD());
    new TGFileDialog(fClient->GetRoot(), this, kFDOpen, &fi);
    
    if(fi.fFilename){
      fname = string(fi.fFilename);
    }else return;

    TFile* f_file = new TFile(const_cast<char*>(fname.c_str()));
  
    //check wether file is there
    if(!(f_file->IsOpen())) return;
    
    vector<TH1*> TH1List;
    vector<TH2*> TH2List;
    
    //ask which histrograms to load
    new ROOTselectWindow(0,this, &TH1List, &TH2List, f_file);
    
    if(!TH2List.size()){
      new ShowMessage(0,0,const_cast<char*>("Please select a TH2 histogram!"));
      return;
    }
    
    if((*(mReader->GetRecoilHitPatHists()))[sel]) delete (*(mReader->GetRecoilHitPatHists()))[sel];
    TH2* newHist = (TH2*) TH2List[0]->Clone();	//copy constructor
    
    f_file->Close();
    
    //ask for file syntax
    Int_t C1_choice;
    Int_t C2_choice;
    Int_t UseWhich=1;
    
    bool circular=(*(mReader->GetRecoilCondInfo()))[sel][0]==1;
    
    if(circular){	//ciricular detector
      C1_choice=3;	//phi
      C2_choice=4;	//theta
    }else{	//rectangular detector
      C1_choice=1;	//X
      C2_choice=2;	//Y
    }
    
    new HitPatDefWindow(fClient->GetRoot(), this, &C1_choice, &C2_choice, &UseWhich, circular);
      
    if((C1_choice<3 &&  C2_choice>2) || (C1_choice>2&&  C2_choice<3) //X and Theta or simliar
      || C1_choice<1 || C2_choice <1){
      new ShowMessage(gClient->GetRoot(), this, (char*) "Invalid Selection!");
      return;
    }
    
    if(circular){
      if(C1_choice==4){	//x-axis is theta, but I want it to be phi
	(*(mReader->GetRecoilHitPatHists()))[sel] = HistoHandler::getInstance()->Transpose((TH2F*) newHist);
	delete newHist;
      }else (*(mReader->GetRecoilHitPatHists()))[sel] = newHist;
      (*(mReader->GetRecoilHitPatHists()))[sel]->GetXaxis()->SetTitle("Phi");
      (*(mReader->GetRecoilHitPatHists()))[sel]->GetYaxis()->SetTitle("Theta");
    }else{
      if(C1_choice==2){ //x-axis is y, but I want it to be x
	(*(mReader->GetRecoilHitPatHists()))[sel] = HistoHandler::getInstance()->Transpose((TH2F*) newHist);
	delete newHist;
      }else (*(mReader->GetRecoilHitPatHists()))[sel] = newHist;
      (*(mReader->GetRecoilHitPatHists()))[sel]->GetXaxis()->SetTitle("X");
      (*(mReader->GetRecoilHitPatHists()))[sel]->GetYaxis()->SetTitle("Y");
    }
    
    DetSelect(sel);
    
    //apply condition
    mReader->ApplyRecoilHitPattern(sel, UseWhich, true);
    
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void ManageRecoilDetFrame::RemoveHitPat(){
    int sel=remove_recoil_listbox->GetSelected();
    if(sel==-1) return;     //nothing selected
    
    //do nothing if there is not Hit-Pattern for this detector
    if((*(mReader->GetRecoilHitPatHists()))[sel] == NULL){
      return;
    }
    
    delete (*(mReader->GetRecoilHitPatHists()))[sel];
    (*(mReader->GetRecoilHitPatHists()))[sel] = NULL;
    
    DetSelect(sel);
    
    //remove vector of accepted trace indices for this detector
    mReader->GetRecoilGatedData()->erase(mReader->GetRecoilGatedData()->begin() + sel);
    
    //remove vector of accepted traces for this detector
    mReader->GetAcceptedTraces()->erase(mReader->GetAcceptedTraces()->begin()+sel); 
      
    //apply condition (detector geometry) for this particle detector
    //it will be put at the back of the vector of accepted traces
    if((*(mReader->GetRecoilCondInfo()))[sel][0]==1){   //circular detector
      mReader->ApplyPartCircCond(&(*(mReader->GetRecoilCondInfo()))[sel], false);
    }else if((*(mReader->GetRecoilCondInfo()))[sel][0]==2){   //rectangular detector
      mReader->ApplyPartRectCond(&(*(mReader->GetRecoilCondInfo()))[sel], false);
    }
    
    //move entry in vector of accepted trace infos to the correct position
    (*(mReader->GetRecoilGatedData()))[sel].swap(mReader->GetRecoilGatedData()->back());
    //move entry in vector of accepted traces to the correct position
    (*(mReader->GetAcceptedTraces()))[sel].swap(mReader->GetAcceptedTraces()->back());
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void ManageRecoilDetFrame::InitFriends(){
  mReader=MatrixReader::getInstance();
  sHandler = SessionHandler::getInstance();
  
  //pointer to SessionHandler's SessionInfo
  sInfo = sHandler->GetSInfoPointer();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....



//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

///......oooOO0OOooo..........oooOO0OOooo..........oooOO0OOooo..........oooOO0OOooo....
///......oooOO0OOooo.ASCII definition Window class.oooOO0OOooo..........oooOO0OOooo....
///......oooOO0OOooo..........oooOO0OOooo..........oooOO0OOooo..........oooOO0OOooo....

HitPatDefWindow::HitPatDefWindow(const TGWindow *p, const TGWindow *main, Int_t* C1, Int_t* C2, Int_t* UW, bool circular) : TGTransientFrame(p,main,UIS(400),UIS(230), kFixedSize){
   
   C1choice=C1;
   C2choice=C2;
   UseWhich=UW;
          
         TGVerticalFrame* HitPatDef_vf = new TGVerticalFrame(this);
         AddFrame(HitPatDef_vf, new TGLayoutHints(kLHintsCenterX|kLHintsCenterY,UIS(5),UIS(5),UIS(5),UIS(5)));
	 
		TGLabel* InfoLabel = new TGLabel(HitPatDef_vf, "Please define the axes of the selected HitPattern.\nBoth cartesian and cylindrical coordinates assume that the detector\nis oriented parallel to the x-y planeand the z-axis punches\nthrough the geometric center of the detector");
		HitPatDef_vf->AddFrame(InfoLabel, new TGLayoutHints(kLHintsCenterY|kLHintsCenterX,0,0,0,0));
		 
		TGHorizontalFrame* HitPatDef_hf2 = new TGHorizontalFrame(HitPatDef_vf);
		HitPatDef_vf->AddFrame(HitPatDef_hf2, new TGLayoutHints(kLHintsCenterX|kLHintsTop,0,0,UIS(10),0));
						
			TGLabel* HitPatDef_TextLabel2 = new TGLabel(HitPatDef_hf2, "X-Axis contains: ");
		        HitPatDef_hf2->AddFrame(HitPatDef_TextLabel2, new TGLayoutHints(kLHintsCenterY|kLHintsCenterX,0,0,0,0));
				
			C1Combo = new TGComboBox(HitPatDef_hf2,-1);
			  C1Combo->Resize(UIS(80),UIS(22));
			  C1Combo->AddEntry(" --- ", 0);
			  if(circular){
			    C1Combo->AddEntry("Phi", 3);
			    C1Combo->AddEntry("Theta", 4);
			  }else{
			    C1Combo->AddEntry("X", 1);
			    C1Combo->AddEntry("Y", 2);
			  }
			  if(*C1>=0 && *C1<=4) C1Combo->Select(*C1);
			  else C1Combo->Select(0);
			HitPatDef_hf2->AddFrame(C1Combo, new TGLayoutHints(kLHintsLeft |kLHintsTop,0,0,UIS(5),0));
				           
			
		TGHorizontalFrame* HitPatDef_hf3 = new TGHorizontalFrame(HitPatDef_vf);
		HitPatDef_vf->AddFrame(HitPatDef_hf3, new TGLayoutHints(kLHintsCenterX|kLHintsTop,0,0,UIS(10),0));
						
			TGLabel* HitPatDef_TextLabel3 = new TGLabel(HitPatDef_hf3, "Y-Axis contains: ");
		        HitPatDef_hf3->AddFrame(HitPatDef_TextLabel3, new TGLayoutHints(kLHintsCenterY|kLHintsCenterX,0,0,0,0));
				
			C2Combo = new TGComboBox(HitPatDef_hf3,-1);
			  C2Combo->Resize(UIS(80),UIS(22));
			  C2Combo->AddEntry(" --- ", 0);
			  if(circular){
			    C2Combo->AddEntry("Phi", 3);
			    C2Combo->AddEntry("Theta", 4);
			  }else{
			    C2Combo->AddEntry("X", 1);
			    C2Combo->AddEntry("Y", 2);
			  }
			  if(*C2>=0 && *C2<=4) C2Combo->Select(*C2);
			  else C2Combo->Select(0);
			HitPatDef_hf3->AddFrame(C2Combo, new TGLayoutHints(kLHintsLeft |kLHintsTop,0,0,UIS(5),0));
			
		TGHorizontalFrame* HitPatDef_hf4 = new TGHorizontalFrame(HitPatDef_vf);
		HitPatDef_vf->AddFrame(HitPatDef_hf4, new TGLayoutHints(kLHintsCenterX|kLHintsTop,0,0,UIS(10),0));
		
			char txt[256];
			if(circular) sprintf(txt, "Use theta and phi  ");
			else sprintf(txt, "Use x and y  ");
			
			ApplyToWhichButton1 = new TGRadioButton(HitPatDef_hf4,txt);
			if(*UseWhich==1){
			  ApplyToWhichButton1->SetState(kButtonDown);
			}else{
			  ApplyToWhichButton1->SetState(kButtonUp);
			}
			ApplyToWhichButton1->Connect("Clicked()","HitPatDefWindow",this,"ToggleUseWhich(=1)");
			HitPatDef_hf4->AddFrame(ApplyToWhichButton1, new TGLayoutHints(kLHintsCenterX | kLHintsTop,0,0,UIS(5),0));

			if(circular) sprintf(txt, "Use phi only  ");
			else sprintf(txt, "Use x only  ");
			ApplyToWhichButton2 = new TGRadioButton(HitPatDef_hf4,txt);
			if(*UseWhich==2){
			  ApplyToWhichButton2->SetState(kButtonDown);
			}else{
			  ApplyToWhichButton2->SetState(kButtonUp);
			}
			ApplyToWhichButton2->Connect("Clicked()","HitPatDefWindow",this,"ToggleUseWhich(=2)");
			HitPatDef_hf4->AddFrame(ApplyToWhichButton2, new TGLayoutHints(kLHintsCenterX | kLHintsTop,0,0,UIS(5),0));       

			if(circular) sprintf(txt, "Use theta only");
			else sprintf(txt, "Use y only");
			ApplyToWhichButton3 = new TGRadioButton(HitPatDef_hf4,txt);
			if(*UseWhich==3){
			  ApplyToWhichButton3->SetState(kButtonDown);
			}else{
			  ApplyToWhichButton3->SetState(kButtonUp);
			}
			ApplyToWhichButton3->Connect("Clicked()","HitPatDefWindow",this,"ToggleUseWhich(=3)");
			HitPatDef_hf4->AddFrame(ApplyToWhichButton3, new TGLayoutHints(kLHintsCenterX | kLHintsTop,0,0,UIS(5),0));        
		        
		TGHorizontalFrame* HitPatDef_hf6 = new TGHorizontalFrame(HitPatDef_vf, UIS(180), UIS(20), kFixedWidth);
		HitPatDef_vf->AddFrame(HitPatDef_hf6, new TGLayoutHints(kLHintsCenterX|kLHintsTop,0,0,UIS(10),0));
				        
		        TGTextButton* HitPatDef_apply = new TGTextButton(HitPatDef_hf6, "OK");
		        HitPatDef_hf6->AddFrame(HitPatDef_apply, new TGLayoutHints(kLHintsCenterX|kLHintsFillX,UIS(3),UIS(3),UIS(5),UIS(5)));
		        HitPatDef_apply->Connect("Clicked()","HitPatDefWindow",this, "ReadCombos()");
		        HitPatDef_apply->Resize(UIS(200), HitPatDef_apply->GetDefaultHeight());
		        
		        TGTextButton* HitPatDef_cancel = new TGTextButton(HitPatDef_hf6, "Cancel");
		        HitPatDef_hf6->AddFrame(HitPatDef_cancel, new TGLayoutHints(kLHintsCenterX|kLHintsFillX,UIS(3),UIS(3),UIS(5),UIS(5)));
		        HitPatDef_cancel->Connect("Clicked()","HitPatDefWindow",this,"Cancel()");
		        HitPatDef_cancel->Resize(UIS(200), HitPatDef_cancel->GetDefaultHeight());
			
     // Resize(HitPatDef_TextLabel->GetWidth()+50, HitPatDef_TextLabel->GetHeight()+60);
      
      // position relative to the parent's window
      CenterOnParent();
      
      SetWindowName("Define HitPattern Axes");
      Layout();
      MapSubwindows();
      MapWindow();
      gClient->WaitForUnmap(this);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void HitPatDefWindow::ReadCombos(){
  
  *C1choice=C1Combo->GetSelected();
  *C2choice=C2Combo->GetSelected();
  
  
  CloseWindow();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void HitPatDefWindow::Cancel(){
 
  *C1choice=-1;
  *C2choice=-1;
  
  CloseWindow();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void HitPatDefWindow::ToggleUseWhich(int i){
  if(i==1){
    ApplyToWhichButton1->SetState(kButtonDown);
    ApplyToWhichButton2->SetState(kButtonUp);
    ApplyToWhichButton3->SetState(kButtonUp);
    *UseWhich=1;
  }else if(i==2){
    ApplyToWhichButton1->SetState(kButtonUp);
    ApplyToWhichButton2->SetState(kButtonDown);
    ApplyToWhichButton3->SetState(kButtonUp);
    *UseWhich=2;
  }else if(i==3){
    ApplyToWhichButton1->SetState(kButtonUp);
    ApplyToWhichButton2->SetState(kButtonUp);
    ApplyToWhichButton3->SetState(kButtonDown);
    *UseWhich=3;
  }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

HitPatDefWindow::~HitPatDefWindow(){
    SetCleanup(kDeepCleanup);
    Cleanup();
}