/// ****************************************************************
/// ** FILE: GUIdialogs.cxx
/// ** defines classes for PopUp-Windows
/// **
/// ** author: Christian Stahl
/// **	   stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#include "GUIdialogs.h"
#include "uiscale.h"

ShowMessage::ShowMessage(const TGWindow *p, const TGWindow *main, char mess[]) : TGTransientFrame(p,main,UIS(500),UIS(350), kFixedSize){	    
	Connect("CloseWindow()","ShowMessage",this,"DontCallClose()");
	    
	TGVerticalFrame* Notify_frame = new TGVerticalFrame(this);
	AddFrame(Notify_frame, new TGLayoutHints(kLHintsCenterX|kLHintsCenterY|kLHintsExpandY|kLHintsExpandX,UIS(5),UIS(5),UIS(5),UIS(5)));
	   
		    TGLabel* Notify_TextLabel = new TGLabel(Notify_frame, mess);
		    Notify_TextLabel->SetTextJustify(kTextCenterX);
		    Notify_frame->AddFrame(Notify_TextLabel, new TGLayoutHints(kLHintsCenterY|kLHintsCenterX|kLHintsFillY,0,0,0,0));
		    
		    TGTextButton* Notify_button = new TGTextButton(Notify_frame, "    OK    ");
		    Notify_frame->AddFrame(Notify_button, new TGLayoutHints(kLHintsCenterX,UIS(3),UIS(3),UIS(5),UIS(5)));
		    Notify_button->Connect("Clicked()","ShowMessage",this,"CloseWindow()");
		    Notify_button->Resize(UIS(150), Notify_button->GetDefaultHeight());
		
	double xSize=UIS(250);
	if(Notify_TextLabel->GetWidth()+UIS(50)>xSize) xSize=Notify_TextLabel->GetWidth()+UIS(50);
	
	Resize(xSize, Notify_TextLabel->GetHeight()+UIS(60));
	
	// position relative to the parent's window
	CenterOnParent();
	SetWindowName("Please Note:");
	Layout();
	MapSubwindows();
	
	// position relative to the parent's window
	CenterOnParent();

	//window to foreground
	RaiseWindow();
	
	MapWindow();
	
    gClient->WaitFor(this);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

ShowMessage::~ShowMessage(){
	SetCleanup(kDeepCleanup);
     Cleanup();
}

///....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....
///....oooOO0OOooo........    Yes/No decision Window    ........oooOO0OOooo....
///....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

ShowYesNo::ShowYesNo(const TGWindow *p, const TGWindow *main, char mess[], bool &dec) : TGTransientFrame(p,main,UIS(500),UIS(350), kFixedSize){  

	Connect("CloseWindow()","ShowYesNo",this,"DontCallClose()");
	
	decision=&dec;
	
	Decision_TextLabel = new TGLabel(this, mess);
	Decision_TextLabel->SetTextJustify(kTextCenterY | kTextCenterX);
	AddFrame(Decision_TextLabel, new TGLayoutHints(kLHintsTop|kLHintsCenterX|kLHintsExpandY|kLHintsFillX|kLHintsFillY,UIS(10),UIS(10),0,0));
	
	Decision_button_frame = new TGHorizontalFrame(this);
		  
		  Decision_button_yes = new TGTextButton(Decision_button_frame, "Yes");
		  Decision_button_frame->AddFrame(Decision_button_yes, new TGLayoutHints(kLHintsBottom|kLHintsCenterX|kLHintsExpandX,0,UIS(5),0,0));
		  Decision_button_yes->Connect("Clicked()","ShowYesNo",this,"answer(=true)");
		  Decision_button_yes->Resize(UIS(100), Decision_button_yes->GetDefaultHeight());
		  
		  Decision_button_no = new TGTextButton(Decision_button_frame, "No");
		  Decision_button_frame->AddFrame(Decision_button_no, new TGLayoutHints(kLHintsBottom|kLHintsCenterX|kLHintsExpandX,UIS(5),0,0,0));
		  Decision_button_no->Connect("Clicked()","ShowYesNo",this,"answer(=false)");
		  Decision_button_no->Resize(UIS(100), Decision_button_no->GetDefaultHeight());
	
	AddFrame(Decision_button_frame, new TGLayoutHints(kLHintsCenterX|kLHintsExpandX|kLHintsBottom,UIS(20),UIS(20),0,UIS(10)));
	
	
	double xSize=UIS(300);
	if(Decision_TextLabel->GetWidth()+UIS(50)>xSize) xSize=Decision_TextLabel->GetWidth()+UIS(50);
	
	Resize(xSize, Decision_TextLabel->GetHeight()+UIS(80));    
	
	SetWindowName("What do you want?");
	Layout();
	MapSubwindows();
	
	// position relative to the parent's window
	CenterOnParent(TGTransientFrame::kTopRight);

	MapWindow();
  
	gClient->WaitFor(this);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

ShowYesNo::~ShowYesNo(){  
	SetCleanup(kDeepCleanup);
	Cleanup();
}

///....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....
///....oooOO0OOooo........	 Statement Window	 ........oooOO0OOooo....
///....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....


ShowStatement::ShowStatement(const TGWindow *p, const TGWindow *main, char mess[]) : TGTransientFrame(p,main,UIS(500),UIS(350), kFixedSize){	    
	   Connect("CloseWindow()","ShowStatement",this,"DontCallClose()");
	    
	   TGVerticalFrame* Notify_frame = new TGVerticalFrame(this);
	   AddFrame(Notify_frame, new TGLayoutHints(kLHintsCenterX|kLHintsCenterY|kLHintsExpandY|kLHintsExpandX,UIS(5),UIS(5),UIS(5),UIS(5)));
	   
		    TGLabel* Notify_TextLabel = new TGLabel(Notify_frame, mess);
		    Notify_TextLabel->SetTextJustify(kTextCenterX);
		    Notify_frame->AddFrame(Notify_TextLabel, new TGLayoutHints(kLHintsCenterY|kLHintsCenterX|kLHintsFillY,0,0,0,0));
		    
		
	double xSize=UIS(150);
	if(Notify_TextLabel->GetWidth()+UIS(50)>xSize) xSize=Notify_TextLabel->GetWidth()+UIS(50);
	
	Resize(xSize, Notify_TextLabel->GetHeight()+UIS(20));
	
	// position relative to the parent's window
	CenterOnParent();
	SetWindowName("Please Note:");
	Layout();
	MapSubwindows();
	
	// position relative to the parent's window
	CenterOnParent(TGTransientFrame::kTopRight);

	MapWindow();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

ShowStatement::~ShowStatement(){
     SetCleanup(kDeepCleanup);
     Cleanup();
}

///....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....
///....oooOO0OOooo........	    Fit Tracker	   ........oooOO0OOooo....
///....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....


FitTracker::FitTracker(const TGWindow *p, const TGWindow *main, Int_t TPar) : TGTransientFrame(p,main,UIS(500),UIS(450), kFixedSize){	    
	
	Connect("CloseWindow()","FitTracker",this,"DontCallClose()");
	
	fManager3D = FitManager3D::getInstance();
	sHandler = SessionHandler::getInstance();
	
	if(TPar<0) TrackPar=fManager3D->GetNParsAlignment() + fManager3D->GetNParsDet() + fManager3D->GetNParsBG() + 2;
	else TrackPar=TPar;
	
	TrackLength=50;
	NDF=fManager3D->GetNFitBins() - fManager3D->CountNFreePars();
	
	ParTrack = vector<Double_t> (TrackLength, fManager3D->GetStartPar(TrackPar));
	ChiTrack = vector<Double_t> (TrackLength, fManager3D->GetFCN()/NDF);
	
	char buff[100];
	sprintf(buff, "Parameter #%i", TrackPar+1);
	
	TrackHist = new TH1F("TrackHist", buff, TrackLength, -0.5, TrackLength+0.5);
	TrackHist->SetStats(0);
	TrackHist->SetLineColor(2);
	TrackHist->SetLineWidth(2);
	TrackHist->SetLabelSize(0.06, "Y");
	
	ChiHist = new TH1F("ChiHist", "ChiSq/NDF", TrackLength, -0.5, TrackLength+0.5);
	ChiHist->SetStats(0);
	ChiHist->SetLineColor(2);
	ChiHist->SetLineWidth(2);
	ChiHist->SetLabelSize(0.06, "Y");
	
	TGVerticalFrame *PlotVFrame = new TGVerticalFrame(this,UIS(103),UIS(78),kVerticalFrame);
	AddFrame(PlotVFrame, new TGLayoutHints(kLHintsExpandX | kLHintsFillX | kLHintsExpandY | kLHintsFillY));
	
		//Upper Canvas
	
		TRootEmbeddedCanvas* Track_embcanvas = new TRootEmbeddedCanvas("Par-Plot",PlotVFrame, UIS(200),UIS(400)); 
		PlotVFrame->AddFrame(Track_embcanvas, new TGLayoutHints(kLHintsExpandX|kLHintsFillX|kLHintsExpandY|kLHintsTop,0,0,0,UIS(5)));
		
		Track_canvas = Track_embcanvas->GetCanvas();
		Track_canvas->SetBorderMode(0);
		Track_canvas->SetGridy(1.);
		
		//Slider
		
		Hslider = new TGDoubleHSlider(PlotVFrame, 190, kDoubleScaleNo, -1, kHorizontalFrame);
                Hslider->Connect("PositionChanged()", "FitTracker", this, "SliderMoved()");
                Hslider->SetRange(0.,1.);
                Hslider->SetPosition(0.,1.);
		PlotVFrame->AddFrame(Hslider, new TGLayoutHints(kLHintsExpandX|kLHintsFillX|kLHintsTop,UIS(5),UIS(5),0,0));
		
		//Lower Canvas
	
		TRootEmbeddedCanvas* Chi_embcanvas = new TRootEmbeddedCanvas("Chi-Plot",PlotVFrame, UIS(200),UIS(400)); 
		PlotVFrame->AddFrame(Chi_embcanvas, new TGLayoutHints(kLHintsExpandX|kLHintsFillX|kLHintsExpandY|kLHintsTop,0,0,0,UIS(5)));
		
		Chi_canvas = Chi_embcanvas->GetCanvas();
		Chi_canvas->SetBorderMode(0);
		Chi_canvas->SetGridy(1.);
	
		TGHorizontalFrame* ChoosePar_hf = new TGHorizontalFrame(PlotVFrame);
		PlotVFrame->AddFrame(ChoosePar_hf, new TGLayoutHints(kLHintsCenterX|kLHintsTop,0,0,UIS(2),UIS(2)));
		
			ShowShapeCheck = new TGCheckButton(ChoosePar_hf, "Update Plot");
			if(fManager3D->GetShowShapeAtFit()) ShowShapeCheck->SetState(kButtonDown, kTRUE);
			else ShowShapeCheck->SetState(kButtonUp, kTRUE);
			ChoosePar_hf->AddFrame(ShowShapeCheck, new TGLayoutHints(kLHintsLeft|kLHintsCenterY,0,UIS(20),0,0));
			ShowShapeCheck->Connect("Clicked()","FitTracker",this,"ToggleShowShape()");
		
			TGLabel* ChoosePar_Label = new TGLabel(ChoosePar_hf, "Track parameter # ");
			ChoosePar_Label->SetTextJustify(kTextRight);
			ChoosePar_hf->AddFrame(ChoosePar_Label, new TGLayoutHints(kLHintsCenterY|kLHintsCenterX,0,0,0,0));
			
			
			TGComboBox* ChoosePar_Combo = new TGComboBox(ChoosePar_hf, -1,kHorizontalFrame | kSunkenFrame | kDoubleBorder | kOwnBackground);
                        ChoosePar_hf->AddFrame(ChoosePar_Combo, new TGLayoutHints(kLHintsCenterX|kLHintsCenterY,0,0,0,0));
			ChoosePar_Combo->AddEntry("auto", 0);
                        for (int i = 1; i <= fManager3D->GetNPars(); i++) {
			  sprintf(buff, "%i", i);
			  ChoosePar_Combo->AddEntry(buff, i);
			}
                        ChoosePar_Combo->Resize(UIS(50), UIS(22));
                        ChoosePar_Combo->Select(TPar+1);                      
                        ChoosePar_Combo->Connect("Selected(Int_t)", "FitTracker", this, "SetTrackPar(Int_t)");
			
			
			TGLabel* Sample_Label = new TGLabel(ChoosePar_hf, "Sample Length: ");
			Sample_Label->SetTextJustify(kTextRight);
			ChoosePar_hf->AddFrame(Sample_Label, new TGLayoutHints(kLHintsCenterY|kLHintsCenterX,UIS(20),0,0,0));
			
			Sample_number  = new TGNumberEntry(ChoosePar_hf, TrackLength, 1, -1, TGNumberFormat::kNESInteger, TGNumberFormat::kNEAPositive);
                        ChoosePar_hf->AddFrame(Sample_number, new TGLayoutHints(kLHintsTop|kLHintsLeft,0,UIS(3),0,0));
                        Sample_number->Resize(UIS(50), UIS(20));
                        Sample_number->Connect("ValueSet(Long_t)", "FitTracker", this, "SetSampleLength(Long_t)");
		
		//Canel-Button
		TGTextButton *CancelButton = new TGTextButton(PlotVFrame,"Cancel Fit");
		CancelButton->Connect("Clicked()","FitTracker",this,"CancelFit()");
		PlotVFrame->AddFrame(CancelButton, new TGLayoutHints(kLHintsLeft | kLHintsExpandX | kLHintsBottom,UIS(5),UIS(5),UIS(5),UIS(2)));
		
	FillHist();   
	
	Track_canvas->cd();
	TrackHist->Draw(); 
	
	Chi_canvas->cd();
	ChiHist->Draw();
	
	CenterOnParent();
	SetWindowName("Fit Tracker");
	Layout();
	MapSubwindows();
	
	// position relative to the parent's window
	CenterOnParent(TGTransientFrame::kTopRight);

	MapWindow();
  
	gSystem->ProcessEvents();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitTracker::ToggleShowShape(){
  fManager3D->SetShowShapeAtFit(ShowShapeCheck->IsDown());
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitTracker::SetTrackPar(Int_t p){
  Int_t newP=p-1;
  if(newP<0) TrackPar=fManager3D->GetNParsDet() + fManager3D->GetNParsBG() + 2;
  else TrackPar=newP;
  (*(sHandler->GetSInfoPointer())).TrackPar=newP;
  
  char buff[100];
  sprintf(buff, "Parameter #%i", TrackPar+1);
  TrackHist->SetTitle(buff);
  
  ParTrack = vector<Double_t> (TrackLength, fManager3D->GetStartPar(TrackPar));
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitTracker::SetSampleLength(Long_t len){
  Int_t newLen=Sample_number->GetNumber();
  
  while(newLen>int(ParTrack.size())){
    ParTrack.insert(ParTrack.begin(), ParTrack[0]);
    ChiTrack.insert(ChiTrack.begin(), ChiTrack[0]);
  }
  while(newLen<int(ParTrack.size())){
    ParTrack.erase(ParTrack.begin());
    ChiTrack.erase(ChiTrack.begin());
  }
  TrackLength=newLen;  
  TrackHist->SetBins(TrackLength, -0.5, TrackLength+0.5);
  ChiHist->SetBins(TrackLength, -0.5, TrackLength+0.5);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitTracker::FeedPars(Double_t* pars, Double_t chisq){
  ParTrack.erase(ParTrack.begin());
  ParTrack.push_back(pars[TrackPar]);
  
  ChiTrack.erase(ChiTrack.begin());
  ChiTrack.push_back(chisq/NDF);
  
  FillHist();
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitTracker::FillHist(){
  for(int i=0; i<TrackLength; i++){
    TrackHist->SetBinContent(i+1, ParTrack[i]);    
  } 
  
  for(int i=0; i<TrackLength; i++){
    ChiHist->SetBinContent(i+1, ChiTrack[i]);    
  } 
  
  Track_canvas->Modified();
  Track_canvas->Update();
  
  Chi_canvas->Modified();
  Chi_canvas->Update();
  
  
  gSystem->ProcessEvents();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitTracker::SliderMoved(){
  TrackHist->GetXaxis()->SetRange(Hslider->GetMinPosition()*(TrackLength+1)-0.5, Hslider->GetMaxPosition()*(TrackLength+1)-0.5);
  ChiHist->GetXaxis()->SetRange(Hslider->GetMinPosition()*(TrackLength+1)-0.5, Hslider->GetMaxPosition()*(TrackLength+1)-0.5);  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

FitTracker::~FitTracker(){
     delete TrackHist;
     delete ChiHist;
     SetCleanup(kDeepCleanup);
     Cleanup();
     fManager3D->FTrackerClosed();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitTracker::CancelFit(){
  fManager3D->SetCancelFit();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

///....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....
///....oooOO0OOooo........	    Fit Status         ........oooOO0OOooo....
///....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....


FitStatus::FitStatus(const TGWindow *p, const TGWindow *main, Int_t n_df) : TGTransientFrame(p,main,UIS(300),UIS(150), kFixedSize){	    
	
	Connect("CloseWindow()","FitStatus",this,"DontCallClose()");
	
	Counter=0;
	ndf=n_df;
	
	fManager3D = FitManager3D::getInstance();
	sHandler = SessionHandler::getInstance();
	
	TGVerticalFrame *StatusVFrame = new TGVerticalFrame(this,UIS(103),UIS(78),kVerticalFrame);
	AddFrame(StatusVFrame, new TGLayoutHints(kLHintsExpandX | kLHintsFillX | kLHintsExpandY | kLHintsFillY));
	
		StatusLabel = new TGLabel(StatusVFrame, "waiting for first function call..");
		StatusLabel->SetTextJustify(kTextCenterX);
		StatusLabel->SetTextFont(fClient->GetFont(UIFont("-*-helvetica-*-*-*-*-12-*-*-*-*-*-*-*"))->GetFontStruct());
		StatusVFrame->AddFrame(StatusLabel, new TGLayoutHints(kLHintsTop|kLHintsCenterX,0,0,UIS(10),0));
	
	
		//Toggle update plot
		ShowShapeCheck = new TGCheckButton(StatusVFrame, "Update Plot");
		if(fManager3D->GetShowShapeAtFit()) ShowShapeCheck->SetState(kButtonDown, kTRUE);
		else ShowShapeCheck->SetState(kButtonUp, kTRUE);
		StatusVFrame->AddFrame(ShowShapeCheck, new TGLayoutHints(kLHintsCenterX|kLHintsTop,0,0,UIS(10),0));
		ShowShapeCheck->Connect("Clicked()","FitStatus",this,"ToggleShowShape()");
			
		
		//Canel-Button
		TGTextButton *CancelButton = new TGTextButton(StatusVFrame,"Cancel Fit");
		CancelButton->Connect("Clicked()","FitStatus",this,"CancelFit()");
		StatusVFrame->AddFrame(CancelButton, new TGLayoutHints(kLHintsLeft | kLHintsExpandX | kLHintsBottom,UIS(5),UIS(5),UIS(5),UIS(2)));
	
	
	CenterOnParent();
	SetWindowName("Fit Status");
	Layout();
	MapSubwindows();
	
	// position relative to the parent's window
	CenterOnParent(TGTransientFrame::kTopRight);

	MapWindow();
	
// 	LastTime=time(NULL);
// 	FirstTime=LastTime;
 timer.Start();
  
	gSystem->ProcessEvents();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitStatus::Update(Double_t fcn){
  
  sprintf(msg, "Call #%i, best chiSq/ndf so far: %.3f", ++Counter, fcn/ndf);
  StatusLabel->SetText(msg);
  
  Layout();
  
  int nCalls=500;
  if(Counter%nCalls == 0){
      float ThisTime=timer.RealTime();
      timer.Start();
      sprintf(buff, "%i calls in %.1fs (%.1f calls/s)", nCalls, ThisTime, float(nCalls)/ThisTime);
      cout << buff << endl;
  }
  
  
  gSystem->ProcessEvents();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitStatus::ToggleShowShape(){
  fManager3D->SetShowShapeAtFit(ShowShapeCheck->IsDown());
}


//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

FitStatus::~FitStatus(){
//      CancelFit();
     SetCleanup(kDeepCleanup);
     Cleanup();
     fManager3D->FStatusClosed();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitStatus::CancelFit(){
  fManager3D->SetCancelFit();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....


///....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....
///....oooOO0OOooo........     Progress Bar Window	........oooOO0OOooo....
///....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....


ProgressWindow::ProgressWindow(const TGWindow *p, const TGWindow *main, char mess[], char IncType[], Double_t maxVal, Bool_t CanCancel) : TGTransientFrame(p,main,UIS(300),UIS(100), kFixedSize){	    
	   Connect("CloseWindow()","ProgressWindow",this,"DontCallClose()");
	   
	mReader=MatrixReader::getInstance();
	 
	Resize(UIS(300),UIS(100+mReader->GetNprojections()*30));
	
	ProgBar = new TGHProgressBar*[mReader->GetNprojections()];
	   
	MaximumVal=maxVal;
	CancelB=CanCancel;
	SendCancel=false;
	LastTime=time(NULL);
	FirstTime=LastTime;
	
	string lbl;
	lbl="%.0f ";
	lbl.append("/ ");
	lbl.append(stringify(maxVal));
	lbl.append(" ");
	lbl.append(IncType);
	
	ProgBar_frame = new TGVerticalFrame(this);
	AddFrame(ProgBar_frame, new TGLayoutHints(kLHintsCenterX|kLHintsCenterY|kLHintsExpandY|kLHintsExpandX,UIS(5),UIS(5),UIS(5),UIS(5)));
		
	  for(int n=0; n<mReader->GetNprojections(); n++){
	      ProgBar[n] = new TGHProgressBar(ProgBar_frame, TGProgressBar::kFancy, UIS(300));
	      ProgBar[n]->SetBarColor("lightblue");
	      ProgBar[n]->ShowPosition(kTRUE, kFALSE, const_cast<char*>(lbl.c_str()));	
	      ProgBar_frame->AddFrame(ProgBar[n], new TGLayoutHints(kLHintsExpandX|kLHintsCenterY,UIS(15),UIS(15),UIS(5),UIS(5)));
	      
	      ProgBar[n]->Reset();
	      ProgBar[n]->SetMin(0.);
	      ProgBar[n]->SetMax(MaximumVal);
	  }
	  
	  ETA_TextLabel = new TGLabel(ProgBar_frame, "initializing ...");
	  ETA_TextLabel->SetTextJustify(kTextLeft);
	  ProgBar_frame->AddFrame(ETA_TextLabel, new TGLayoutHints(kLHintsCenterY|kLHintsCenterX,0,0,0,0));
	  
	  if(CancelB){
	    Resize(UIS(300),UIS(150+mReader->GetNprojections()*30));
	    CancelButton = new TGTextButton(ProgBar_frame, "Cancel");
		ProgBar_frame->AddFrame(CancelButton, new TGLayoutHints(kLHintsCenterX|kLHintsFillX,UIS(3),UIS(3),UIS(5),UIS(5)));
		CancelButton->Connect("Clicked()","ProgressWindow",this,"CancelHit()");
		CancelButton->Resize(UIS(200), CancelButton->GetDefaultHeight());	    
	  }
	
	
	// position relative to the parent's window
	CenterOnParent();
	SetWindowName(mess);
	Layout();
	MapSubwindows();
	
	MapWindow();
	gSystem->ProcessEvents();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void ProgressWindow::CancelHit(){
  SendCancel=true;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

Bool_t ProgressWindow::Increment(Double_t status){
  
// 	ProgBar->Increment(status);
// 	if(time(NULL)-LastTime>1.){
// 	LastTime=time(NULL);
// 	RUNs=(LastTime-FirstTime);
// 	ETAs=RUNs*(MaximumVal/ProgBar->GetPosition()) -LastTime;
// 	ETAtimeH = ETAs/3600;
// 	ETAtimeM = ETAs/60 - ETAtimeH*60;
// 	ETAtimeS = ETAs%60;
// 	RUNtimeH = RUNs/3600;
// 	RUNtimeM = RUNs/60 - RUNtimeH*60;
// 	RUNtimeS = RUNs%60;
// 	sprintf(buff, "Running since:	%ih %im %is\nRemaining:	%ih %im %is", RUNtimeH, RUNtimeM, RUNtimeS, ETAtimeH, ETAtimeM, ETAtimeS);
// 	ETA_TextLabel->SetText(buff);
// 	Layout();
// 	}
// 	
// 	gSystem->ProcessEvents();
// 	
// 	return SendCancel;

return false;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

Bool_t ProgressWindow::SetStatus(Double_t* status){
  int nP=mReader->GetNprojections();
  
  Double_t sumEv=0;
  for(int n=0; n<nP; n++){
    sumEv+=status[n];
    ProgBar[n]->SetPosition(status[n]);
  }
  
  if(time(NULL)-LastTime>=1.){
      LastTime=time(NULL);
      RUNs=(LastTime-FirstTime);
      ETAs=RUNs*(nP*MaximumVal/sumEv -1);
      ETAtimeH = ETAs/3600;
      ETAtimeM = ETAs/60 - ETAtimeH*60;
      ETAtimeS = ETAs%60;
      RUNtimeH = RUNs/3600;
      RUNtimeM = RUNs/60 - RUNtimeH*60;
      RUNtimeS = RUNs%60;
      sprintf(buff, "Running since:	%ih %im %is\nRemaining:	%ih %im %is", RUNtimeH, RUNtimeM, RUNtimeS, ETAtimeH, ETAtimeM, ETAtimeS);
      ETA_TextLabel->SetText(buff);
      Layout();
  }
	
  gSystem->ProcessEvents();
	
  return SendCancel;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

ProgressWindow::~ProgressWindow(){
     SetCleanup(kDeepCleanup);
     Cleanup();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

///......oooOO0OOooo..........oooOO0OOooo..........oooOO0OOooo..........oooOO0OOooo....
///......oooOO0OOooo.Limit Parameters Window class.oooOO0OOooo..........oooOO0OOooo....
///......oooOO0OOooo..........oooOO0OOooo..........oooOO0OOooo..........oooOO0OOooo....

LimitPar::LimitPar(const TGWindow *p, const TGWindow *main, Int_t ParNo) : TGTransientFrame(p,main,UIS(450),UIS(125), kFixedSize){
    
   InitFriends();
   
   SelectedPar=ParNo;
	    
	   Limit_vf = new TGVerticalFrame(this);
	   AddFrame(Limit_vf, new TGLayoutHints(kLHintsCenterX|kLHintsCenterY,UIS(5),UIS(5),UIS(5),UIS(5)));
		     
		    Limit_hf2 = new TGHorizontalFrame(Limit_vf);
		    Limit_vf->AddFrame(Limit_hf2, new TGLayoutHints(kLHintsCenterX|kLHintsTop,0,0,UIS(10),0));
				
				Limit_HI=NULL;
				
			Limit_TextLabel2 = new TGLabel(Limit_hf2, "Lower Limit ");
				Limit_hf2->AddFrame(Limit_TextLabel2, new TGLayoutHints(kLHintsCenterY|kLHintsCenterX,0,0,0,0));
					  
				Limit_LO = new TGNumberEntryField(Limit_hf2, -1, fManager3D->GetRangeLO(ParNo), TGNumberFormat::kNESReal,TGNumberFormat::kNEAAnyNumber);
				Limit_hf2->AddFrame(Limit_LO, new TGLayoutHints(kLHintsCenterY|kLHintsCenterX,0,0,UIS(5),UIS(5)));
				Limit_LO->Resize(UIS(50), UIS(20));
				Limit_LO->SetAlignment(kTextLeft);
					  
				Limit_TextLabel3 = new TGLabel(Limit_hf2, "Upper Limit ");
				Limit_hf2->AddFrame(Limit_TextLabel3, new TGLayoutHints(kLHintsCenterY|kLHintsCenterX,UIS(15),0,0,0));
					  
				Limit_HI = new TGNumberEntryField(Limit_hf2, -1, fManager3D->GetRangeHI(ParNo), TGNumberFormat::kNESReal,TGNumberFormat::kNEAAnyNumber);
				Limit_hf2->AddFrame(Limit_HI, new TGLayoutHints(kLHintsTop|kLHintsCenterX,0,0,UIS(5),UIS(5)));
				Limit_HI->Resize(UIS(50), UIS(20));
				Limit_HI->SetAlignment(kTextLeft);
				
		    Limit_hf3 = new TGHorizontalFrame(Limit_vf, UIS(180), UIS(20), kFixedWidth);
		    Limit_vf->AddFrame(Limit_hf3, new TGLayoutHints(kLHintsCenterX|kLHintsCenterY,0,0,0,0));
						    
				TGTextButton* Limit_apply = new TGTextButton(Limit_hf3, "Apply");
				Limit_hf3->AddFrame(Limit_apply, new TGLayoutHints(kLHintsCenterX|kLHintsFillX,UIS(3),UIS(3),UIS(5),UIS(5)));
				Limit_apply->Connect("Clicked()","LimitPar",this, "Limit()");
				Limit_apply->Resize(UIS(200), Limit_apply->GetDefaultHeight());
				
				TGTextButton* Limit_cancel = new TGTextButton(Limit_hf3, "Cancel");
				Limit_hf3->AddFrame(Limit_cancel, new TGLayoutHints(kLHintsCenterX|kLHintsFillX,UIS(3),UIS(3),UIS(5),UIS(5)));
				Limit_cancel->Connect("Clicked()","LimitPar",this,"UnmapWindow()");
				Limit_cancel->Resize(UIS(200), Limit_cancel->GetDefaultHeight());
		
     // Resize(Limit_TextLabel->GetWidth()+UIS(50), Limit_TextLabel->GetHeight()+UIS(60));
	
	// position relative to the parent's window
	CenterOnParent();
	
	SetWindowName("Constrain Fit Parameters");
	Layout();
	MapSubwindows();
	MapWindow();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

LimitPar::~LimitPar(){
    SetCleanup(kDeepCleanup);
    Cleanup();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void LimitPar::InitFriends(){
  fManager3D = FitManager3D::getInstance();
  sHandler = SessionHandler::getInstance();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void LimitPar::Limit(){  
  if(SelectedPar>=0){
	fManager3D->RangePar(SelectedPar, Limit_LO->GetNumber(),  Limit_HI->GetNumber());
  }else{    
	new ShowMessage(fClient->GetRoot(), this, (char*) "No parameter selected");    
	UnmapWindow();
	return;
  }
//	     fManager3D->FreePar(Limit_parChoice->GetSelected());	   
	  
  
  UnmapWindow();
}

///......oooOO0OOooo..........oooOO0OOooo..........oooOO0OOooo..........oooOO0OOooo....
///......oooOO0OOooo..........	 Plot Window class	  ..........oooOO0OOooo....
///......oooOO0OOooo..........oooOO0OOooo..........oooOO0OOooo..........oooOO0OOooo....

PlotWindow::PlotWindow(const TGWindow *p, const TGWindow *main) : TGTransientFrame(p,main,UIS(600),UIS(450), kFixedSize){
  
	// position relative to the parent's window
	CenterOnParent();
	
	PlotSingle = new PlotSingleFrame(this);
	
	
	SetWindowName("Lineshape plot");
	Layout();
	MapSubwindows();
	MapWindow();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void PlotWindow::Update(bool CalcFCN){
    PlotSingle->UpdateHistos(CalcFCN);
    PlotSingle->SelectAngle(0);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

PlotWindow::~PlotWindow(){
//     delete PlotSingle;
    SetCleanup(kDeepCleanup);
    Cleanup();
}

///......oooOO0OOooo..........oooOO0OOooo..........oooOO0OOooo..........oooOO0OOooo....
///......oooOO0OOooo..........    Load Data Window class	..........oooOO0OOooo....
///......oooOO0OOooo..........oooOO0OOooo..........oooOO0OOooo..........oooOO0OOooo....

LoadDataWindow::LoadDataWindow(const TGWindow *p, const TGWindow *main, bool nSession, string* fName) : TGTransientFrame(p,main,UIS(600),UIS(500), kFixedSize){
	    
	// position relative to the parent's window
	CenterOnParent();
	
	LoadData = new LoadDataFrame(this, nSession, fName);
	
	
	SetWindowName("Load experimental data");
	Layout();
	MapSubwindows();
	MapWindow();
  
	gClient->WaitFor(this);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

LoadDataWindow::~LoadDataWindow(){
//     delete LoadDataSingle;
    SetCleanup(kDeepCleanup);
    Cleanup();
}
