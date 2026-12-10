/// ****************************************************************
/// ** FILE: GUIplotVarious.cxx
/// ** provides GUIs for various plots
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#include "GUIplotVarious.h"
#include "uiscale.h"

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

Plot3DFrame::Plot3DFrame(TGCompositeFrame* cont) : TGVerticalFrame(cont){  
  fManager3D = FitManager3D::getInstance();
  mReader = MatrixReader::getInstance();
  sHandler = SessionHandler::getInstance();
  
  gStyle = new TStyle();
  gStyle->SetPalette(1.);
  
  const Int_t NRGBs = 5;
  const Int_t NCont = 255;

  Double_t stops[NRGBs] = { 0.00, 0.34, 0.61, 0.84, 1.00 };
  Double_t red[NRGBs]   = { 0.00, 0.00, 0.87, 1.00, 0.51 };
  Double_t green[NRGBs] = { 0.00, 0.81, 1.00, 0.20, 0.00 };
  Double_t blue[NRGBs]  = { 0.51, 1.00, 0.12, 0.00, 0.00 };
  TColor::CreateGradientColorTable(NRGBs, stops, red, green, blue, NCont);
  gStyle->SetNumberContours(NCont);
   
  cont->AddFrame(this, new TGLayoutHints(kLHintsExpandX | kLHintsExpandY | kLHintsFillY | kLHintsFillX, 0,0,0,0)); 
          
        P3D_embcanvas = new TRootEmbeddedCanvas("3D-Plot",this, UIS(200),UIS(400)); 
        AddFrame(P3D_embcanvas, new TGLayoutHints(kLHintsExpandX|kLHintsFillX|kLHintsExpandY|kLHintsTop,0,0,0,0));
   
        P3D_canvas = P3D_embcanvas->GetCanvas();
        P3D_canvas->SetBorderMode(0);
        P3D_canvas->cd();
	
	if((mReader->NeedNewProjections())){
              bool dec;      
              new ShowYesNo(gClient->GetRoot(), this, (char*) "Stoppping Matrix Projections need an update.\nProject now?", dec);
              if(dec){       
		mReader->DoAllProjections();
	      }
	}
	
	choose_histo_hf = new TGHorizontalFrame(this,UIS(200),UIS(25),kHorizontalFrame | kFixedHeight);
	 
   			FitButton = new TGRadioButton(choose_histo_hf,"Fit");
   			FitButton->SetState(kButtonDown);
			FitButton->Connect("Clicked()","Plot3DFrame",this,"SelectHisto(=1)");
   			choose_histo_hf->AddFrame(FitButton, new TGLayoutHints(kLHintsCenterX | kLHintsTop,0,0,0,0));
   				
   			DataButton = new TGRadioButton(choose_histo_hf,"Data");
			DataButton->Connect("Clicked()","Plot3DFrame",this,"SelectHisto(=2)");
   			choose_histo_hf->AddFrame(DataButton, new TGLayoutHints(kLHintsCenterX | kLHintsTop,0,0,0,0));
   			
   			ResidualButton = new TGRadioButton(choose_histo_hf,"Residuals");
			ResidualButton->Connect("Clicked()","Plot3DFrame",this,"SelectHisto(=3)");
   			choose_histo_hf->AddFrame(ResidualButton, new TGLayoutHints(kLHintsCenterX | kLHintsTop,0,0,0,0));
          
 	AddFrame(choose_histo_hf, new TGLayoutHints(kLHintsBottom | kLHintsCenterX,0,0,0,0));
	
        fit_hist=fManager3D->GetFitHisto(true);
	data_hist=fManager3D->GetData();
	residual_hist=fManager3D->GetFitResidualHisto(false);
	
	fit_hist->SetStats(0);
	data_hist->SetStats(0);
	residual_hist->SetStats(0);
  
	lastSpec=fit_hist;
	
        fit_hist->Draw("colz");
                
  MapSubwindows();    
  Layout();
  MapWindow();
}
//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void Plot3DFrame::SelectHisto(Int_t sel){
  
  gStyle = new TStyle();
  gStyle->SetPalette(1.);
  
  const Int_t NRGBs = 5;
  const Int_t NCont = 255;

  Double_t stops[NRGBs] = { 0.00, 0.34, 0.61, 0.84, 1.00 };
  Double_t red[NRGBs]   = { 0.00, 0.00, 0.87, 1.00, 0.51 };
  Double_t green[NRGBs] = { 0.00, 0.81, 1.00, 0.20, 0.00 };
  Double_t blue[NRGBs]  = { 0.51, 1.00, 0.12, 0.00, 0.00 };
  TColor::CreateGradientColorTable(NRGBs, stops, red, green, blue, NCont);
  gStyle->SetNumberContours(NCont);
  
  
  P3D_canvas->cd();
  if(sel==1){
    FitButton->SetState(kButtonDown);
    DataButton->SetState(kButtonUp);
    ResidualButton->SetState(kButtonUp);
    if(fit_hist){
      fit_hist->GetXaxis()->SetRange(lastSpec->GetXaxis()->GetFirst(), lastSpec->GetXaxis()->GetLast());
      fit_hist->GetYaxis()->SetRange(lastSpec->GetYaxis()->GetFirst(), lastSpec->GetYaxis()->GetLast());
      fit_hist->Draw("colz");
      lastSpec=fit_hist;
    }
//     Plot_layer_canvas->SetLogz(0);
    
  }else if (sel==2){
    FitButton->SetState(kButtonUp);
    DataButton->SetState(kButtonDown);
    ResidualButton->SetState(kButtonUp);
    if(data_hist){
      data_hist->GetXaxis()->SetRange(lastSpec->GetXaxis()->GetFirst(), lastSpec->GetXaxis()->GetLast());
      data_hist->GetYaxis()->SetRange(lastSpec->GetYaxis()->GetFirst(), lastSpec->GetYaxis()->GetLast());
      data_hist->Draw("colz");
      lastSpec=data_hist;
    }
//     Plot_layer_canvas->SetLogz(1);
  }else if(sel==3){
    FitButton->SetState(kButtonUp);
    DataButton->SetState(kButtonUp);
    ResidualButton->SetState(kButtonDown);
    if(residual_hist){
      residual_hist->GetXaxis()->SetRange(lastSpec->GetXaxis()->GetFirst(), lastSpec->GetXaxis()->GetLast());
      residual_hist->GetYaxis()->SetRange(lastSpec->GetYaxis()->GetFirst(), lastSpec->GetYaxis()->GetLast());
      residual_hist->Draw("colz");
      lastSpec=residual_hist;
    }
//     Plot_layer_canvas->SetLogz(1);
  }
  
  P3D_canvas->Modified();
  P3D_canvas->Update();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

Plot3DFrame::~Plot3DFrame(){
    SetCleanup(kDeepCleanup);
    Cleanup();
    delete gStyle;
    if(fit_hist) delete fit_hist;
    if(data_hist) delete data_hist;
    if(residual_hist) delete residual_hist;
}

///....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....
///....oooOO0OOooo...... Plot Phi-Distribution ......oooOO0OOooo....
///....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....


//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

PlotDEDXFrame::PlotDEDXFrame(TGCompositeFrame* cont) : TGVerticalFrame(cont){ 
  mReader = MatrixReader::getInstance();    
  sHandler = SessionHandler::getInstance();
  sInfo = sHandler->GetSInfoPointer();
  
  StopFile=NULL;
  
  bool haveHistos=false;
  vector<string> NamesVec;
  
  const string ElSymbol[111] = 
  {
    "xx", "H","He","Li","Be","B","C","N","O","F","Ne",
    "Na","Mg","Al","Si","P","S","Cl","Ar","K","Ca",
    "Sc","Ti","V","Cr","Mn","Fe","Co","Ni","Cu","Zn",
    "Ga","Ge","As","Se","Br","Kr","Rb","Sr","Y","Zr",
    "Nb","Mo","Tc","Ru","Rh","Pd","Ag","Cd","In","Sn",
    "Sb","Te","I","Xe","Cs","Ba","La","Ce","Pr","Nd",
    "Pm","Sm","Eu","Gd","Tb","Dy","Ho","Er","Tm","Yb",
    "Lu","Hf","Ta"," W","Re","Os","Ir","Pt","Au","Hg",
    "Tl","Pb","Bi","Po","At","Rn","Fr","Ra","Ac","Th",
    "Pa","U","Np","Pu","Am","Cm","Bk","Cf","Es","Fm",
    "Md","No","Lr","Rf","Db","Sg","Bh","Hs","Mt","UN"
  };
    
  if(!((*sInfo).stop_file) || string((*sInfo).stop_file)=="---"){	// no stopping file set
	haveHistos=false;
  }else{
	StopFile = new TFile((*sInfo).stop_file, "READ");
	TDirectory *dedx_dir = StopFile->GetDirectory("Stopping Powers/");
	
	if(dedx_dir){
	      TList* keyList = dedx_dir->GetListOfKeys();
	      TIter nextInDir(keyList);
	      TObject *object;
	      TH1F* aHist;
	      string name, nameSub, Astr, Zstr;
		
	      while ((object = nextInDir())) {
		if(((TKey*) object)->ReadObj()->InheritsFrom(TH1::Class())){
		  aHist = (TH1F*) ((TKey*) object)->ReadObj();
		  aHist->SetStats(0);
		  name = aHist->GetName();
		  nameSub = name.substr(0, 8);
		   aHist->SetTitle("");
		   
		  if(nameSub == "dEdx_El_"){ //histo with electronic stopping power
		    aHist->SetLineColor(1);
		    aHist->SetLineWidth(2);
		    aHist->SetLineStyle(1);
		    
	      
		    aHist->GetXaxis()->SetTitle("Projectile kinetic energy [MeV]");
		    aHist->GetYaxis()->SetTitle("dE/dx [MeV/(mg/cm2)] (black: electr., red: nuclear)");
		    
		    
		    elHistVec.push_back(aHist);
		  }else{
		    aHist->SetLineColor(2);
		    aHist->SetLineWidth(2);
		    aHist->SetLineStyle(2);
		    nucHistVec.push_back(aHist);
		  }
		}
	      }
	      
	      string histName;
	      string EntryText;
	      
	      for(unsigned int i=0; i< elHistVec.size(); i++){
		histName=elHistVec[i]->GetName();
		
		//find projectile Z
		size_t found = histName.find("_Z_");
		string Zstring=histName.substr(found+3, 3);
		
		found = Zstring.find("_");
		if (found!=std::string::npos){        //found the line with the conversion
		  Zstring = Zstring.substr(0, found);
		}
		
		//find projectile A
		found = histName.find("_A_");
		string Astring=histName.substr(found+3, 3);
		
		found = Astring.find("_");
		if (found!=std::string::npos){        //found the line with the conversion
		  Astring = Astring.substr(0, found);
		}
		
		//find material name
		found = histName.find("_in_");
		string MatString=histName.substr(found+4, histName.length()-found-4);
		
		EntryText = "Stopping of ";
		EntryText.append(Astring);
		EntryText.append(ElSymbol[atoi(const_cast<char*>(Zstring.c_str()))]);
		EntryText.append(" in ");
		EntryText.append(MatString);
		
		NamesVec.push_back(EntryText);
	      }
	      
	      haveHistos=true;
	}else{
	  haveHistos=false;
	}
  }
     
  cont->AddFrame(this, new TGLayoutHints(kLHintsExpandX | kLHintsExpandY | kLHintsFillY | kLHintsFillX, 0,0,0,0)); 
          
  
  if(haveHistos){  
  
        Pphi_embcanvas = new TRootEmbeddedCanvas("StoppingPower-Plot",this, UIS(200),UIS(400)); 
        AddFrame(Pphi_embcanvas, new TGLayoutHints(kLHintsExpandX|kLHintsFillX|kLHintsExpandY|kLHintsTop,0,0,0,0));
	
	gStyle = new TStyle();
	gStyle->SetOptStat("0");
   
        PdEdx_canvas = Pphi_embcanvas->GetCanvas();
        PdEdx_canvas->SetBorderMode(0);
        PdEdx_canvas->cd();
	
	
	// horizontal frame
        TGHorizontalFrame* Plot_DEDX_hf = new TGHorizontalFrame(this,kHorizontalFrame);
                   
                                
                 // combo box
                 Plot_DEDX_Combo = new TGComboBox(Plot_DEDX_hf,-1,kHorizontalFrame | kSunkenFrame | kDoubleBorder | kOwnBackground);
                 Plot_DEDX_Combo->Resize(UIS(350),UIS(22));
                 for (int i = 0; i < int(NamesVec.size()); i++) {
                    Plot_DEDX_Combo->AddEntry(const_cast<char*>(NamesVec[i].c_str()), i);
                 }         
                 Plot_DEDX_Combo->Select(0);
                 Plot_DEDX_Combo->Connect("Selected(Int_t)", "PlotDEDXFrame", this, "PlotDEDX(Int_t)");
                 Plot_DEDX_hf->AddFrame(Plot_DEDX_Combo, new TGLayoutHints(kLHintsCenterX | kLHintsTop,UIS(4),UIS(4),UIS(1),0));
                 
 
           AddFrame(Plot_DEDX_hf, new TGLayoutHints(kLHintsCenterX,UIS(2),UIS(2),UIS(2),UIS(5)));
	    
	    
	PlotDEDX(0);
  }else{
	TGLabel* NotAvailLabel = new TGLabel(this, "Stopping-Powers not available.");
	AddFrame(NotAvailLabel, new TGLayoutHints(kLHintsCenterX | kLHintsCenterY,0,0,0,0));
  }
                
  MapSubwindows();    
  Layout();
  MapWindow();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void PlotDEDXFrame::PlotDEDX(Int_t i){
  
  PdEdx_canvas->cd();
  
  gStyle->SetOptStat("0");
  elHistVec[i]->Draw("L");
  nucHistVec[i]->Draw("Lsame");
  
  PdEdx_canvas->Modified();
  PdEdx_canvas->Update();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

PlotDEDXFrame::~PlotDEDXFrame(){
  if(StopFile) StopFile->Close();
  
    SetCleanup(kDeepCleanup);
    Cleanup();
}

///....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....
///....oooOO0OOooo...... Plot Velocity / Shift Projection ......oooOO0OOooo....
///....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....


PlotProjFrame::PlotProjFrame(TGCompositeFrame* cont) : TGVerticalFrame(cont){  
  
  fManager3D = FitManager3D::getInstance();
  mReader = MatrixReader::getInstance();
  sHandler = SessionHandler::getInstance();
  sInfo = sHandler->GetSInfoPointer();
  
  X1=0;
  Y1=0;
  
  if((mReader->NeedNewProjections())){
        bool dec;      
        new ShowYesNo(gClient->GetRoot(), this, (char*) "Stoppping Matrix Projections need an update.\nProject now?", dec);
        if(dec){       
	  mReader->DoAllProjections();
	}
  }
   
  cont->AddFrame(this, new TGLayoutHints(kLHintsExpandX | kLHintsExpandY | kLHintsFillY | kLHintsFillX, 0,0,0,0)); 

  
  gStyle = new TStyle();
  gStyle->SetPalette(1.);
  
  const Int_t NRGBs = 5;
  const Int_t NCont = 255;

  Double_t stops[NRGBs] = { 0.00, 0.34, 0.61, 0.84, 1.00 };
  Double_t red[NRGBs]   = { 0.00, 0.00, 0.87, 1.00, 0.51 };
  Double_t green[NRGBs] = { 0.00, 0.81, 1.00, 0.20, 0.00 };
  Double_t blue[NRGBs]  = { 0.51, 1.00, 0.12, 0.00, 0.00 };
  TColor::CreateGradientColorTable(NRGBs, stops, red, green, blue, NCont);
  gStyle->SetNumberContours(NCont);
  
  if((*sInfo).stop_file && string((*sInfo).stop_file)!="---"){	// stopping file set    
      
        Plot_ShiftProj_embcanvas = new TRootEmbeddedCanvas("Data-Plot",this, UIS(200),UIS(400)); 
        AddFrame(Plot_ShiftProj_embcanvas, new TGLayoutHints(kLHintsExpandX|kLHintsFillX|kLHintsExpandY|kLHintsTop,0,0,0,UIS(5)));
        
        Plot_ShiftProj_canvas = Plot_ShiftProj_embcanvas->GetCanvas();
        Plot_ShiftProj_canvas->Connect("RangeAxisChanged()", "PlotProjFrame", this, "GetSize()");
        Plot_ShiftProj_canvas->SetBorderMode(0);
	Plot_ShiftProj_canvas->SetLogz(1);
        Plot_ShiftProj_canvas->cd();
        
        // horizontal frame
        Plot_ShiftProj_hf = new TGHorizontalFrame(this,kHorizontalFrame);
                   
		 ///gamma-ray Polar angle
		 //label
		 TGLabel* thetaLabel = new TGLabel(Plot_ShiftProj_hf, "Polar angle: ");
		 Plot_ShiftProj_hf->AddFrame(thetaLabel, new TGLayoutHints(kLHintsCenterX | kLHintsTop,UIS(2),UIS(2),UIS(2),0));
		 
                 // one angle back button
                 Plot_ShiftProj_GoThetaBack_button = new TGTextButton(Plot_ShiftProj_hf,"<");
                 Plot_ShiftProj_GoThetaBack_button->SetTextJustify(36);
                 Plot_ShiftProj_GoThetaBack_button->SetMargins(0,0,0,0);
                 Plot_ShiftProj_GoThetaBack_button->SetWrapLength(-1);
                 Plot_ShiftProj_GoThetaBack_button->Resize(UIS(15),UIS(22));
                 Plot_ShiftProj_GoThetaBack_button->Connect("Clicked()","PlotProjFrame",this,"PlotShiftProj(=-1)");
                 Plot_ShiftProj_hf->AddFrame(Plot_ShiftProj_GoThetaBack_button, new TGLayoutHints(kLHintsCenterX | kLHintsTop,UIS(2),UIS(2),UIS(2),0));
                
                 // combo box
                 Plot_ShiftProj_Combo = new TGComboBox(Plot_ShiftProj_hf,-1,kHorizontalFrame | kSunkenFrame | kDoubleBorder | kOwnBackground);
                 Plot_ShiftProj_Combo->Resize(UIS(120),UIS(22));
                 for (int i = 0; i < fManager3D->GetThetaBins(); i++) {
                    char tmp[20];
                    sprintf(tmp, "%i) %.2f deg",i+1, fManager3D->GetTheta(i));
                    Plot_ShiftProj_Combo->AddEntry(tmp, i);
                 }         
                 Plot_ShiftProj_Combo->Select(0);
                 Plot_ShiftProj_Combo->Connect("Selected(Int_t)", "PlotProjFrame", this, "PlotShiftProj(Int_t)");
                 Plot_ShiftProj_hf->AddFrame(Plot_ShiftProj_Combo, new TGLayoutHints(kLHintsCenterX | kLHintsTop,UIS(4),UIS(4),UIS(1),0));
                 
                 // one angle forward button
                 Plot_ShiftProj_GoThetaForward_button = new TGTextButton(Plot_ShiftProj_hf,">");
                 Plot_ShiftProj_GoThetaForward_button->SetTextJustify(36);
                 Plot_ShiftProj_GoThetaForward_button->SetMargins(0,0,0,0);
                 Plot_ShiftProj_GoThetaForward_button->SetWrapLength(-1);
                 Plot_ShiftProj_GoThetaForward_button->Resize(UIS(15),UIS(22));
                 Plot_ShiftProj_GoThetaForward_button->Connect("Clicked()","PlotProjFrame",this,"PlotShiftProj(=-2)");
                 Plot_ShiftProj_hf->AddFrame(Plot_ShiftProj_GoThetaForward_button, new TGLayoutHints(kLHintsLeft | kLHintsCenterX | kLHintsTop,UIS(1),0,UIS(1),0));
		 
		 
		///Phi-weighting component
		 //label
		 TGLabel* phiLabel = new TGLabel(Plot_ShiftProj_hf, "Azimuthal component: ");
		 Plot_ShiftProj_hf->AddFrame(phiLabel, new TGLayoutHints(kLHintsCenterX | kLHintsTop,UIS(8),UIS(2),UIS(2),0));
		 
		// one component back button
                 Plot_ShiftProj_GoPhiCompBack_button = new TGTextButton(Plot_ShiftProj_hf,"<");
                 Plot_ShiftProj_GoPhiCompBack_button->SetTextJustify(36);
                 Plot_ShiftProj_GoPhiCompBack_button->SetMargins(0,0,0,0);
                 Plot_ShiftProj_GoPhiCompBack_button->SetWrapLength(-1);
                 Plot_ShiftProj_GoPhiCompBack_button->Resize(UIS(15),UIS(22));
                 Plot_ShiftProj_GoPhiCompBack_button->Connect("Clicked()","PlotProjFrame",this,"PlotPhiCompProj(=-1)");
                 Plot_ShiftProj_hf->AddFrame(Plot_ShiftProj_GoPhiCompBack_button, new TGLayoutHints(kLHintsCenterX | kLHintsTop,UIS(2),UIS(2),UIS(2),0));
		 if(mReader->GetNprojections()==1) Plot_ShiftProj_GoPhiCompBack_button->SetEnabled(kFALSE);
                
                 // combo box
                 Plot_ShiftProjPhiComp_Combo = new TGComboBox(Plot_ShiftProj_hf,-1,kHorizontalFrame | kSunkenFrame | kDoubleBorder | kOwnBackground);
                 Plot_ShiftProjPhiComp_Combo->Resize(UIS(100),UIS(22));
		 string CompLabels[7] = {"q=0", "k=2, q=1", "k=2, q=2", "k=4, q=1", "k=4, q=2", "k=4, q=3", "k=4, q=4"};
                 for (int i = 0; i < mReader->GetNprojections(); i++) {
                    char tmp[20];
                    sprintf(tmp, "%i) %s",i+1, const_cast<char*>(CompLabels[i].c_str()));
                    Plot_ShiftProjPhiComp_Combo->AddEntry(tmp, i);
                 }         
                 Plot_ShiftProjPhiComp_Combo->Select(0);
                 Plot_ShiftProjPhiComp_Combo->Connect("Selected(Int_t)", "PlotProjFrame", this, "PlotPhiCompProj(Int_t)");
                 Plot_ShiftProj_hf->AddFrame(Plot_ShiftProjPhiComp_Combo, new TGLayoutHints(kLHintsCenterX | kLHintsTop,UIS(4),UIS(4),UIS(1),0));
		 if(mReader->GetNprojections()==1) Plot_ShiftProjPhiComp_Combo->SetEnabled(kFALSE);
                 
                 // one component forward button
                 Plot_ShiftProj_GoPhiCompForward_button = new TGTextButton(Plot_ShiftProj_hf,">");
                 Plot_ShiftProj_GoPhiCompForward_button->SetTextJustify(36);
                 Plot_ShiftProj_GoPhiCompForward_button->SetMargins(0,0,0,0);
                 Plot_ShiftProj_GoPhiCompForward_button->SetWrapLength(-1);
                 Plot_ShiftProj_GoPhiCompForward_button->Resize(UIS(15),UIS(22));
                 Plot_ShiftProj_GoPhiCompForward_button->Connect("Clicked()","PlotProjFrame",this,"PlotPhiCompProj(=-2)");
                 Plot_ShiftProj_hf->AddFrame(Plot_ShiftProj_GoPhiCompForward_button, new TGLayoutHints(kLHintsLeft | kLHintsCenterX | kLHintsTop,UIS(1),UIS(30),UIS(1),0));
		 if(mReader->GetNprojections()==1) Plot_ShiftProj_GoPhiCompForward_button->SetEnabled(kFALSE);
 
           AddFrame(Plot_ShiftProj_hf, new TGLayoutHints(kLHintsCenterX,UIS(2),UIS(2),UIS(2),UIS(5)));
	    
	Plot_ShiftProj_canvas->cd();
	
	char tmp[256];
	char tmp2[300];
	
	for (int p = 0; p < mReader->GetNprojections(); p++) {
	    vector<TH2D*> OneCompHistVec;
	    for(int i=0; i< fManager3D->GetThetaBins(); i++) {
		sprintf(tmp, "Phi-Comp %i, Theta = %.2f deg", p, fManager3D->GetTheta(i));
		sprintf(tmp2, "relative Doppler-Shift Distribution for theta= %.2f deg, Phi-Component #%i", fManager3D->GetTheta(i), p);
		
		OneCompHistVec.push_back(HistoHandler::getInstance()->exportStopmat(&((mReader->GetProjections(p))[i]), tmp, tmp2));
		OneCompHistVec.back()->SetStats(0);
	    }
	    projection_hist_vec.push_back(OneCompHistVec);
	}
	
	PlotShiftProj(0);
  }else{
	TGLabel* NotAvailLabel = new TGLabel(this, "No Stop-File specified.");
	AddFrame(NotAvailLabel, new TGLayoutHints(kLHintsCenterX | kLHintsCenterY,0,0,0,0));
  }
  
  MapSubwindows();    
  Layout();
  MapWindow();  
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

PlotProjFrame::~PlotProjFrame(){
    SetCleanup(kDeepCleanup);
    Cleanup();
    if(projection_hist_vec.size()){ // was filled 
      for (int p = 0; p < mReader->GetNprojections(); p++) {
	  for(int i=0; i< fManager3D->GetThetaBins(); i++) {
	    delete projection_hist_vec[p][i]; 
	  }
	  projection_hist_vec[p].clear();
      }
    }
    projection_hist_vec.clear();
    delete gStyle;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void PlotProjFrame::PlotPhiCompProj(int i){
  if((*sInfo).stop_file && string((*sInfo).stop_file)!="---"){
	int ThetaBin=Plot_ShiftProj_Combo->GetSelected();
	int sel=Plot_ShiftProjPhiComp_Combo->GetSelected();
	
	if(i==-1){   //go back one angle
	    if(sel>0){
		Plot_ShiftProjPhiComp_Combo->Select(sel-1);
		return; //this calls this funtion again
	    }
	}
	else if(i==-2){  //go forward one angle
	    if(sel<mReader->GetNprojections()-1){
		Plot_ShiftProjPhiComp_Combo->Select(sel+1);
		return; //this calls this funtion again
	    }
	}
	
	projection_hist_vec[sel][ThetaBin]->Draw("colz");
	
	if(X1){
	  projection_hist_vec[sel][ThetaBin]->GetXaxis()->SetRange(X1, X2);
	  projection_hist_vec[sel][ThetaBin]->GetYaxis()->SetRange(Y1, Y2);
	}
	
	Plot_ShiftProj_canvas->Modified();
	Plot_ShiftProj_canvas->Update();
   }else new ShowMessage(gClient->GetRoot(), this, (char*) "Not available without Stop-File specified");
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void PlotProjFrame::PlotShiftProj(int i){
  if((*sInfo).stop_file && string((*sInfo).stop_file)!="---"){
	int PhiComp=Plot_ShiftProjPhiComp_Combo->GetSelected();
	int sel=Plot_ShiftProj_Combo->GetSelected();
	
	if(i==-1){   //go back one angle
	    if(sel>0){
		Plot_ShiftProj_Combo->Select(sel-1);
		return; //this calls this funtion again
	    }
	}
	else if(i==-2){  //go forward one angle
	    if(sel<fManager3D->GetThetaBins()-1){
		Plot_ShiftProj_Combo->Select(sel+1);
		return; //this calls this funtion again
	    }
	}
	
	projection_hist_vec[PhiComp][sel]->Draw("colz");
	
	if(X1){
	  projection_hist_vec[PhiComp][sel]->GetXaxis()->SetRange(X1, X2);
	  projection_hist_vec[PhiComp][sel]->GetYaxis()->SetRange(Y1, Y2);
	}
	
	Plot_ShiftProj_canvas->Modified();
	Plot_ShiftProj_canvas->Update();
   }else new ShowMessage(gClient->GetRoot(), this, (char*) "Not available without Stop-File specified");
}
//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void PlotProjFrame::GetSize(){
      int PhiComp=Plot_ShiftProjPhiComp_Combo->GetSelected();
      int sel=Plot_ShiftProj_Combo->GetSelected();
      
      X1=projection_hist_vec[PhiComp][sel]->GetXaxis()->GetFirst();
      X2=projection_hist_vec[PhiComp][sel]->GetXaxis()->GetLast();
      Y1=projection_hist_vec[PhiComp][sel]->GetYaxis()->GetFirst();
      Y2=projection_hist_vec[PhiComp][sel]->GetYaxis()->GetLast();
}

///....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....
///....oooOO0OOooo...... Plot Doppler Shift Distribution  ......oooOO0OOooo....
///....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

PlotShiftDistFrame::PlotShiftDistFrame(TGCompositeFrame* cont) : TGVerticalFrame(cont){  
  
  fManager3D = FitManager3D::getInstance();
  mReader = MatrixReader::getInstance();
  sHandler = SessionHandler::getInstance();
  sInfo = sHandler->GetSInfoPointer();
  
  X1=0;
  Y1=0;
  
  shift_hist=NULL;
   
  cont->AddFrame(this, new TGLayoutHints(kLHintsExpandX | kLHintsExpandY | kLHintsFillY | kLHintsFillX, 0,0,0,0));
  
  if((*sInfo).stop_file && string((*sInfo).stop_file)!="---"){

        Plot_ShiftDist_embcanvas = new TRootEmbeddedCanvas("Data-Plot",this, UIS(200),UIS(400)); 
        AddFrame(Plot_ShiftDist_embcanvas, new TGLayoutHints(kLHintsExpandX|kLHintsFillX|kLHintsExpandY|kLHintsTop,0,0,0,UIS(5)));
        
        Plot_ShiftDist_canvas = Plot_ShiftDist_embcanvas->GetCanvas();
        Plot_ShiftDist_canvas->Connect("RangeAxisChanged()", "PlotShiftDistFrame", this, "GetSize()");
        Plot_ShiftDist_canvas->SetBorderMode(0);
        Plot_ShiftDist_canvas->cd();
        
        gStyle->SetPalette(1);
        
        // horizontal frame
        Plot_ShiftDist_hf = new TGHorizontalFrame(this,kHorizontalFrame);
                   
	    // one angle back button
	    Plot_ShiftDist_GoThetaBack_button = new TGTextButton(Plot_ShiftDist_hf,"<");
	    Plot_ShiftDist_GoThetaBack_button->SetTextJustify(36);
	    Plot_ShiftDist_GoThetaBack_button->SetMargins(0,0,0,0);
	    Plot_ShiftDist_GoThetaBack_button->SetWrapLength(-1);
	    Plot_ShiftDist_GoThetaBack_button->Resize(UIS(15),UIS(22));
	    Plot_ShiftDist_GoThetaBack_button->Connect("Clicked()","PlotShiftDistFrame",this,"PlotShiftDist(=-1)");
	    Plot_ShiftDist_hf->AddFrame(Plot_ShiftDist_GoThetaBack_button, new TGLayoutHints(kLHintsCenterX | kLHintsTop,UIS(2),UIS(2),UIS(2),0));
	  
	    // combo box
	    Plot_ShiftDist_Combo = new TGComboBox(Plot_ShiftDist_hf,-1,kHorizontalFrame | kSunkenFrame | kDoubleBorder | kOwnBackground);
	    Plot_ShiftDist_Combo->Resize(UIS(120),UIS(22));
	    for (int i = 0; i < fManager3D->GetThetaBins(); i++) {
	      char tmp[20];
	      sprintf(tmp, "%i) %.2f deg",i+1, fManager3D->GetTheta(i));
	      Plot_ShiftDist_Combo->AddEntry(tmp, i);
	    }         
	    Plot_ShiftDist_Combo->Select(0);
	    Plot_ShiftDist_Combo->Connect("Selected(Int_t)", "PlotShiftDistFrame", this, "PlotShiftDist(Int_t)");
	    Plot_ShiftDist_hf->AddFrame(Plot_ShiftDist_Combo, new TGLayoutHints(kLHintsCenterX | kLHintsTop,UIS(4),UIS(4),UIS(1),0));
	    
	    // one angle forward button
	    Plot_ShiftDist_GoThetaForward_button = new TGTextButton(Plot_ShiftDist_hf,">");
	    Plot_ShiftDist_GoThetaForward_button->SetTextJustify(36);
	    Plot_ShiftDist_GoThetaForward_button->SetMargins(0,0,0,0);
	    Plot_ShiftDist_GoThetaForward_button->SetWrapLength(-1);
	    Plot_ShiftDist_GoThetaForward_button->Resize(UIS(15),UIS(22));
	    Plot_ShiftDist_GoThetaForward_button->Connect("Clicked()","PlotShiftDistFrame",this,"PlotShiftDist(=-2)");
	    Plot_ShiftDist_hf->AddFrame(Plot_ShiftDist_GoThetaForward_button, new TGLayoutHints(kLHintsLeft | kLHintsCenterX | kLHintsTop,UIS(1),0,UIS(1),0));

	AddFrame(Plot_ShiftDist_hf, new TGLayoutHints(kLHintsCenterX,UIS(2),UIS(2),UIS(2),UIS(5)));

	PlotShiftDist(0);
	   
  }else{
	TGLabel* NotAvailLabel = new TGLabel(this, "No Stop-File specified.");
	AddFrame(NotAvailLabel, new TGLayoutHints(kLHintsCenterX | kLHintsCenterY,0,0,0,0));
  }
  
	   
  MapSubwindows();    
  Layout();
  MapWindow();  
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

PlotShiftDistFrame::~PlotShiftDistFrame(){
    SetCleanup(kDeepCleanup);
    Cleanup();
    if(shift_hist) delete shift_hist;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void PlotShiftDistFrame::PlotShiftDist(int i){
  if((*sInfo).stop_file && string((*sInfo).stop_file)!="---"){
        int sel=Plot_ShiftDist_Combo->GetSelected();
        
        if(i==-1){   //go back one angle
            if(sel>0){
                Plot_ShiftDist_Combo->Select(sel-1);
                return; //this calls this funtion again
            }
        }
        else if(i==-2){  //go forward one angle
            if(sel<fManager3D->GetThetaBins()-1){
                Plot_ShiftDist_Combo->Select(sel+1);
                return; //this calls this funtion again
            }
        }
        
       Plot_ShiftDist_canvas->cd();
       
       if(shift_hist) delete shift_hist;
       shift_hist = HistoHandler::getInstance()->exportShiftDist(sel);
       shift_hist->SetStats(0);
       shift_hist->SetLineColor(4);
       shift_hist->SetLineWidth(1);
       shift_hist->Draw("");
       
       if(X1){
          shift_hist->GetXaxis()->SetRange(X1, X2);
          shift_hist->GetYaxis()->SetRange(Y1, Y2);
       }
       
       Plot_ShiftDist_canvas->Modified();
       Plot_ShiftDist_canvas->Update();
   }else new ShowMessage(gClient->GetRoot(), this, (char*) "Not available without Stop-File specified");
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void PlotShiftDistFrame::GetSize(){
      X1=shift_hist->GetXaxis()->GetFirst();
      X2=shift_hist->GetXaxis()->GetLast();
      Y1=shift_hist->GetYaxis()->GetFirst();
      Y2=shift_hist->GetYaxis()->GetLast();
}

///....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....
///....oooOO0OOooo........     Plot Stopping Matrix     ......oooOO0OOooo....
///....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

PlotStopmatFrame::PlotStopmatFrame(TGCompositeFrame* cont) : TGVerticalFrame(cont){
  
  sHandler = SessionHandler::getInstance();
  sInfo = sHandler->GetSInfoPointer();
  
  stopmat_hist=NULL;
  stopfile=NULL;
   
  cont->AddFrame(this, new TGLayoutHints(kLHintsExpandX | kLHintsExpandY | kLHintsFillY | kLHintsFillX, 0,0,0,0)); 
  
  gStyle = new TStyle();
  gStyle->SetPalette(1.);
  
  const Int_t NRGBs = 5;
  const Int_t NCont = 255;

  Double_t stops[NRGBs] = { 0.00, 0.34, 0.61, 0.84, 1.00 };
  Double_t red[NRGBs]   = { 0.00, 0.00, 0.87, 1.00, 0.51 };
  Double_t green[NRGBs] = { 0.00, 0.81, 1.00, 0.20, 0.00 };
  Double_t blue[NRGBs]  = { 0.51, 1.00, 0.12, 0.00, 0.00 };
  TColor::CreateGradientColorTable(NRGBs, stops, red, green, blue, NCont);
  gStyle->SetNumberContours(NCont);
  
  if((*sInfo).stop_file && string((*sInfo).stop_file)!="---"){
         
        Plot_stop_embcanvas = new TRootEmbeddedCanvas("Stopping Matrix",this, UIS(200),UIS(400)); 
        AddFrame(Plot_stop_embcanvas, new TGLayoutHints(kLHintsExpandX|kLHintsFillX|kLHintsExpandY|kLHintsTop,0,0,0,0));
   
        Plot_stop_canvas = Plot_stop_embcanvas->GetCanvas();
        Plot_stop_canvas->SetBorderMode(0);
        Plot_stop_canvas->SetLogz(1);
          
	Plot_stop_canvas->cd();
	
	if(stopmat_hist) delete stopmat_hist;
	if(stopfile){
	  stopfile->Close();
	  delete stopfile;
	}
	stopfile = new TFile((*sInfo).stop_file, "READ");
	stopfile->GetObject("betahist", stopmat_hist);
	if(stopmat_hist){
	    stopmat_hist->SetStats(0);
	    stopmat_hist->Draw("colz");
	    stopmat_hist->GetXaxis()->SetTitle("time [ps]");
	    stopmat_hist->GetYaxis()->SetTitle("beta = v/c");
	    
	    Plot_stop_canvas->Modified();
	    Plot_stop_canvas->Update();
	}else{
	  TGLabel* NotAvailLabel = new TGLabel(this, "Histogram not available");
	  AddFrame(NotAvailLabel, new TGLayoutHints(kLHintsCenterX | kLHintsCenterY,0,0,0,0));
	}
	  
  }else{
    TGLabel* NotAvailLabel = new TGLabel(this, "No Stop-File specified");
    AddFrame(NotAvailLabel, new TGLayoutHints(kLHintsCenterX | kLHintsCenterY,0,0,0,0));
  }     
  
  MapSubwindows();    
  Layout();
  MapWindow();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

PlotStopmatFrame::~PlotStopmatFrame(){
    SetCleanup(kDeepCleanup);
    Cleanup();
    if(stopmat_hist) delete stopmat_hist;
    if(stopfile){
                  stopfile->Close();
                  delete stopfile;
                }
    delete gStyle;
}

///....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....
///....oooOO0OOooo........ Plot excitation cross section  ......oooOO0OOooo....
///....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

PlotXSecFrame::PlotXSecFrame(TGCompositeFrame* cont, bool HaveXSecs) : TGVerticalFrame(cont){
 
  sHandler = SessionHandler::getInstance();
  sInfo = sHandler->GetSInfoPointer();
    
  plotDiff=true;
  plotCombined=true;
  plotCLX=false; 
  plotDWEIKO=false; 
  IsTransfer=false;
   
  cont->AddFrame(this, new TGLayoutHints(kLHintsExpandX | kLHintsExpandY | kLHintsFillY | kLHintsFillX, 0,0,0,0)); 
  
  if(!HaveXSecs){
	TGLabel* NotAvailLabel = new TGLabel(this, "Cross-Sections not available.");
	AddFrame(NotAvailLabel, new TGLayoutHints(kLHintsCenterX | kLHintsCenterY,0,0,0,0));
  }else{
  
	gStyle = new TStyle();
	gStyle->SetPalette(1.);
	
	const Int_t NRGBs = 5;
	const Int_t NCont = 255;

	Double_t stops[NRGBs] = { 0.00, 0.34, 0.61, 0.84, 1.00 };
	Double_t red[NRGBs]   = { 0.00, 0.00, 0.87, 1.00, 0.51 };
	Double_t green[NRGBs] = { 0.00, 0.81, 1.00, 0.20, 0.00 };
	Double_t blue[NRGBs]  = { 0.51, 1.00, 0.12, 0.00, 0.00 };
	TColor::CreateGradientColorTable(NRGBs, stops, red, green, blue, NCont);
	gStyle->SetNumberContours(NCont);
	
	const string ElSymbol[111] = 
	{
	  "xx", "H","He","Li","Be","B","C","N","O","F","Ne",
	  "Na","Mg","Al","Si","P","S","Cl","Ar","K","Ca",
	  "Sc","Ti","V","Cr","Mn","Fe","Co","Ni","Cu","Zn",
	  "Ga","Ge","As","Se","Br","Kr","Rb","Sr","Y","Zr",
	  "Nb","Mo","Tc","Ru","Rh","Pd","Ag","Cd","In","Sn",
	  "Sb","Te","I","Xe","Cs","Ba","La","Ce","Pr","Nd",
	  "Pm","Sm","Eu","Gd","Tb","Dy","Ho","Er","Tm","Yb",
	  "Lu","Hf","Ta"," W","Re","Os","Ir","Pt","Au","Hg",
	  "Tl","Pb","Bi","Po","At","Rn","Fr","Ra","Ac","Th",
	  "Pa","U","Np","Pu","Am","Cm","Bk","Cf","Es","Fm",
	  "Md","No","Lr","Rf","Db","Sg","Bh","Hs","Mt","UN"
	};
         
        Plot_xsec_embcanvas = new TRootEmbeddedCanvas("Excitation cross section",this, UIS(200),UIS(400)); 
        AddFrame(Plot_xsec_embcanvas, new TGLayoutHints(kLHintsExpandX|kLHintsFillX|kLHintsExpandY|kLHintsTop,0,0,0,0));
   
        Plot_xsec_canvas = Plot_xsec_embcanvas->GetCanvas();
        Plot_xsec_canvas->SetBorderMode(0);
	  
	TFile *xsecfile = new TFile((*sInfo).stop_file, "READ");
	TDirectory *xsec_dir = xsecfile->GetDirectory("Cross sections/");
	
	TList* keyList = xsec_dir->GetListOfKeys();
	TIter nextInDir(keyList);
	TObject *object;
	TH2F* aHist;
	string name, nameSub, Astr, Zstr;
	int Zoffset;
	char nameBuff[200];
	  
	while ((object = nextInDir())) {
	  if(((TKey*) object)->ReadObj()->InheritsFrom(TH2::Class())){
	    aHist = (TH2F*) ((TKey*) object)->ReadObj();
	    name = aHist->GetName();
	    
	    nameSub = name.substr(9, 1);
	    if(nameSub == "_"){
	      
	      //read Z and A of the target nucleus
	      Zstr = name.substr(11, 3);
	      Zoffset=0;
	      if(Zstr.substr(1,1) == "_"){
		Zstr=Zstr.substr(0,1);
		Zoffset=2;
	      }else if(Zstr.substr(2,1) == "_"){
		Zstr=Zstr.substr(0,2);
		Zoffset=1;
	      }
	      
	      Astr = name.substr(16-Zoffset,3);
	      if(Astr.substr(1,1) == "_"){
		Astr=Astr.substr(0,1);
	      }else if(Astr.substr(2,1) == "_"){
		Astr=Astr.substr(0,2);
	      }
	      A_list.push_back(atoi(const_cast<char*>(Astr.c_str())));
	      Z_list.push_back(atoi(const_cast<char*>(Zstr.c_str())));
	      
	      sprintf(nameBuff, "combined_Z_%i_A_%i", Z_list.back(), A_list.back());
	      
	      histoListComb.push_back(aHist); 
	      histoListCombProj.push_back(aHist->ProjectionX(nameBuff, 0, aHist->GetNbinsY()));
	      histoListCombProj.back()->GetXaxis()->SetTitle("Projektile kinetic Energy [MeV]");
	      histoListCombProj.back()->GetYaxis()->SetTitle("cross section [mbarn]");
	      
	      histoListComb.back()->SetStats(0);
	      histoListCombProj.back()->SetStats(0);
	    }
	    else if (nameSub == "C"){
	      sprintf(nameBuff, "CLX_Z_%i_A_%i", Z_list.back(), A_list.back());
	      
	      histoListCLX.push_back(aHist); 
	      histoListCLXProj.push_back(aHist->ProjectionX(nameBuff, 1, aHist->GetNbinsY()));
	      histoListCLXProj.back()->GetXaxis()->SetTitle("Projektile kinetic Energy [MeV]");
	      histoListCLXProj.back()->GetYaxis()->SetTitle("cross section [mbarn]");
	      
	      histoListCLX.back()->SetStats(0);
	      histoListCLXProj.back()->SetStats(0);
	      
	    }else if (nameSub == "D"){
	      sprintf(nameBuff, "DWEIKO_Z_%i_A_%i", Z_list.back(), A_list.back());
	      
	      histoListDWEIKO.push_back(aHist); 
	      histoListDWEIKOProj.push_back(aHist->ProjectionX(nameBuff, 0, aHist->GetNbinsY())); 
	      histoListDWEIKOProj.back()->GetXaxis()->SetTitle("Projektile kinetic Energy [MeV]");
	      histoListDWEIKOProj.back()->GetYaxis()->SetTitle("cross section [mbarn]");
	      
	      histoListDWEIKO.back()->SetStats(0);
	      histoListDWEIKOProj.back()->SetStats(0);
	      
	    }else{
	      nameSub = name.substr(9, 8);
	      if(nameSub=="Transfer"){
		IsTransfer=true;
		plotCombined=true;
		plotCLX=false; 
		plotDWEIKO=false; 
		
		//read Z and A of the target nucleus
		Zstr = name.substr(19, 3);
		
		Zoffset=0;
		if(Zstr.substr(1,1) == "_"){
		  Zstr=Zstr.substr(0,1);
		  Zoffset=2;
		}else if(Zstr.substr(2,1) == "_"){
		  Zstr=Zstr.substr(0,2);
		  Zoffset=1;
		}
		
		Astr = name.substr(24-Zoffset,3);
		if(Astr.substr(1,1) == "_"){
		  Astr=Astr.substr(0,1);
		}else if(Astr.substr(2,1) == "_"){
		  Astr=Astr.substr(0,2);
		}
		A_list.push_back(atoi(const_cast<char*>(Astr.c_str())));
		Z_list.push_back(atoi(const_cast<char*>(Zstr.c_str())));
		
		sprintf(nameBuff, "transfer_Z_%i_A_%i", Z_list.back(), A_list.back());
		
		histoListComb.push_back(aHist); 
		histoListCombProj.push_back(aHist->ProjectionX(nameBuff, 0, aHist->GetNbinsY()));
		histoListCombProj.back()->GetXaxis()->SetTitle("Projektile kinetic Energy [MeV]");
		histoListCombProj.back()->GetYaxis()->SetTitle("cross section [mbarn]");
		
		histoListComb.back()->SetStats(0);
		histoListCombProj.back()->SetStats(0);
		
	      }
	    }
	  }
	}
                
	choose_reaction_hf = new TGHorizontalFrame(this,UIS(200),UIS(50),kHorizontalFrame | kFixedHeight);
	 
		choose_reaction_vf = new TGVerticalFrame(choose_reaction_hf,UIS(200),UIS(50),kVerticalFrame | kFixedHeight);
   			DiffButton = new TGRadioButton(choose_reaction_vf,"Differential");
   			DiffButton->SetState(kButtonDown);
			DiffButton->Connect("Clicked()","PlotXSecFrame",this,"ToggleDiffTotal(=1)");
   			choose_reaction_vf->AddFrame(DiffButton, new TGLayoutHints(kLHintsLeft | kLHintsCenterY,0,0,0,0));
   				
   			TotalButton = new TGRadioButton(choose_reaction_vf,"Total");
			TotalButton->Connect("Clicked()","PlotXSecFrame",this,"ToggleDiffTotal(=2)");
   			choose_reaction_vf->AddFrame(TotalButton, new TGLayoutHints(kLHintsLeft | kLHintsCenterY,0,0,0,0));
			
		choose_reaction_hf->AddFrame(choose_reaction_vf, new TGLayoutHints(kLHintsCenterX | kLHintsCenterY,0,0,0,0));
		
		
		if(histoListCLX.size()){ //not transfer reaction
		    CombinedButton = new TGRadioButton(choose_reaction_hf,"Combined");
		    CombinedButton->SetState(kButtonDown);
		    CombinedButton->Connect("Clicked()","PlotXSecFrame",this,"ToggleCode(=1)");
		    choose_reaction_hf->AddFrame(CombinedButton, new TGLayoutHints(kLHintsCenterX | kLHintsCenterY,UIS(30),0,0,0));
			    
		    clxButton = new TGRadioButton(choose_reaction_hf,"CLX");
		    clxButton->Connect("Clicked()","PlotXSecFrame",this,"ToggleCode(=2)");
		    choose_reaction_hf->AddFrame(clxButton, new TGLayoutHints(kLHintsCenterX | kLHintsCenterY,0,0,0,0));
			    
		    dweikoButton = new TGRadioButton(choose_reaction_hf,"DWEIKO");
		    dweikoButton->Connect("Clicked()","PlotXSecFrame",this,"ToggleCode(=3)");
		    choose_reaction_hf->AddFrame(dweikoButton, new TGLayoutHints(kLHintsCenterX | kLHintsCenterY,0,0,0,0));
		}
          
	
	TGLabel* isoLabel = new TGLabel(choose_reaction_hf, "Target nucleus ");
	choose_reaction_hf->AddFrame(isoLabel, new TGLayoutHints(kLHintsCenterX | kLHintsCenterY,UIS(30),0,0,0));
	
	// combo box
                 Plot_Target_Combo = new TGComboBox(choose_reaction_hf,-1,kHorizontalFrame | kSunkenFrame | kDoubleBorder | kOwnBackground);
                 Plot_Target_Combo->Resize(UIS(70),UIS(22));
                 for (unsigned int i = 0; i < Z_list.size(); i++) {
                    char tmp[20];
                    sprintf(tmp, "%i-%s",A_list[i], const_cast<char*>(ElSymbol[Z_list[i]].c_str()));
                    Plot_Target_Combo->AddEntry(tmp, i);
                 }         
                 Plot_Target_Combo->Select(0);
                 Plot_Target_Combo->Connect("Selected(Int_t)", "PlotXSecFrame", this, "PlotSpec(Int_t)");
                 choose_reaction_hf->AddFrame(Plot_Target_Combo, new TGLayoutHints(kLHintsCenterX | kLHintsCenterY,0,0,0,0));
	
	
 	AddFrame(choose_reaction_hf, new TGLayoutHints(kLHintsBottom | kLHintsCenterX,0,0,0,0));
	
	PlotSpec(0);
  }
	
  MapSubwindows();    
  Layout();
  MapWindow();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void PlotXSecFrame::ToggleDiffTotal(Int_t n){
  if(n==1){
    plotDiff=true;
    DiffButton->SetState(kButtonDown);
    TotalButton->SetState(kButtonUp);
  }
  else{
    plotDiff=false; 
    DiffButton->SetState(kButtonUp);
    TotalButton->SetState(kButtonDown);
    
  }
  
  PlotSpec(Plot_Target_Combo->GetSelected());
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void PlotXSecFrame::ToggleCode(Int_t n){
  if(n==1){
    plotCombined=true;
    plotCLX=false; 
    plotDWEIKO=false; 
    CombinedButton->SetState(kButtonDown);
    clxButton->SetState(kButtonUp);
    dweikoButton->SetState(kButtonUp);
  }
  else if(n==2){
    plotCombined=false;
    plotCLX=true; 
    plotDWEIKO=false; 
    CombinedButton->SetState(kButtonUp);
    clxButton->SetState(kButtonDown);
    dweikoButton->SetState(kButtonUp);
    
  }
  else if(n==3){
    plotCombined=false;
    plotCLX=false; 
    plotDWEIKO=true; 
    CombinedButton->SetState(kButtonUp);
    clxButton->SetState(kButtonUp);
    dweikoButton->SetState(kButtonDown);
  }
  
  PlotSpec(Plot_Target_Combo->GetSelected());
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void PlotXSecFrame::PlotSpec(Int_t sel){
          
  Plot_xsec_canvas->cd();
  
   if(plotDiff){
      if(plotCombined) histoListComb[sel]->Draw("COLZ");
      else if(plotCLX) histoListCLX[sel]->Draw("COLZ");
      else if(plotDWEIKO) histoListDWEIKO[sel]->Draw("COLZ");
    }else{
      if(plotCombined) histoListCombProj[sel]->Draw();
      else if(plotCLX) histoListCLXProj[sel]->Draw();
      else if(plotDWEIKO) histoListDWEIKOProj[sel]->Draw();
    }
    
    Plot_xsec_canvas->Modified();
    Plot_xsec_canvas->Update();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

PlotXSecFrame::~PlotXSecFrame(){
  
    SetCleanup(kDeepCleanup);
    Cleanup();
    
    A_list.clear();
    Z_list.clear();

    for(unsigned int i=0; i<histoListComb.size(); i++){
	delete histoListComb[i];
	delete histoListCombProj[i];
    }

    for(unsigned int i=0; i<histoListCLX.size(); i++){
	delete histoListCLX[i];
	delete histoListCLXProj[i];
    }

    for(unsigned int i=0; i<histoListDWEIKO.size(); i++){
	delete histoListDWEIKO[i];
	delete histoListDWEIKOProj[i];
    }
    
    histoListComb.clear();
    histoListCombProj.clear();
    histoListCLX.clear();
    histoListCLXProj.clear();
    histoListDWEIKO.clear();
    histoListDWEIKOProj.clear();
    
    delete gStyle;
}

///....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....
///....oooOO0OOooo........ Plot Target Layer Distribution ......oooOO0OOooo....
///....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

PlotTargetLayerFrame::PlotTargetLayerFrame(TGCompositeFrame* cont) : TGVerticalFrame(cont){
  
  sHandler = SessionHandler::getInstance();
  mReader = MatrixReader::getInstance();
  sInfo = sHandler->GetSInfoPointer();
  
  layer_hist=NULL;
  layerfile=NULL;
  
  cont->AddFrame(this, new TGLayoutHints(kLHintsExpandX | kLHintsExpandY | kLHintsFillY | kLHintsFillX, 0,0,0,0)); 
  
  gStyle = new TStyle();
  gStyle->SetPalette(1);
  const Int_t NRGBs = 5;
  const Int_t NCont = 255;

  Double_t stops[NRGBs] = { 0.00, 0.34, 0.61, 0.84, 1.00 };
  Double_t red[NRGBs]   = { 0.00, 0.00, 0.87, 1.00, 0.51 };
  Double_t green[NRGBs] = { 0.00, 0.81, 1.00, 0.20, 0.00 };
  Double_t blue[NRGBs]  = { 0.51, 1.00, 0.12, 0.00, 0.00 };
  TColor::CreateGradientColorTable(NRGBs, stops, red, green, blue, NCont);
  gStyle->SetNumberContours(NCont);
  
  if((*sInfo).stop_file && string((*sInfo).stop_file)!="---"){
	
	char tmp[100];
	
	for(int i=0; i<mReader->GetNLayers(); i++){
	      sprintf(tmp, "%.2f mg/cm2 %s",mReader->GetLayerThick(i), mReader->GetLayerMat(i));
	      LayerLabel.push_back(new TPaveText(0.004,0.5+i,0.01,1.5+i));
	      LayerLabel[i]->AddText(tmp);
	      LayerLabel[i]->SetTextSize(0.04);
	      LayerLabel[i]->SetFillStyle(0);
	      LayerLabel[i]->SetBorderSize(0);
	      LayerLabel[i]->SetTextAlign(12);
	}
	LayerLabel.push_back(new TPaveText(0.004,-0.5,0.01,0.5));
	LayerLabel.back()->AddText((char*) "Vacuum (outside target)");
	LayerLabel.back()->SetTextSize(0.04);
	LayerLabel.back()->SetFillStyle(0);
	LayerLabel.back()->SetBorderSize(0);
	LayerLabel.back()->SetTextAlign(12);

        Plot_layer_embcanvas = new TRootEmbeddedCanvas("Layer-Plot",this, UIS(200),UIS(400)); 
        AddFrame(Plot_layer_embcanvas, new TGLayoutHints(kLHintsExpandX|kLHintsFillX|kLHintsExpandY|kLHintsTop,0,0,0,UIS(5)));
        
        Plot_layer_canvas = Plot_layer_embcanvas->GetCanvas();
        Plot_layer_canvas->SetBorderMode(0);
        Plot_layer_canvas->SetGridy();
        
        // horizontal frame
        choose_histo_hf = new TGHorizontalFrame(this,UIS(200),UIS(25),kHorizontalFrame | kFixedHeight);
	 
   			Dist3DButton = new TGRadioButton(choose_histo_hf,"3D Distribution");
   			Dist3DButton->SetState(kButtonDown);
			Dist3DButton->Connect("Clicked()","PlotTargetLayerFrame",this,"SelectHisto(=1)");
   			choose_histo_hf->AddFrame(Dist3DButton, new TGLayoutHints(kLHintsCenterX | kLHintsTop,0,0,0,0));
   				
   			LayerBetaButton = new TGRadioButton(choose_histo_hf,"Layer-Beta Distribution");
			LayerBetaButton->Connect("Clicked()","PlotTargetLayerFrame",this,"SelectHisto(=2)");
   			choose_histo_hf->AddFrame(LayerBetaButton, new TGLayoutHints(kLHintsCenterX | kLHintsTop,0,0,0,0));
   			
   			LayerTimeButton = new TGRadioButton(choose_histo_hf,"Layer-Time Distribution");
			LayerTimeButton->Connect("Clicked()","PlotTargetLayerFrame",this,"SelectHisto(=3)");
   			choose_histo_hf->AddFrame(LayerTimeButton, new TGLayoutHints(kLHintsCenterX | kLHintsTop,0,0,0,0));
          
 	AddFrame(choose_histo_hf, new TGLayoutHints(kLHintsBottom | kLHintsCenterX,0,0,0,0));
        
        Plot_layer_canvas->cd();
	
	if(layer_hist) delete layer_hist;
	if(layerfile){
	  layerfile->Close();
	  delete layerfile;
	}
	layerfile = new TFile((*sInfo).stop_file, "READ");
	
	layerfile->GetObject("BetaTimeLayerHist", layer_hist);
	layerfile->GetObject("BetaLayerHist", layer_beta_hist);
	layerfile->GetObject("TimeLayerHist", layer_time_hist);
	
	if(layer_hist){
	    layer_hist->SetStats(0);
	    layer_hist->SetMarkerColor(4);
	    layer_hist->SetMarkerStyle(6);
	    layer_hist->GetZaxis()->SetNdivisions(6, kTRUE);
	    layer_hist->GetXaxis()->SetTitle("beta = v/c");
	    layer_hist->GetYaxis()->SetTitle("time [ps]");
	    layer_hist->GetZaxis()->SetTitle("Layer number");
	    layer_hist->GetXaxis()->SetTitleOffset(1.5);
	    layer_hist->GetYaxis()->SetTitleOffset(2);
// 		    layer_hist->GetZaxis()->SetTitleOffset(2);
// 		    layer_hist->GetListOfFunctions()->FindObject("palette");
	}else new ShowMessage(gClient->GetRoot(), this, (char*) "Beta/Layer/Time - Histogram not available");
	
	if(layer_beta_hist){
	    layer_beta_hist->SetMarkerColor(4);
	    layer_beta_hist->SetMarkerStyle(6);
	    layer_beta_hist->SetName("Layer number vs. velocity");
	    layer_beta_hist->SetStats(0);
	    layer_beta_hist->GetYaxis()->SetNdivisions(6, kTRUE);
	    layer_beta_hist->GetYaxis()->SetTitle("Layer number");
	    layer_beta_hist->GetXaxis()->SetTitle("beta = v/c");
	    layer_beta_hist->GetXaxis()->SetTitleOffset(1);
	    layer_beta_hist->GetYaxis()->SetTitleOffset(1);
	    layer_beta_hist->SetMaximum(layer_beta_hist->GetMaximum()/100);
	}else new ShowMessage(gClient->GetRoot(), this, (char*) "Beta/Layer - Histogram not available");
	
	if(layer_time_hist){
	    layer_time_hist->SetMarkerColor(4);
	    layer_time_hist->SetMarkerStyle(6);
	    layer_time_hist->SetName("Layer number vs. time");
	    layer_time_hist->SetStats(0);
	    layer_time_hist->GetYaxis()->SetNdivisions(6, kTRUE);
	    layer_time_hist->GetYaxis()->SetTitle("Layer number");
	    layer_time_hist->GetXaxis()->SetTitle("time[ps]");
	    layer_time_hist->GetXaxis()->SetTitleOffset(1);
	    layer_time_hist->GetYaxis()->SetTitleOffset(1);
	}else new ShowMessage(gClient->GetRoot(), this, (char*) "Time/Layer - Histogram not available");
	
	SelectHisto(1);
	  
  }else{
    TGLabel* NotAvailLabel = new TGLabel(this, "No Stop-File specified");
    AddFrame(NotAvailLabel, new TGLayoutHints(kLHintsCenterX | kLHintsCenterY,0,0,0,0));
  } 
	
  MapSubwindows();    
  Layout();
  MapWindow();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void PlotTargetLayerFrame::SelectHisto(Int_t sel){
  if(sel==1){
    Dist3DButton->SetState(kButtonDown);
    LayerBetaButton->SetState(kButtonUp);
    LayerTimeButton->SetState(kButtonUp);
    if(layer_hist){
      layer_hist->Draw("scat");
    }
//     Plot_layer_canvas->SetLogz(0);
    
  }else if (sel==2){
    Dist3DButton->SetState(kButtonUp);
    LayerBetaButton->SetState(kButtonDown);
    LayerTimeButton->SetState(kButtonUp);
    if(layer_beta_hist){
      layer_beta_hist->Draw("colz");
      for(unsigned int i=0; i<LayerLabel.size(); i++){
	LayerLabel[i]->Draw("same");
      }
    }
//     Plot_layer_canvas->SetLogz(1);
  }else if(sel==3){
    Dist3DButton->SetState(kButtonUp);
    LayerBetaButton->SetState(kButtonUp);
    LayerTimeButton->SetState(kButtonDown);
    if(layer_time_hist){
      layer_time_hist->Draw("colz");
      for(unsigned int i=0; i<LayerLabel.size(); i++){
	LayerLabel[i]->Draw("same");
      }
    }
//     Plot_layer_canvas->SetLogz(1);
  }
  
  Plot_layer_canvas->Modified();
  Plot_layer_canvas->Update();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

PlotTargetLayerFrame::~PlotTargetLayerFrame(){
    SetCleanup(kDeepCleanup);
    Cleanup();
    if(layer_hist) delete layer_hist;
    if(layerfile){
                  layerfile->Close();
                  delete layerfile;
                }
    delete gStyle;
}


///....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....
///....oooOO0OOooo........         Plot P2 &P4          ........oooOO0OOooo....
///....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

PlotP2P4Frame::PlotP2P4Frame(TGCompositeFrame* cont) : TGVerticalFrame(cont){
  
  fManager3D = FitManager3D::getInstance();
  sHandler = SessionHandler::getInstance();
  mReader = MatrixReader::getInstance();
  sInfo = sHandler->GetSInfoPointer();
   
  cont->AddFrame(this, new TGLayoutHints(kLHintsExpandX | kLHintsExpandY | kLHintsFillY | kLHintsFillX, 0,0,0,0)); 
  
  gStyle = new TStyle();
  gStyle->SetOptStat(0);
  
  Plot_P2P4_embcanvas = new TRootEmbeddedCanvas("Polynome",this, UIS(200),UIS(400)); 
  AddFrame(Plot_P2P4_embcanvas, new TGLayoutHints(kLHintsExpandX|kLHintsFillX|kLHintsExpandY|kLHintsTop,0,0,0,0));
    
  Plot_P2P4_canvas = Plot_P2P4_embcanvas->GetCanvas();
  Plot_P2P4_canvas->SetBorderMode(0);

  Plot_P2P4_hf = new TGHorizontalFrame(this,kHorizontalFrame);
                   
	// one angle back button
	Plot_P2P4_GoThetaBack_button = new TGTextButton(Plot_P2P4_hf,"<");
	Plot_P2P4_GoThetaBack_button->SetTextJustify(36);
	Plot_P2P4_GoThetaBack_button->SetMargins(0,0,0,0);
	Plot_P2P4_GoThetaBack_button->SetWrapLength(-1);
	Plot_P2P4_GoThetaBack_button->Resize(UIS(15),UIS(22));
	Plot_P2P4_GoThetaBack_button->Connect("Clicked()","PlotP2P4Frame",this,"PlotPoly(=-1)");
	Plot_P2P4_hf->AddFrame(Plot_P2P4_GoThetaBack_button, new TGLayoutHints(kLHintsCenterX | kLHintsTop,UIS(2),UIS(2),UIS(2),0));
      
	// combo box
	Plot_P2P4_Combo = new TGComboBox(Plot_P2P4_hf,-1,kHorizontalFrame | kSunkenFrame | kDoubleBorder | kOwnBackground);
	Plot_P2P4_Combo->Resize(UIS(120),UIS(22));
	for (int i = 0; i < fManager3D->GetThetaBins(); i++) {
	  char tmp[20];
	  sprintf(tmp, "%i) %.2f deg",i+1, fManager3D->GetTheta(i));
	  Plot_P2P4_Combo->AddEntry(tmp, i);
	}         
	Plot_P2P4_Combo->Select(0);
	Plot_P2P4_Combo->Connect("Selected(Int_t)", "PlotP2P4Frame", this, "PlotPoly(Int_t)");
	Plot_P2P4_hf->AddFrame(Plot_P2P4_Combo, new TGLayoutHints(kLHintsCenterX | kLHintsTop,UIS(4),UIS(4),UIS(1),0));
	
	// one angle forward button
	Plot_P2P4_GoThetaForward_button = new TGTextButton(Plot_P2P4_hf,">");
	Plot_P2P4_GoThetaForward_button->SetTextJustify(36);
	Plot_P2P4_GoThetaForward_button->SetMargins(0,0,0,0);
	Plot_P2P4_GoThetaForward_button->SetWrapLength(-1);
	Plot_P2P4_GoThetaForward_button->Resize(UIS(15),UIS(22));
	Plot_P2P4_GoThetaForward_button->Connect("Clicked()","PlotP2P4Frame",this,"PlotPoly(=-2)");
	Plot_P2P4_hf->AddFrame(Plot_P2P4_GoThetaForward_button, new TGLayoutHints(kLHintsLeft | kLHintsCenterX | kLHintsTop,UIS(1),0,UIS(1),0));

  AddFrame(Plot_P2P4_hf, new TGLayoutHints(kLHintsCenterX,UIS(2),UIS(2),UIS(2),UIS(5)));

  yMax.clear();
  yMin.clear();
	  
  P2theoVec.clear();
  P4theoVec.clear();
  
  Double_t cosT, P2, P4;
	   
      for (int i = 0; i < fManager3D->GetThetaBins(); i++) {
	P2hist.push_back(HistoHandler::getInstance()->exportLegendreP2hist(i));
	P4hist.push_back(HistoHandler::getInstance()->exportLegendreP4hist(i));
	
	P2hist[i]->GetYaxis()->SetTitle("Value of Legendre Polynome (red: P2, blue: P4)");
	P2hist[i]->GetYaxis()->SetTitleOffset(1.1);
	P2hist[i]->SetLineColor(2);
	P2hist[i]->SetLineWidth(2);
	
	P4hist[i]->GetYaxis()->SetTitle("Value of Legendre Polynome (red: P2, blue: P4)");
	P4hist[i]->GetYaxis()->SetTitleOffset(1.1);
	P4hist[i]->SetLineColor(4);
	P4hist[i]->SetLineWidth(2);
	
	cosT=cos(fManager3D->GetTheta(i)*3.141586/180.);
	
	P2=1.5*cosT*cosT-0.5;
	P4=(35.*pow(cosT,4) - 30.*pow(cosT,2) + 3.)/8.;
	
	P2theoVec.push_back(new TLine(P2hist[0]->GetXaxis()->GetXmin(),P2,P2hist[0]->GetXaxis()->GetXmax(),P2));
	P2theoVec.back()->SetLineColor(2);
	P2theoVec.back()->SetLineStyle(2);
	P2theoVec.back()->SetLineWidth(1);
	
	P4theoVec.push_back(new TLine(P2hist[0]->GetXaxis()->GetXmin(),P4,P2hist[0]->GetXaxis()->GetXmax(),P4));
	P4theoVec.back()->SetLineColor(4);
	P4theoVec.back()->SetLineStyle(2);
	P4theoVec.back()->SetLineWidth(1);
	
	yMin.push_back(P2hist[i]->GetMinimum());
	if(P4hist[i]->GetMinimum() < yMin[i]) yMin[i] = P4hist[i]->GetMinimum();
	if(P2 < yMin[i]) yMin[i] = P2;
	if(P4 < yMin[i]) yMin[i] = P4;
	
	yMax.push_back(P2hist[i]->GetMaximum());
	if(P4hist[i]->GetMaximum() > yMax[i]) yMax[i] = P4hist[i]->GetMaximum();
	if(P2 > yMax[i]) yMax[i] = P2;
	if(P4 > yMax[i]) yMax[i] = P4;
	
	if(yMin[i] > 0) yMin[i]*=0.95;
	else yMin[i]*=1.05;
	if(yMax[i] > 0) yMax[i]*=1.05;
	else yMax[i]*=0.95;
      }
      
  PlotPoly(0);
	
  MapSubwindows();    
  Layout();
  MapWindow();
}


PlotP2P4Frame::~PlotP2P4Frame(){
    SetCleanup(kDeepCleanup);
    Cleanup();
  
    P2hist.clear();
    P4hist.clear();
    
    yMax.clear();
    yMin.clear();
    
    P2theoVec.clear();
    P4theoVec.clear();
}


void PlotP2P4Frame::PlotPoly(int theta_bin){
	int sel=Plot_P2P4_Combo->GetSelected();
        
        if(theta_bin==-1){   //go back one angle
            if(sel>0){
                Plot_P2P4_Combo->Select(sel-1);
                return; //this calls this funtion again
            }
        }
        else if(theta_bin==-2){  //go forward one angle
            if(sel<fManager3D->GetThetaBins()-1){
                Plot_P2P4_Combo->Select(sel+1);
                return; //this calls this funtion again
            }
        }
        
       Plot_P2P4_canvas->cd();
    
  P2hist[sel]->Draw();
  P4hist[sel]->Draw("same");
  P2theoVec[sel]->Draw("same");
  P4theoVec[sel]->Draw("same");
  
  P2hist[sel]->GetYaxis()->SetRangeUser(yMin[sel], yMax[sel]);
  
  Plot_P2P4_canvas->Modified();
  Plot_P2P4_canvas->Update();
  
}

///....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....
///....oooOO0OOooo........      Plot Decay Function     ........oooOO0OOooo....
///....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

PlotDFuncFrame::PlotDFuncFrame(TGCompositeFrame* cont) : TGVerticalFrame(cont){
  
  fManager3D = FitManager3D::getInstance();
  
  dhist=NULL;
  
  fManager3D = FitManager3D::getInstance();
  sHandler = SessionHandler::getInstance();
  decayer = DecayHandler::getInstance();
  
  aDfunc=decayer->GetEmptyFunction(false);
   
  cont->AddFrame(this, new TGLayoutHints(kLHintsExpandX | kLHintsExpandY | kLHintsFillY | kLHintsFillX, 0,0,0,0)); 
        
        Plot_decay_embcanvas = new TRootEmbeddedCanvas("3D-Plot",this, UIS(200),UIS(400)); 
        AddFrame(Plot_decay_embcanvas, new TGLayoutHints(kLHintsExpandX|kLHintsFillX|kLHintsExpandY|kLHintsTop,0,0,0,0));
   
        Plot_decay_canvas = Plot_decay_embcanvas->GetCanvas();
        Plot_decay_canvas->SetBorderMode(0);
	
	TGHorizontalFrame* Plot_decay_chooseShape_hf = new TGHorizontalFrame(this,UIS(200),UIS(30),kHorizontalFrame | kFixedHeight);
	AddFrame(Plot_decay_chooseShape_hf, new TGLayoutHints(kLHintsExpandX|kLHintsFillX|kLHintsTop,0,0,0,0));
	
	//Decay function for what shape? (lineshape of interest / contaminant / ...)
                Plot_decay_chooseShape_combo = new TGComboBox(Plot_decay_chooseShape_hf, " Lineshape of Interest, unfed fraction");
                        
                char tmp_char[100];
                Plot_decay_chooseShape_combo->AddEntry(" Lineshape of Interest, unfed fraction", 1);
                Plot_decay_chooseShape_combo->Resize(UIS(235),UIS(22));
                
		Int_t LOIcount=0;
		for(unsigned int f=0; f<fManager3D->GetLOIFeeders()->size(); f++){
		    if(!(*(fManager3D->GetLOIFeeders()))[f].IsLongLived){
		      sprintf(tmp_char, "   LOI fed by feeder %i", f+1);
		      Plot_decay_chooseShape_combo->AddEntry(tmp_char, LOIcount+2);
		      LOIcount++;
		  
		      if((*(fManager3D->GetLOIFeeders()))[f].IsVisible){
			sprintf(tmp_char, " LOI feeding transition %i", f+1);
			Plot_decay_chooseShape_combo->AddEntry(tmp_char, LOIcount+2);
			LOIcount++;
		      }
		    }
		}
		
                int contCount=0;
		int feederCount=0;
                for(vector<ContaminantsStruct>::iterator c=fManager3D->GetContVec()->begin(); c < fManager3D->GetContVec()->end(); c++){
                        if((*c).ShortLived){
                              sprintf(tmp_char, " Cont. %i, unfed fraction", int(c-fManager3D->GetContVec()->begin())+1);
                              Plot_decay_chooseShape_combo->AddEntry(tmp_char, 2+LOIcount + contCount +feederCount);  
			      contCount++;
			
			      for(unsigned int f=0; f<(*c).FeederVec.size(); f++){
				if(!(*c).FeederVec[f].IsLongLived){
				    sprintf(tmp_char, "   Cont. %i fed by feeder %i",int(c-fManager3D->GetContVec()->begin())+1, f+1);
				    Plot_decay_chooseShape_combo->AddEntry(tmp_char, 1+LOIcount + contCount + feederCount+1);
				    feederCount++;
				}
				if((*c).FeederVec[f].IsVisible){
				    sprintf(tmp_char, "     Cont. %i feeding transition %i",int(c-fManager3D->GetContVec()->begin())+1, f+1);
				    Plot_decay_chooseShape_combo->AddEntry(tmp_char, 1+LOIcount + contCount + feederCount+1);
				    feederCount++;
				}
			      }
                        }          
			
                }       
                
                Plot_decay_chooseShape_combo->Connect("Selected(Int_t)", "PlotDFuncFrame", this, "UpdateDFuncPlot()");
                Plot_decay_chooseShape_hf->AddFrame(Plot_decay_chooseShape_combo, new TGLayoutHints(kLHintsTop|kLHintsCenterX,0,0,UIS(5),0));
                    
  MapSubwindows();    
  Layout();
  MapWindow();
  
  Plot_decay_chooseShape_combo->Select(1);   
  UpdateDFuncPlot();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void PlotDFuncFrame::UpdateDFuncPlot(){
  
  //decay function for what shape?
  int sel=Plot_decay_chooseShape_combo->GetSelected();
  
  char tmp_char[100]; 
  
  int parOffsetUnfed=fManager3D->GetNParsDet()+fManager3D->GetNParsBG();
  int parOffsetFed=parOffsetUnfed+fManager3D->GetNParsShapeShortLived() + fManager3D->GetNParsAngDist();
  Double_t unfedFraction=1;
  
  //calculate fraction of unfed decays
  Int_t add=0;
  if(sHandler->GetSInfoPointer()->FeedingInPercent){
      for(unsigned int i=0; i<fManager3D->GetLOIFeeders()->size(); i++){
	unfedFraction-=(fManager3D->GetStartPars())[parOffsetFed+add]/100;
	add+=(*(fManager3D->GetLOIFeeders()))[i].npars;
      }
  }
  
  if(sel==1){
      decayer->NoFeeder((fManager3D->GetStartPars())[parOffsetUnfed+2], (fManager3D->GetStartPars())[parOffsetUnfed+1]*unfedFraction, aDfunc);
      sprintf(tmp_char, "Decay function for Lineshape of Interest, unfed fraction");
  }
  else{   
      Int_t entrycount=1;
      for(unsigned int f=0; f<fManager3D->GetLOIFeeders()->size(); f++){
	  if(!(*(fManager3D->GetLOIFeeders()))[f].IsLongLived){
	    entrycount++;
	    if(sel==entrycount){
		sprintf(tmp_char, "Decay function for LOI fed by feeder %i", f+1);
		if(sHandler->GetSInfoPointer()->FeedingInPercent){
		  decayer->FeedDecay((fManager3D->GetStartPars())[parOffsetUnfed+1]*(fManager3D->GetStartPars())[parOffsetFed]/100., (fManager3D->GetStartPars())[parOffsetFed+1], (fManager3D->GetStartPars())[parOffsetUnfed+2], aDfunc);
		}
		else{
		  decayer->FeedDecay((fManager3D->GetStartPars())[parOffsetFed], (fManager3D->GetStartPars())[parOffsetFed+1], (fManager3D->GetStartPars())[parOffsetUnfed+2], aDfunc);
		}
		break;
	    }
	    if((*(fManager3D->GetLOIFeeders()))[f].IsVisible){
		entrycount++;
		if(sel==entrycount){
		    sprintf(tmp_char, "Decay function for LOI feeding transition %i", f+1);
		    if(sHandler->GetSInfoPointer()->FeedingInPercent){
		      decayer->NoFeeder((fManager3D->GetStartPars())[parOffsetFed+1], (fManager3D->GetStartPars())[parOffsetUnfed+1]*(fManager3D->GetStartPars())[parOffsetFed]/100., aDfunc);
		    }
		    else{
		      decayer->NoFeeder((fManager3D->GetStartPars())[parOffsetFed+1], (fManager3D->GetStartPars())[parOffsetFed], aDfunc);
		    }
		    break;
		}
	    }
	  }	
      }
      if(sel>entrycount){
	  for(vector<ContaminantsStruct>::iterator c=fManager3D->GetContVec()->begin(); c < fManager3D->GetContVec()->end(); c++){
		
		if((*c).ShortLived){
		    unfedFraction=1.;
		    if(sHandler->GetSInfoPointer()->FeedingInPercent){
			Int_t add=0;
			for(unsigned int i=0; i<(*c).FeederVec.size(); i++){
			  unfedFraction-=(*c).FeederVec[i].parlist.start[0]/100.;
			  add+=(*c).FeederVec[i].npars;
			}
		    }
		    entrycount++;
		    if(sel==entrycount){
			sprintf(tmp_char, "Decay function for contaminant %i, unfed fraction", int(c-fManager3D->GetContVec()->begin())+1);
			
			decayer->NoFeeder((*c).parlist.start[2], (*c).parlist.start[1]*unfedFraction, aDfunc);
			break;
		    }
		    for(unsigned int f=0; f<(*c).FeederVec.size(); f++){
			if(!(*c).FeederVec[f].IsLongLived){
			  entrycount++;
			    if(sel==entrycount){
				sprintf(tmp_char, "Decay function for contaminant %i fed by feeder %i", int(c-fManager3D->GetContVec()->begin())+1, f+1);
				if(sHandler->GetSInfoPointer()->FeedingInPercent){
				  decayer->FeedDecay((*c).parlist.start[1]*(*c).FeederVec[f].parlist.start[0]/100., (*c).FeederVec[f].parlist.start[1], (*c).parlist.start[2], aDfunc);
				}
				else{
				  decayer->FeedDecay((*c).FeederVec[f].parlist.start[0], (*c).FeederVec[f].parlist.start[1], (*c).parlist.start[2], aDfunc);
				}				
				break;
			    }	  
			    if((*c).FeederVec[f].IsVisible){
				entrycount++;
				if(sel==entrycount){
				    sprintf(tmp_char, "Decay function for contaminant %i feeding transition %i", int(c-fManager3D->GetContVec()->begin())+1, f+1);
				    if(sHandler->GetSInfoPointer()->FeedingInPercent){
				      decayer->NoFeeder((*c).FeederVec[f].parlist.start[1], (*c).parlist.start[1]*(*c).FeederVec[f].parlist.start[0]/100., aDfunc);
				    }
				    else{
				      decayer->NoFeeder((*c).FeederVec[f].parlist.start[1], (*c).FeederVec[f].parlist.start[0], aDfunc);
				    }
				    
				    break;
				}
			    }
			}	
		    }
		}
	  }
      }
  }
  
  Plot_decay_canvas->cd();
  
  if(dhist) delete dhist;
  dhist = HistoHandler::getInstance()->exportDecayFunc(aDfunc);
  dhist->SetStats(0);
  dhist->Draw();
  
  Plot_decay_canvas->SetLogy();
  
  Plot_decay_canvas->Modified();
  Plot_decay_canvas->Update();
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

PlotDFuncFrame::~PlotDFuncFrame(){
    SetCleanup(kDeepCleanup);
    Cleanup();
    if(dhist) delete dhist;
    delete aDfunc;
}
///....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....
///....oooOO0OOooo........         Plot CD hit pattern        ........oooOO0OOooo....
///....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

PlotHitPatFrame::PlotHitPatFrame(TGCompositeFrame* cont) : TGVerticalFrame(cont){
  
  fManager3D = FitManager3D::getInstance();
  sHandler = SessionHandler::getInstance();
  mReader = MatrixReader::getInstance();
  sInfo = sHandler->GetSInfoPointer();
  
   
  cont->AddFrame(this, new TGLayoutHints(kLHintsExpandX | kLHintsExpandY | kLHintsFillY | kLHintsFillX, 0,0,0,0)); 
  
  HitPatHist=NULL;
  gStyle = new TStyle();

  if((*sInfo).stop_file && string((*sInfo).stop_file)!="---"){
	gStyle->SetOptStat("111111");
	gStyle->SetPalette(1.);
	
	const Int_t NRGBs = 5;
	const Int_t NCont = 255;

	Double_t stops[NRGBs] = { 0.00, 0.34, 0.61, 0.84, 1.00 };
	Double_t red[NRGBs]   = { 0.00, 0.00, 0.87, 1.00, 0.51 };
	Double_t green[NRGBs] = { 0.00, 0.81, 1.00, 0.20, 0.00 };
	Double_t blue[NRGBs]  = { 0.51, 1.00, 0.12, 0.00, 0.00 };
	TColor::CreateGradientColorTable(NRGBs, stops, red, green, blue, NCont);
	gStyle->SetNumberContours(NCont);
	
	if(mReader->GetRecoilCondInfo()->size()){ // particle detectors defined
  
	    Plot_HitPat_embcanvas = new TRootEmbeddedCanvas("HitPattern",this, UIS(200),UIS(400)); 
	    AddFrame(Plot_HitPat_embcanvas, new TGLayoutHints(kLHintsExpandX|kLHintsFillX|kLHintsExpandY|kLHintsExpandY,0,0,0,0));
	
		Plot_HitPat_canvas = Plot_HitPat_embcanvas->GetCanvas();
		Plot_HitPat_canvas->SetBorderMode(0);
		
	}else{
	    TGLabel* NotAvailLabel = new TGLabel(this, "No particle detectors defined");
	    AddFrame(NotAvailLabel, new TGLayoutHints(kLHintsCenterX | kLHintsCenterY,0,0,0,0));
	}
	    
	// horizontal frame
        TGHorizontalFrame* Choose_recoilDet_hf = new TGHorizontalFrame(this,kHorizontalFrame);
             
	    // combo box
	    Choose_recoilDet_Combo = new TGComboBox(Choose_recoilDet_hf,-1,kHorizontalFrame | kSunkenFrame | kDoubleBorder | kOwnBackground);
	    Choose_recoilDet_Combo->Resize(UIS(160),UIS(22));
	    
	    for (int i = 0; i < (int) mReader->GetRecoilCondInfo()->size(); i++) {
	      char tmp[200];
	      if((*(mReader->GetRecoilCondInfo()))[i][0]==1) sprintf(tmp, "Det. # %i: Circular",i+1);
	      else sprintf(tmp, "Det. # %i: Rectangular",i+1);
	      
	      Choose_recoilDet_Combo->AddEntry(tmp, i);
	    }
	    if(mReader->GetRecoilCondInfo()->size()==0){
	      Choose_recoilDet_Combo->AddEntry(" --- ", -1);
	      Choose_recoilDet_Combo->Select(-1);
	      Choose_recoilDet_Combo->SetEnabled(kFALSE);
	    }
	      
	    Choose_recoilDet_Combo->Connect("Selected(Int_t)", "PlotHitPatFrame", this, "SelectDet(Int_t)");
	    Choose_recoilDet_hf->AddFrame(Choose_recoilDet_Combo, new TGLayoutHints(kLHintsCenterX | kLHintsTop,UIS(4),UIS(4),UIS(1),0));
	    
	    ExpButton = new TGRadioButton(Choose_recoilDet_hf,"Exp. Hit-Pattern");
	    ExpButton->SetState(kButtonUp);
	    ExpButton->Connect("Clicked()","PlotHitPatFrame",this,"SelectHisto(=1)");
	    if(mReader->GetRecoilCondInfo()->size()==0){ // no particle detectors defined
	      ExpButton->SetEnabled(kFALSE);
	    }
	    Choose_recoilDet_hf->AddFrame(ExpButton, new TGLayoutHints(kLHintsCenterX | kLHintsTop,UIS(20),0,0,0));
		    
	    SelectedButton = new TGRadioButton(Choose_recoilDet_hf,"Selected Traces Hit-Pattern");
	    SelectedButton->SetState(kButtonDown);
	    SelectedButton->Connect("Clicked()","PlotHitPatFrame",this,"SelectHisto(=2)");
	    if(mReader->GetRecoilCondInfo()->size()==0){ // no particle detectors defined
	      SelectedButton->SetEnabled(kFALSE);
	    }
	    Choose_recoilDet_hf->AddFrame(SelectedButton, new TGLayoutHints(kLHintsCenterX | kLHintsTop,0,0,0,0));
	    
	    
      AddFrame(Choose_recoilDet_hf, new TGLayoutHints(kLHintsCenterX | kLHintsBottom,UIS(2),UIS(2),0,UIS(2)));
      
      Choose_recoilDet_Combo->Select(0);
      
  }else{
    TGLabel* NotAvailLabel = new TGLabel(this, "No Stop-File specified");
    AddFrame(NotAvailLabel, new TGLayoutHints(kLHintsCenterX | kLHintsCenterY,0,0,0,0));
  } 
	    
  MapSubwindows();    
  Layout();
  MapWindow();
}

void PlotHitPatFrame::SelectDet(Int_t sel){
  if(ExpButton->IsDown()) PlotExp(sel);
  else PlotSel(sel);  
}


void PlotHitPatFrame::SelectHisto(Int_t opt){
  if(opt==1){
    ExpButton->SetState(kButtonDown);
    SelectedButton->SetState(kButtonUp);
    PlotExp(Choose_recoilDet_Combo->GetSelected());
  }else if(opt==2){
    ExpButton->SetState(kButtonUp);
    SelectedButton->SetState(kButtonDown);   
    PlotSel(Choose_recoilDet_Combo->GetSelected()); 
  }
}

void PlotHitPatFrame::PlotExp(Int_t id){
  
    if(HitPatHist) delete HitPatHist;
	 
    //iterator to the detector
    vector<vector<Double_t> >::iterator DetIt=mReader->GetRecoilCondInfo()->begin()+id;
    
    bool circular = ((*DetIt)[0]==1);
  
    //Histogram
    if((*(mReader->GetRecoilHitPatHists()))[id]){
      HitPatHist = new TH2F(*((TH2F*) (*(mReader->GetRecoilHitPatHists()))[id]));
    }else{
      double xMin, xMax, yMin, yMax;
      
      if(circular){
	yMin=(*DetIt)[2];
	yMax=(*DetIt)[3];
	if(yMin>yMax){
	  yMin=yMax;
	  yMax=(*DetIt)[2];
	}
	
	xMin=(*DetIt)[4];
	xMax=(*DetIt)[5];
	if(xMin>xMax){
	  xMin=xMax;
	  xMax=(*DetIt)[4];
	}
      }else{
	yMin=(*DetIt)[2];
	yMax=(*DetIt)[4];
	if(yMin>yMax){
	  yMin=yMax;
	  yMax=(*DetIt)[4];
	}
	
	xMin=(*DetIt)[3];
	xMax=(*DetIt)[5];
	if(xMin>xMax){
	  xMin=xMax;
	  xMax=(*DetIt)[3];
	}
      }
      HitPatHist = new TH2F("HitPat", "No exp. Hit-Pattern defined", 32, xMin, xMax, 32, yMin, yMax);
    }
    
    Plot_HitPat_canvas->cd();
    
    //show a projection if only one axis is used
    bool ShowProjection;
    TH1* ShownHisto;
    if((*(mReader->GetRecoilHitPatUseWhichAxis()))[id]==2){ //use x/phi only
      ShowProjection=true;
      ShownHisto = HitPatHist->ProjectionX();
    }else if((*(mReader->GetRecoilHitPatUseWhichAxis()))[id]==3){ //use y/theta only
      ShowProjection=true;
      ShownHisto = HitPatHist->ProjectionY();
    }else ShowProjection=false;
    
    if(ShowProjection) ShownHisto->Draw();
    else HitPatHist->Draw("COLZ");
    
    Plot_HitPat_canvas->Modified();
    Plot_HitPat_canvas->Update();
  
}

void PlotHitPatFrame::PlotSel(Int_t id){
  
    
    if(HitPatHist) delete HitPatHist;
    Double_t PI=4*atan2(1,1)/180; //to transform from degree to rad
    
    //iterator to the detector
    vector<vector<Double_t> >::iterator DetIt=mReader->GetRecoilCondInfo()->begin()+id;

    //iterator to the traces
    vector<vector<vector<Double_t> > >::iterator TraceIt=mReader->GetAcceptedTraces()->begin();
    TraceIt+=id;
    
    bool circular = ((*DetIt)[0]==1);
	    
    //Histogram
    double xMin, xMax, yMin, yMax;
    
    if((*(mReader->GetRecoilHitPatHists()))[id]){
      HitPatHist = new TH2F(*((TH2F*) (*(mReader->GetRecoilHitPatHists()))[id]));
      for(int x=1; x<=HitPatHist->GetNbinsX(); x++){
	for(int y=1; y<=HitPatHist->GetNbinsY(); y++){
	  HitPatHist->SetBinContent(x,y,0);
	  HitPatHist->SetBinError(x,y,0);
	}
      }
      yMin=HitPatHist->GetYaxis()->GetBinLowEdge(1);
      yMax=HitPatHist->GetYaxis()->GetBinUpEdge(HitPatHist->GetNbinsY());
      xMin=HitPatHist->GetXaxis()->GetBinLowEdge(1);
      xMax=HitPatHist->GetXaxis()->GetBinUpEdge(HitPatHist->GetNbinsX());
    }else{
      if(circular){
	yMin=(*DetIt)[2];
	yMax=(*DetIt)[3];
	if(yMin>yMax){
	  yMin=yMax;
	  yMax=(*DetIt)[2];
	}
	
	xMin=(*DetIt)[4];
	xMax=(*DetIt)[5];
	if(xMin>xMax){
	  xMin=xMax;
	  xMax=(*DetIt)[4];
	}
      }else{
	yMin=(*DetIt)[3];
	yMax=(*DetIt)[5];
	if(yMin>yMax){
	  yMin=yMax;
	  yMax=(*DetIt)[3];
	}
	
	xMin=(*DetIt)[2];
	xMax=(*DetIt)[4];
	if(xMin>xMax){
	  xMin=xMax;
	  xMax=(*DetIt)[2];
	}
      }
      HitPatHist = new TH2F("HitPat", "HitPat", 32, xMin, xMax, 32, yMin, yMax);
    }
    
    TVector3 HitVec;
    
    double thisPhi, vX, vY, vZ, theta, phi, scale;
    
    //Rotations to be applied to recoil vector for rectangular detector not perpendicular to the beam axis
    TRotation DetRotation;	//the full rotation matrix    
    if(!circular){
      //Rotate Coordinate System such that normal vector of the detector plane coincides with the z-axis
      DetRotation.RotateZ(-(*DetIt)[7]*PI);    //rotate by (-1) * detector phi
      DetRotation.RotateY(-(*DetIt)[6]*PI);    //rotate by (-1) * detector theta
      DetRotation.RotateZ((*DetIt)[7]*PI-(*DetIt)[8]*PI);  	//rotate by (-1) * rotation around detector plane rotation angle - phi
    }
    
    for(int i=0; i<int(TraceIt->size()); i++){
	  vX=(*TraceIt)[i][0];
	  vY=(*TraceIt)[i][1];
	  vZ=(*TraceIt)[i][2];
	  
	  if(circular){
	    vX+=(*DetIt)[7];
	    vY+=(*DetIt)[8];
	  }
	  
	  theta=(*TraceIt)[i][3]/PI;
	  phi=(*TraceIt)[i][4]/PI;
	  scale= (*TraceIt)[i][6];
	  
	  HitVec.SetXYZ(mReader->GetProposedBeamXPos()+scale*sin(theta*PI)*cos(phi*PI)-vX,
		      mReader->GetProposedBeamYPos()+scale*sin(theta*PI)*sin(phi*PI)-vY,
		      mReader->GetProposedTargetLongPos()+scale*cos(theta*PI)-vZ); 
	  
	  if(circular){
	    thisPhi=HitVec.Phi()/PI;
	    while(thisPhi>xMax){
	      thisPhi-=360.;
	    }
	    while(thisPhi<xMin){
	      thisPhi+=360.;
	    }
	    HitPatHist->Fill(thisPhi, HitVec.Theta()/PI);
	  }else{
	    //rotate recoil vector
	    HitVec*=DetRotation;
	    HitPatHist->Fill(HitVec.X(), HitVec.Y());
	  }
    }
    Plot_HitPat_canvas->cd();
    
    //show a projection if only one axis is used
    bool ShowProjection;
    TH1* ShownHisto;
    if((*(mReader->GetRecoilHitPatUseWhichAxis()))[id]==2){ //use x/phi only
      ShowProjection=true;
      ShownHisto = HitPatHist->ProjectionX();
    }else if((*(mReader->GetRecoilHitPatUseWhichAxis()))[id]==3){ //use y/theta only
      ShowProjection=true;
      ShownHisto = HitPatHist->ProjectionY();
    }else ShowProjection=false;
    
    if(ShowProjection) ShownHisto->Draw("hist"); //no error bars
    else HitPatHist->Draw("COLZ");
    
    Plot_HitPat_canvas->Modified();
    Plot_HitPat_canvas->Update();
}


PlotHitPatFrame::~PlotHitPatFrame(){
    SetCleanup(kDeepCleanup);
    Cleanup();
  
    if(HitPatHist) delete HitPatHist;
}
