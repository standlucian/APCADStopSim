/// ****************************************************************
/// ** FILE: GUIdataFrame.cxx
/// ** provides GUI for composing and loading experimental spectra
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#include "GUIdataFrame.h"
#include "uiscale.h"
#include "TKey.h"
#include "TObjString.h"
#include "TFolder.h"
#include <iomanip> 

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

LoadDataFrame::LoadDataFrame(TGCompositeFrame* cont, bool nSession, string* fName) : TGVerticalFrame(cont){
    
  DatFileNameAdd = fName;
  if(fName) *fName="";
  NewSession=nSession;
  motherFrame = cont;
  
  lastC1asc=1;
  lastC2asc=2;
  lastC3asc=3;
  lastC4asc=4;
  
  lastC1tv=2;
  lastC2tv=3;
  
  lastC1th1=2;
  lastC2th1=3;
  lastC3th1=4;
  
  lastC1th2=2;
  lastC2th2=1;
  lastC3th2=3;
  lastC4th2=4;
  
  CurEmax=-DBL_MAX;
  CurEmin=DBL_MAX;
  
  histo = HistoHandler::getInstance();     
  
  gClient->GetColorByName("#ffffff",whiteBGcolor);
  gClient->GetColorByName("#ffcc00",yellowBGcolor);
  gClient->GetColorByName("#cc3333",redBGcolor);
  gClient->GetColorByName("#339933",greenBGcolor);
  gClient->GetColorByName("#bbbbbb",grayBGcolor);
  
  InitFriends();
  
  cont->AddFrame(this, new TGLayoutHints(kLHintsExpandX | kLHintsExpandY | kLHintsFillY | kLHintsFillX, UIS(4),UIS(4),0,0));  
  
   // "Use ASCII file" group frame
   TGGroupFrame *ASCIIgFrame = new TGGroupFrame(this,"Use ASCII file",kHorizontalFrame);
   ASCIIgFrame->SetLayoutManager(new TGHorizontalLayout(ASCIIgFrame));
   AddFrame(ASCIIgFrame, new TGLayoutHints(kLHintsTop | kLHintsExpandX,UIS(2),UIS(2),UIS(2),UIS(2)));
   
        string tmp_string;
	      
	if(NewSession) tmp_string="---";
	else{
	  //show data filename without the path
	  tmp_string= (*sInfo).data_file;
	  unsigned int last_pos = tmp_string.find_last_of('/');
	  if(last_pos!=string::npos){
	    tmp_string = tmp_string.substr(last_pos+1, tmp_string.length());
	  }
	}
           
	TGLabel *ASCIIlabel = new TGLabel(ASCIIgFrame,const_cast<char*>(tmp_string.c_str()));   
	ASCIIgFrame->AddFrame(ASCIIlabel, new TGLayoutHints(kLHintsCenterX | kLHintsTop,UIS(2),UIS(2),UIS(8),0));
	      
	TGHorizontalFrame *ASCIIHFrame = new TGHorizontalFrame(ASCIIgFrame,UIS(60),UIS(26),kHorizontalFrame|kFixedWidth);
	ASCIIgFrame->AddFrame(ASCIIHFrame, new TGLayoutHints(kLHintsTop | kLHintsRight,0,UIS(5),0,0));
	      
	      TGTextButton *ASCIIloadButton = new TGTextButton(ASCIIHFrame,"Load");
 	      ASCIIloadButton->Connect("Clicked()","LoadDataFrame",this,"LoadFullASCII()");
	      ASCIIHFrame->AddFrame(ASCIIloadButton, new TGLayoutHints(kLHintsLeft | kLHintsExpandX | kLHintsTop,UIS(5),0,UIS(5),0));

   // "Compose experimental spectrum" group frame
   TGGroupFrame *ComposeGFrame = new TGGroupFrame(this,"Compose experimental spectrum",kHorizontalFrame);
   ComposeGFrame->SetLayoutManager(new TGVerticalLayout(ComposeGFrame));
   AddFrame(ComposeGFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsExpandY | kLHintsExpandX,UIS(2),UIS(2),0,0));
	
	// horizontal frame
	TGHorizontalFrame *ComposeHFrame = new TGHorizontalFrame(ComposeGFrame,UIS(294),UIS(78),kHorizontalFrame);
	ComposeGFrame->AddFrame(ComposeHFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsExpandY | kLHintsExpandX,0,0,0,0));
   
		// "Polar angle bins" group frame
		TGGroupFrame *AngleGFrame = new TGGroupFrame(ComposeHFrame,"Polar angle bins",kFixedWidth);
		AngleGFrame->SetLayoutManager(new TGVerticalLayout(AngleGFrame));
		AngleGFrame->Resize(UIS(150),UIS(563));
		ComposeHFrame->AddFrame(AngleGFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsExpandY,UIS(2),UIS(2),UIS(7),0));

			// horizontal frame
			TGHorizontalFrame *PolarButtonHFrame = new TGHorizontalFrame(AngleGFrame,UIS(100),UIS(26),kHorizontalFrame|kFixedWidth);
			AngleGFrame->AddFrame(PolarButtonHFrame, new TGLayoutHints(kLHintsTop | kLHintsExpandX,0,0,UIS(2),0));
			
				TGTextButton *PolarAddButton = new TGTextButton(PolarButtonHFrame,"Add");	
				PolarAddButton->Connect("Clicked()","LoadDataFrame",this,"AddAngle()");		
				PolarButtonHFrame->AddFrame(PolarAddButton, new TGLayoutHints(kLHintsCenterX | kLHintsTop | kLHintsExpandX,UIS(2),UIS(2),UIS(2),UIS(2)));
				
				PolarRemoveButton = new TGTextButton(PolarButtonHFrame,"Remove");	
				PolarRemoveButton->Connect("Clicked()","LoadDataFrame",this,"RemoveAngle()");		
				PolarButtonHFrame->AddFrame(PolarRemoveButton, new TGLayoutHints(kLHintsCenterX | kLHintsTop | kLHintsExpandX,UIS(2),UIS(2),UIS(2),UIS(2)));	
				PolarRemoveButton->SetEnabled(kFALSE);
				
			TGHorizontalFrame *PolarAngleHFrame = new TGHorizontalFrame(AngleGFrame,UIS(100),UIS(26),kHorizontalFrame|kFixedWidth);
			AngleGFrame->AddFrame(PolarAngleHFrame, new TGLayoutHints(kLHintsTop | kLHintsExpandX,0,0,0,0));
			
				SetThetaButton = new TGTextButton(PolarAngleHFrame,"Set angle");
				SetThetaButton->Connect("Clicked()","LoadDataFrame",this,"SetAngle()");	
				PolarAngleHFrame->AddFrame(SetThetaButton, new TGLayoutHints(kLHintsCenterX | kLHintsTop | kLHintsExpandX,UIS(2),UIS(2),UIS(2),UIS(2)));	
				
				SetThetaButton->SetEnabled(kFALSE);
				
				AngleVal = new TGTextEntry(PolarAngleHFrame, new TGTextBuffer(15),-1);
				PolarAngleHFrame->AddFrame(AngleVal, new TGLayoutHints(kLHintsRight|kLHintsCenterY,0,0,UIS(5),0));
				AngleVal->SetText("???");
				AngleVal->Resize(UIS(50), UIS(20));
				AngleVal->SetAlignment(kTextLeft);
				
			PlotSelectedButton = new TGTextButton(AngleGFrame,"Plot selected");
			PlotSelectedButton->Connect("Clicked()","LoadDataFrame",this,"PlotAngleSpec()");	
			AngleGFrame->AddFrame(PlotSelectedButton, new TGLayoutHints(kLHintsTop | kLHintsExpandX,UIS(2),UIS(2),UIS(2),UIS(2)));	
			PlotSelectedButton->SetEnabled(kFALSE);

			// list box
			PolarListBox = new TGListBox(AngleGFrame);
			AngleGFrame->AddFrame(PolarListBox, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsExpandY | kLHintsExpandX,0,0,UIS(5),0));
			PolarListBox->Connect("Selected(Int_t)", "LoadDataFrame", this, "AngleSelected(Int_t)");

		// "Gamma-ray spectra" group frame
		TGGroupFrame *SpectraGFrame = new TGGroupFrame(ComposeHFrame,"Gamma-ray spectra");
		SpectraGFrame->SetLayoutManager(new TGVerticalLayout(SpectraGFrame));
		ComposeHFrame->AddFrame(SpectraGFrame, new TGLayoutHints(kLHintsExpandX | kLHintsFillX | kLHintsExpandY,UIS(5),0,UIS(7),0));


		      // horizontal frame
		      TGHorizontalFrame *SpecTopHFrame = new TGHorizontalFrame(SpectraGFrame,UIS(294),UIS(78),kHorizontalFrame);
		      SpectraGFrame->AddFrame(SpecTopHFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(6),UIS(2)));

			      // vertical frame
			      TGVerticalFrame *SpecButtonVFrame = new TGVerticalFrame(SpecTopHFrame,UIS(103),UIS(78),kVerticalFrame);
			      SpecTopHFrame->AddFrame(SpecButtonVFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY));
				
				      SpecASCIIButton = new TGTextButton(SpecButtonVFrame,"Load from ASCII");
				      SpecASCIIButton->Connect("Clicked()","LoadDataFrame",this,"OpenASCII()");
				      SpecButtonVFrame->AddFrame(SpecASCIIButton, new TGLayoutHints(kLHintsCenterX | kLHintsTop | kLHintsExpandX,UIS(2),UIS(2),UIS(2),UIS(2)));
				      
				      LoadSPEButton = new TGTextButton(SpecButtonVFrame,"Load from .spe");
				      LoadSPEButton->Connect("Clicked()","LoadDataFrame",this,"OpenSPE()");
				      SpecButtonVFrame->AddFrame(LoadSPEButton, new TGLayoutHints(kLHintsCenterX | kLHintsTop | kLHintsExpandX,UIS(2),UIS(2),UIS(2),UIS(2)));
			      
				      SpecRootButton = new TGTextButton(SpecButtonVFrame,"Load from .root");
				      SpecRootButton->Connect("Clicked()","LoadDataFrame",this,"OpenROOT()");
				      SpecButtonVFrame->AddFrame(SpecRootButton, new TGLayoutHints(kLHintsCenterX | kLHintsTop | kLHintsExpandX,UIS(2),UIS(2),UIS(2),UIS(2)));
				      
			      // vertical frame
			      TGVerticalFrame *SpecCheckVFrame = new TGVerticalFrame(SpecTopHFrame,UIS(177),UIS(63),kVerticalFrame);
			      SpecTopHFrame->AddFrame(SpecCheckVFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(12),UIS(2),UIS(2),UIS(2)));
				      
				      dNfromFileCheck = new TGRadioButton(SpecCheckVFrame,"dN from data file");
				      SpecCheckVFrame->AddFrame(dNfromFileCheck, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
				      dNfromFileCheck->Connect("Clicked()","LoadDataFrame",this,"ToggleDN()");
				      dNfromFileCheck->SetState(kButtonDown);
				      dNfromFileCheck->SetEnabled(kFALSE);
				      
				      dNfromNCheck = new TGRadioButton(SpecCheckVFrame,"dN from sqrt(N)");
				      SpecCheckVFrame->AddFrame(dNfromNCheck, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
				      dNfromNCheck->Connect("Clicked()","LoadDataFrame",this,"ToggleDN()");
				      dNfromNCheck->SetState(kButtonUp);
				      dNfromNCheck->SetEnabled(kFALSE);
				
				      UseAngleButton = new TGTextButton(SpecCheckVFrame,"Use angle from Data");
				      UseAngleButton->Connect("Clicked()","LoadDataFrame",this,"UseDataAngles()");	
				      SpecCheckVFrame->AddFrame(UseAngleButton, new TGLayoutHints(kLHintsTop | kLHintsExpandX,UIS(2),UIS(2),UIS(7),UIS(2)));	
				      UseAngleButton->SetEnabled(kFALSE);

			SpecList_Can = new TGCanvas(SpectraGFrame, UIS(100), UIS(100), kFixedSize);
			SpectraGFrame->AddFrame(SpecList_Can, new TGLayoutHints(kLHintsExpandY | kLHintsExpandX));
			SpecListContainer  = new TGVerticalFrame(SpecList_Can->GetViewPort(),kVerticalFrame | kSunkenFrame,whiteBGcolor);
			SpecList_Can->SetContainer(SpecListContainer);
			
			// vertical frame
 			SpecListVFrame = new TGVerticalFrame(SpecListContainer ,UIS(504),UIS(435),kVerticalFrame | kSunkenFrame,whiteBGcolor);
 			SpecListContainer ->AddFrame(SpecListVFrame, new TGLayoutHints(kLHintsExpandX | kLHintsExpandY,UIS(2),UIS(2),UIS(2),0));
			
			// horizontal frame
			TGHorizontalFrame *DataActionHFrame = new TGHorizontalFrame(SpectraGFrame,UIS(294),UIS(78),kHorizontalFrame);
			SpectraGFrame->AddFrame(DataActionHFrame, new TGLayoutHints(kLHintsExpandX |  kLHintsTop,UIS(2),UIS(2),UIS(1),0));
			
			      TGTextButton *DeleteMarkedButton = new TGTextButton(DataActionHFrame,"Delete marked spectra");
			      DeleteMarkedButton->Connect("Clicked()","LoadDataFrame",this,"DeleteMarkedData()");
			      DataActionHFrame->AddFrame(DeleteMarkedButton, new TGLayoutHints(kLHintsCenterX | kLHintsTop | kLHintsExpandX,UIS(2),UIS(2),UIS(2),UIS(2)));
			      
			      TGTextButton *DeleteAllButton = new TGTextButton(DataActionHFrame,"Delete All spectra");
			      DeleteAllButton->Connect("Clicked()","LoadDataFrame",this,"DeleteAllData()");
			      DataActionHFrame->AddFrame(DeleteAllButton, new TGLayoutHints(kLHintsCenterX | kLHintsTop | kLHintsExpandX,UIS(2),UIS(2),UIS(2),UIS(2)));
		
	// horizontal frame
	TGHorizontalFrame *ButtonHFrame = new TGHorizontalFrame(ComposeGFrame,UIS(893),UIS(26),kHorizontalFrame);
	ComposeGFrame->AddFrame(ButtonHFrame, new TGLayoutHints(kLHintsLeft | kLHintsBottom | kLHintsExpandX,UIS(2),UIS(2),UIS(2),UIS(5)));
	
		TGLabel *RebinLabel = new TGLabel(ButtonHFrame, "Re-Binning:");
		RebinLabel->SetTextJustify(kTextCenterX);
		ButtonHFrame->AddFrame(RebinLabel, new TGLayoutHints(kLHintsLeft|kLHintsCenterY,0,0,UIS(2),UIS(2)));
		
		RebinVal = new TGNumberEntryField(ButtonHFrame, -1, 1, TGNumberFormat::kNESInteger,TGNumberFormat::kNEAPositive);
		ButtonHFrame->AddFrame(RebinVal, new TGLayoutHints(kLHintsLeft|kLHintsCenterY,UIS(4),UIS(8),0,0));
		RebinVal->Resize(UIS(20), UIS(20));
		RebinVal->SetAlignment(kTextCenterX);
	
		TGTextButton *OKButton = new TGTextButton(ButtonHFrame,"Export composition to ASCII and continue");
		OKButton->Connect("Clicked()","LoadDataFrame",this,"ComposeAndClose()");
		ButtonHFrame->AddFrame(OKButton, new TGLayoutHints(kLHintsCenterX | kLHintsCenterY | kLHintsExpandX,UIS(2),UIS(2),UIS(2),UIS(2)));
	      	
	// horizontal frame
	TGHorizontalFrame *ERangeHFrame = new TGHorizontalFrame(ComposeGFrame,UIS(893),UIS(26),kHorizontalFrame);
	ComposeGFrame->AddFrame(ERangeHFrame, new TGLayoutHints(kLHintsCenterX | kLHintsBottom,UIS(2),UIS(2),UIS(2),UIS(5)));
		
		TGLabel *lowerElabel = new TGLabel(ERangeHFrame, "Lower Energy for composed Spectrum:");
		lowerElabel->SetTextJustify(kTextCenterX);
		ERangeHFrame->AddFrame(lowerElabel, new TGLayoutHints(kLHintsCenterY|kLHintsCenterX|kLHintsFillY,0,0,0,0));
		
		lowerEval = new TGNumberEntryField(ERangeHFrame, -1, 0., TGNumberFormat::kNESReal,TGNumberFormat::kNEAAnyNumber);
		ERangeHFrame->AddFrame(lowerEval, new TGLayoutHints(kLHintsCenterX|kLHintsCenterY,UIS(4),UIS(4),0,0));
		lowerEval->Resize(UIS(50), UIS(20));
		lowerEval->SetAlignment(kTextLeft);
		
		TGLabel *upperElabel = new TGLabel(ERangeHFrame, "keV, Upper Energy:");
		upperElabel->SetTextJustify(kTextCenterX);
		ERangeHFrame->AddFrame(upperElabel, new TGLayoutHints(kLHintsCenterY|kLHintsCenterX|kLHintsFillY,0,0,0,0));
		
		upperEval = new TGNumberEntryField(ERangeHFrame, -1, 0., TGNumberFormat::kNESReal,TGNumberFormat::kNEAAnyNumber);
		ERangeHFrame->AddFrame(upperEval, new TGLayoutHints(kLHintsCenterX|kLHintsCenterY,UIS(4),UIS(4),0,0));
		upperEval->Resize(UIS(50), UIS(20));
		upperEval->SetAlignment(kTextLeft);
		
		TGLabel *upperElabel2 = new TGLabel(ERangeHFrame, "keV");
		upperElabel2->SetTextJustify(kTextCenterX);
		ERangeHFrame->AddFrame(upperElabel2, new TGLayoutHints(kLHintsCenterY|kLHintsCenterX|kLHintsFillY,0,0,0,0));
		
    //"Empty spectrum" entry in list of data-files
    dataFile thisDatFile;
    thisDatFile.fName="Empty spectrum";
    thisDatFile.fType=3;	//empty
    thisDatFile.tBins=1;
    DatFiles.push_back(thisDatFile);
    
    //dummy entry to the SpectraVec
    vector<vector<SpecEntry> > aFileDataVec;
    vector<SpecEntry> aDataEntry;
    aFileDataVec.push_back(aDataEntry);
    SpectraVec.push_back(aFileDataVec);
    
    UpdateDataEntry();
    
    MapSubwindows();    
    Layout();
    MapWindow();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

LoadDataFrame::~LoadDataFrame(){
    
    DataFileHFList.clear();
    DataFileLBList.clear();
    DataFileOPList.clear(); 
    DataFileDelList.clear(); 
    DataFilePlotList.clear();
    
    TheBinList.clear();
    DatFiles.clear();
    SpectraVec.clear();
  
    SetCleanup(kDeepCleanup);
    Cleanup();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void LoadDataFrame::InitFriends(){
  sHandler = SessionHandler::getInstance();
  sInfo = sHandler->GetSInfoPointer();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void LoadDataFrame::AddAngle(Double_t theta){
  AngleBin aBin;
  aBin.theta=theta;
  aBin.dNfromN=false;
  //create "opeartion" vector
  for(unsigned int i=0; i<SpectraVec.size(); i++){	//loop over the 'data' files
   //for each data file, create a vector with an integer entry for each angular bin in that file
   aBin.Op.push_back(vector<Int_t> (SpectraVec[i].size(), 2));    
  }
  
  TheBinList.push_back(aBin);
  
  SetThetaButton->SetEnabled(kTRUE);
  PlotSelectedButton->SetEnabled(kTRUE);
  dNfromNCheck->SetEnabled(kTRUE);
  dNfromFileCheck->SetEnabled(kTRUE);
  PolarRemoveButton->SetEnabled(kTRUE);
  
  BinComp aComparison;
  sort(TheBinList.begin(), TheBinList.end(), aComparison);
  UpdateAngleList();
  UpdateDataEntryOperation();
  PolarListBox->Select(0);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void LoadDataFrame::RemoveAngle(Int_t sel){
  if(TheBinList.size()==0) return;
  
  if(sel==-1){
    sel=PolarListBox->GetSelected();
  }
  
  if(sel>=int(TheBinList.size())) return;
  
  TheBinList.erase(TheBinList.begin()+sel);
  
  if(TheBinList.size()==0){
    SetThetaButton->SetEnabled(kFALSE);
    PlotSelectedButton->SetEnabled(kFALSE);
    dNfromNCheck->SetEnabled(kFALSE);
    dNfromFileCheck->SetEnabled(kFALSE);
    PolarRemoveButton->SetEnabled(kFALSE);
  }
  
  UpdateAngleList();
  UpdateDataEntryOperation();
  
}
//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void LoadDataFrame::UpdateAngleList(){
  PolarListBox->RemoveAll();
  char tmp[100];
  for(unsigned int i=0; i<TheBinList.size(); i++){ 
    if(TheBinList[i].theta!=-1000) sprintf(tmp, " %.2f deg", TheBinList[i].theta);
    else sprintf(tmp, " ???");
    PolarListBox->AddEntry(tmp, i);
    
  }
  
  MapSubwindows();    
  Layout();
  MapWindow();  
  
  PolarListBox->Select(TheBinList.size()-1);
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void LoadDataFrame::UpdateDataEntryOperation(){
  Int_t sel=PolarListBox->GetSelected();
  Int_t CountLines=0;
  
  if(TheBinList.size()>0){
      if(TheBinList[sel].dNfromN){
	dNfromNCheck->SetState(kButtonDown);
	dNfromFileCheck->SetState(kButtonUp);
      }else{
	dNfromNCheck->SetState(kButtonUp);
	dNfromFileCheck->SetState(kButtonDown);
      }
  }
    
  for(unsigned int i=0; i< DatFiles.size(); i++){
	for(int t=0; t<DatFiles[i].tBins; t++){
	    if(TheBinList.size()==0){
	      DataFileOPList[CountLines]->SetEnabled(kFALSE);
	      DataFileOPList[CountLines]->ChangeBackground(grayBGcolor);
	      DataFileOPList[CountLines]->SetText(" ");
	    }else{
		DataFileOPList[CountLines]->SetEnabled(kTRUE);
		if(TheBinList[sel].Op[i][t] == 2){	//ignore this spectrum
		  DataFileOPList[CountLines]->ChangeBackground(yellowBGcolor);
		  DataFileOPList[CountLines]->SetText("/");
		}else if(TheBinList[sel].Op[i][t] == 1){	//substract this spectrum
		  DataFileOPList[CountLines]->ChangeBackground(redBGcolor);
		  DataFileOPList[CountLines]->SetText("-");
		}else if(TheBinList[sel].Op[i][t] == 0){	//add this spectrum
		  DataFileOPList[CountLines]->ChangeBackground(greenBGcolor);
		  DataFileOPList[CountLines]->SetText("+");
		}
	    }
	    CountLines++;  
	}
  }
  MapSubwindows();    
  Layout();
  MapWindow();  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void LoadDataFrame::UpdateDataEntry(){
  Int_t sel=PolarListBox->GetSelected();
  string filename_string, angle_string, label_string;
  
   for(unsigned int i=0; i<DataFileHFList.size(); i++){
      DataFileHFList[i]->SetCleanup(kDeepCleanup);
      DataFileHFList[i]->Cleanup();
   }
   
   SpecListContainer->SetCleanup(kDeepCleanup);
   SpecListContainer->Cleanup();
   
  DataFileHFList.clear();
  DataFileHFList.clear();
  DataFileOPList.clear(); 
  DataFileDelList.clear(); 
  DataFilePlotList.clear();
  
  SpecListVFrame = new TGVerticalFrame(SpecListContainer ,UIS(504),UIS(435),kVerticalFrame | kSunkenFrame,whiteBGcolor);
  SpecListContainer ->AddFrame(SpecListVFrame, new TGLayoutHints(kLHintsExpandX | kLHintsExpandY,UIS(2),UIS(2),UIS(2),UIS(8)));
  
  if(sel!=-1){	//any angle defined already?
      if(TheBinList.size() && TheBinList[sel].dNfromN){
	dNfromNCheck->SetState(kButtonDown);
	dNfromFileCheck->SetState(kButtonUp);
      }else{
	dNfromNCheck->SetState(kButtonUp);
	dNfromFileCheck->SetState(kButtonDown);
      }
  }
  
  int last_pos;
  char command[100];
  bool AngleRead=false;
  
  for(unsigned int i=0; i< DatFiles.size(); i++){
	last_pos = DatFiles[i].fName.find_last_of('/');
	if(last_pos!=int(string::npos)){
	    filename_string = DatFiles[i].fName.substr(last_pos+1, DatFiles[i].fName.length());
	}else filename_string=DatFiles[i].fName;
		
	for(int t=0; t<DatFiles[i].tBins; t++){
	    last_pos = DatFiles[i].content.find_last_of('t');
	    if(last_pos!=int(string::npos)){	//was the angle read?
		    angle_string=stringify(int(SpectraVec[i][t][0].t*10+0.5)/10.); //round to one floating point digit
		    angle_string.append("deg");
		    AngleRead=true;
	    }else angle_string="";
	    	    
	    label_string=filename_string+" "+angle_string+" "+DatFiles[i].content;
	    
	    // create entry for the data file in the list
	    DataFileHFList.push_back(new TGHorizontalFrame(SpecListVFrame,UIS(504),UIS(15),kHorizontalFrame,whiteBGcolor));
	    SpecListVFrame->AddFrame(DataFileHFList.back(), new TGLayoutHints(kLHintsFillX|kLHintsExpandX|kLHintsTop,UIS(3),UIS(3),UIS(2),0));
	    
	    DataFileOPList.push_back(new TGTextButton(DataFileHFList.back(), " "));
	    DataFileHFList.back()->AddFrame(DataFileOPList.back(), new TGLayoutHints(kLHintsLeft,0,UIS(3),0,0));
	    
	    sprintf(command, "ToggleOperation(=%i, %i)", i, t);
	    DataFileOPList.back()->Connect("Clicked()","LoadDataFrame",this, command);
	    if(TheBinList.size()==0){
	      DataFileOPList.back()->SetEnabled(kFALSE);
	      DataFileOPList.back()->ChangeBackground(grayBGcolor);
	      DataFileOPList.back()->SetText(" ");
	    }else{
		DataFileOPList.back()->SetEnabled(kTRUE);
		if(TheBinList[sel].Op[i][t] == 2){	//ignore this spectrum
		  DataFileOPList.back()->ChangeBackground(yellowBGcolor);
		  DataFileOPList.back()->SetText("/");
		}else if(TheBinList[sel].Op[i][t] == 1){	//substract this spectrum
		  DataFileOPList.back()->ChangeBackground(redBGcolor);
		  DataFileOPList.back()->SetText("-");
		}else if(TheBinList[sel].Op[i][t] == 0){	//add this spectrum
		  DataFileOPList.back()->ChangeBackground(greenBGcolor);
		  DataFileOPList.back()->SetText("+");
		}
	    }
	    
	    if(i>0){ //not for the "empty spectrum" entry
	      DataFileDelList.push_back(new TGCheckButton(DataFileHFList.back(), "X"));
	      DataFileHFList.back()->AddFrame(DataFileDelList.back(), new TGLayoutHints(kLHintsRight,0,UIS(3),0,0));
	    
	      DataFilePlotList.push_back(new TGTextButton(DataFileHFList.back(), "plot"));
	      DataFileHFList.back()->AddFrame(DataFilePlotList.back(), new TGLayoutHints(kLHintsLeft,0,UIS(3),0,0));
	      sprintf(command, "PlotOneSpec(=%i, %i)", i, t);
	      DataFilePlotList.back()->Connect("Clicked()","LoadDataFrame",this, command);
	    }else{	//"define" button for the empty spectrum	      
	      TGTextButton* EmptySpecDefineButton(new TGTextButton(DataFileHFList.back(), "define"));
	      DataFileHFList.back()->AddFrame(EmptySpecDefineButton, new TGLayoutHints(kLHintsLeft,0,UIS(3),0,0));
	      EmptySpecDefineButton->Connect("Clicked()","LoadDataFrame",this, "DefineEmpty()");
	    }
	    
	    DataFileLBList.push_back(new TGLabel(DataFileHFList.back(),const_cast<char*>(label_string.c_str()),TGLabel::GetDefaultGC()(),TGLabel::GetDefaultFontStruct(),kChildFrame,whiteBGcolor));
	    DataFileHFList.back()->AddFrame(DataFileLBList.back(), new TGLayoutHints(kLHintsLeft,0,0,UIS(4),0));
		
	}
  }
  
  if(AngleRead){	//polar angles specified in data files?
     UseAngleButton->SetEnabled(kTRUE);
  }else{
    UseAngleButton->SetEnabled(kFALSE);
  }
  
  MapSubwindows();    
  Layout();
  MapWindow();  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void LoadDataFrame::ToggleDN(){
  Int_t sel=PolarListBox->GetSelected();
  
  if(TheBinList[sel].dNfromN){
    TheBinList[sel].dNfromN = false;
    dNfromNCheck->SetState(kButtonUp);
    dNfromFileCheck->SetState(kButtonDown);
  }else{
    TheBinList[sel].dNfromN = true;
    dNfromNCheck->SetState(kButtonDown);
    dNfromFileCheck->SetState(kButtonUp);
  }
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void LoadDataFrame::ToggleOperation(Int_t datafile, Int_t tBin){
  
  Int_t angle=PolarListBox->GetSelected();
  
  if(angle!=-1){	//an angle is selected
      TheBinList[angle].Op[datafile][tBin]++;
      if(TheBinList[angle].Op[datafile][tBin]>2) TheBinList[angle].Op[datafile][tBin]=0;
      
      //empty spectrum cannot be subtracted:
      if(datafile==0 && TheBinList[angle].Op[datafile][tBin]==1) TheBinList[angle].Op[datafile][tBin]=2;
      
      UpdateDataEntryOperation();  
  }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void LoadDataFrame::UseDataAngles(){
 vector<Int_t> FilesWithAngles;
 Int_t last_pos;
 
 //collect all angles given in the data files and add them to the bin list
 for(unsigned int i=1; i< DatFiles.size(); i++){ //don't searach the empty spectrum entry
	last_pos = DatFiles[i].content.find_last_of('t');
	if(last_pos!=int(string::npos)){	//was the angle read?
	    FilesWithAngles.push_back(i);
	    for(int t=0; t<DatFiles[i].tBins; t++){
		    AddAngle(SpectraVec[i][t][0].t);
	    }
	}
 }
 
 //erase double entries in the angle bin list
 if(TheBinList.size()>=2){
  for(unsigned int i=0; i<TheBinList.size()-1; i++){
    while(TheBinList.size()>(i+1) && TheBinList[i].theta==TheBinList[i+1].theta){
      RemoveAngle(i+1);
    }
  }
 }
  
  //assigne the spectra to the angles
  for(unsigned int i=0; i<FilesWithAngles.size(); i++){
    for(int t=0; t<DatFiles[FilesWithAngles[i]].tBins; t++){
	  //find index of entry in the polar angle bin list corresponding to the angle of the spectrum
	  for(unsigned int b=0; b<TheBinList.size(); b++){
	    if(TheBinList[b].theta==SpectraVec[FilesWithAngles[i]][t][0].t){
	      TheBinList[b].Op[FilesWithAngles[i]][t]=0;
	      break;
	    }
	  }
	  
	  
    }
  }
  UpdateDataEntryOperation();  
 
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void LoadDataFrame::DeleteMarkedData(){
  Int_t CountLines=0;
  vector<Int_t> DatDelVec;		      
  vector<Int_t> TBinDelVec;
  for(unsigned int i=1; i< DatFiles.size(); i++){
	for(int t=0; t<DatFiles[i].tBins; t++){
	    if(DataFileDelList[CountLines]->IsDown()){
	      DatDelVec.insert(DatDelVec.begin(), i);
	      TBinDelVec.insert(TBinDelVec.begin(), t);	      
	    }
	    CountLines++;  
	}
  }
  
  for(unsigned int i=0; i<DatDelVec.size(); i++){
    DelOneSpec(DatDelVec[i], TBinDelVec[i]);
  }
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void LoadDataFrame::DeleteAllData(){
   
   while(DatFiles.size() > 1) DatFiles.pop_back();
   while(SpectraVec.size()>1) SpectraVec.pop_back();
/*   DatFiles.clear();
   SpectraVec.clear();*/
   for(unsigned int i=1; i<TheBinList.size(); i++){
     TheBinList[i].Op.clear();
   }
   
   UpdateDataEntry();
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void LoadDataFrame::DelOneSpec(Int_t datafile, Int_t tBin){
   DatFiles[datafile].tBins--;
   if(DatFiles[datafile].tBins==0){
     DatFiles.erase(DatFiles.begin()+datafile);
   }
 
   SpectraVec[datafile].erase(SpectraVec[datafile].begin()+tBin);
   if(SpectraVec[datafile].size()==0) SpectraVec.erase(SpectraVec.begin()+datafile);
   
   //update the "operation" vector of each angle object
   for(unsigned int i=0; i<TheBinList.size(); i++){
     TheBinList[i].Op[datafile].erase(TheBinList[i].Op[datafile].begin()+tBin);
     if(TheBinList[i].Op[datafile].size()==0) TheBinList[i].Op.erase(TheBinList[i].Op.begin()+datafile);
   }
   
   UpdateDataEntry();
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void LoadDataFrame::SetAngle(){
  Int_t sel=PolarListBox->GetSelected();
  string AngleNum=stringify(AngleVal->GetDisplayText());
  Double_t newVal;
  istringstream isst;
  isst.str(AngleNum);
  isst >> newVal;
  TheBinList[sel].theta= newVal;
  BinComp aComparison;
  sort(TheBinList.begin(), TheBinList.end(), aComparison);
  UpdateAngleList();
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void LoadDataFrame::AngleSelected(Int_t sel){
  char buff[50];
  if(TheBinList[sel].theta==-1000) sprintf(buff, "???");
  else sprintf(buff, "%.1f", TheBinList[sel].theta);
  AngleVal->SetText(buff);
  
  UpdateDataEntryOperation();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void LoadDataFrame::LoadFullASCII(){  
   const char *filetypes[] = { "SPC spectra",    "*.spc",
		               "All files",     "*",
		               0,               0 };
   string tmp_string;
   TGFileInfo fi;
   fi.fFileTypes = filetypes;
   fi.fIniDir    = StrDup(sHandler->GetCWD());
   new TGFileDialog(fClient->GetRoot(), this, kFDOpen, &fi);
   if(fi.fFilename){
       tmp_string = string(fi.fFilename);
   }else{
     return;
   }
   
   LoadFullASCIIfromFile(tmp_string);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void LoadDataFrame::LoadFullASCIIfromFile(string fileName){  
   if(NewSession){
     if(DatFileNameAdd) *DatFileNameAdd = fileName;
     reinterpret_cast<TGTransientFrame*>(motherFrame)->CloseWindow();
   }else{   
      sprintf((*sInfo).data_file, "%s", fileName.c_str());
      
      int last_pos = fileName.find_last_of('/');
	  if(last_pos!=int(string::npos)){
	      fileName = fileName.substr(last_pos+1, fileName.length());
	  }
	  
      sHandler->GetRApp()->GetSesWin()->SetDataFileLabel(const_cast<char*>(fileName.c_str()));
	  
      sHandler->AutoSave(); 
      sHandler->Load(sHandler->GetAutosaveLoc(),0, true);
      sHandler->GetRApp()->GetSesWin()->InitFriends();
      InitFriends();
   }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void LoadDataFrame::DefineEmpty(){
  bool changed;
  new DefineEmptyWindow(fClient->GetRoot(), this, &DatFiles, &SpectraVec, &changed);
  
  if(changed && SpectraVec[0][0].size()>2){
	CurEmin=SpectraVec[0][0][0].E;
	lowerEval->SetNumber(CurEmin);
	
	CurEmax=SpectraVec[0][0].back().E + SpectraVec[0][0][1].E-SpectraVec[0][0][0].E;
	upperEval->SetNumber(CurEmax);    
  }
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void LoadDataFrame::OpenASCII(){
   const char *filetypes[] = { "SPC spectra",    "*.spc",
		               "All files",     "*",
		               0,               0 };
  
   string tmp_string;
   vector<string> fNameVec;
   bool FoundFileName = false;
   TGFileInfo fi;
   fi.fFileTypes = filetypes;
   fi.fIniDir    = StrDup(sHandler->GetCWD());
   new TGFileDialog(fClient->GetRoot(), this, kFDOpen, &fi);
   
   if (fi.fMultipleSelection && fi.fFileNamesList) {
	TObjString *el;
	TIter next(fi.fFileNamesList);
	while ((el = (TObjString *) next())) {	 
		fNameVec.push_back(string(el->GetString()));
		FoundFileName=true;
	}
   }else if (fi.fFilename) {
	tmp_string = string(fi.fFilename);
	fNameVec.push_back(tmp_string);
	FoundFileName=true;
   }
   
   if(!FoundFileName){
     return;
   }
   
   //ask for file syntax
   Int_t C1_choice=lastC1asc;
   Int_t C2_choice=lastC2asc;
   Int_t C3_choice=lastC3asc;
   Int_t C4_choice=lastC4asc;
  
   new ASCIIdefWindow(fClient->GetRoot(), this, &C1_choice, &C2_choice, &C3_choice, &C4_choice);
   
   lastC1asc=C1_choice;
   lastC2asc=C2_choice;
   lastC3asc=C3_choice;
   lastC4asc=C4_choice;
   
   for(unsigned int i=0; i<fNameVec.size(); i++){
     ReadASCIIaction(fNameVec[i]);
   }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void LoadDataFrame::ReadASCIIaction(string fileName){
  
      
   SpectraVec.push_back(ReadASCII(fileName));
   
   dataFile thisDatFile;
   thisDatFile.fName=fileName;
   thisDatFile.fType=0;	//ASCII
   thisDatFile.tBins=SpectraVec.back().size();
   
   //remember the content of the data (whats in it? energy, angle, bin-content....)
   string cont="'";
   switch(lastC1asc){
     case 1:{
       cont.append("t"); 
       break;
     }
     case 2: {
       cont.append("E"); 
       break;
     }
     case 3:{
       cont.append("N"); 
       break;
     }
     case 4:{
       cont.append("dN"); 
       break;
     }
     case 5:{
       cont.append("dN^2"); 
       break;
     }
   }
   
   switch(lastC2asc){
     case 1:{
       if(cont!="'") cont.append(":");
       cont.append("t"); 
       break;
     }
     case 2: {
       if(cont!="'") cont.append(":");
       cont.append("E"); 
       break;
     }
     case 3:{
       if(cont!="'") cont.append(":");
       cont.append("N"); 
       break;
     }
     case 4:{
       if(cont!="'") cont.append(":");
       cont.append("dN"); 
       break;
     }
     case 5:{
       if(cont!="'") cont.append(":");
       cont.append("dN^2"); 
       break;
     }
   }
   
   switch(lastC3asc){
     case 1:{
       if(cont!="'") cont.append(":");
       cont.append("t"); 
       break;
     }
     case 2: {
       if(cont!="'") cont.append(":");
       cont.append("E"); 
       break;
     }
     case 3:{
       if(cont!="'") cont.append(":");
       cont.append("N"); 
       break;
     }
     case 4:{
       if(cont!="'") cont.append(":");
       cont.append("dN"); 
       break;
     }
     case 5:{
       if(cont!="'") cont.append(":");
       cont.append("dN^2"); 
       break;
     }
   }
   
   switch(lastC4asc){
     case 1:{
       if(cont!="'") cont.append(":");
       cont.append("t"); 
       break;
     }
     case 2: {
       if(cont!="'") cont.append(":");
       cont.append("E"); 
       break;
     }
     case 3:{
       if(cont!="'") cont.append(":");
       cont.append("N"); 
       break;
     }
     case 4:{
       if(cont!="'") cont.append(":");
       cont.append("dN"); 
       break;
     }
     case 5:{
       if(cont!="'") cont.append(":");
       cont.append("dN^2"); 
       break;
     }
   }
   
   cont.append("'");
   
   thisDatFile.content = cont;
   
   DatFiles.push_back(thisDatFile);
   
   //update the "operation" vector of each angle object
   for(unsigned int i=0; i<TheBinList.size(); i++){
     TheBinList[i].Op.push_back(vector<Int_t> (SpectraVec.back().size(), 2));
   }
     
   
   UpdateDataEntry();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

vector<vector<SpecEntry> > LoadDataFrame::ReadASCII(string FileName){
   
   Double_t* Col1;
   Double_t* Col2;
   Double_t* Col3;
   Double_t* Col4;
   
   Double_t En=0;
   Double_t theta=0;
   Double_t N=0;
   Double_t dN=0;
   Double_t dN2=0;
   Double_t dummy=0;
   
   switch(lastC1asc){
     case 1: Col1=&theta; break;
     case 2: Col1=&En; break;
     case 3: Col1=&N; break;
     case 4: Col1=&dN; break;
     case 5: Col1=&dN2; break;
     default: Col1=&dummy; break;
   }
   
   switch(lastC2asc){
     case 1: Col2=&theta; break;
     case 2: Col2=&En; break;
     case 3: Col2=&N; break;
     case 4: Col2=&dN; break;
     case 5: Col2=&dN2; break;
     default: Col2=&dummy; break;
   }
   
   switch(lastC3asc){
     case 1: Col3=&theta; break;
     case 2: Col3=&En; break;
     case 3: Col3=&N; break;
     case 4: Col3=&dN; break;
     case 5: Col3=&dN2; break;
     default: Col3=&dummy; break;
   }
   
   switch(lastC4asc){
     case 1: Col4=&theta; break;
     case 2: Col4=&En; break;
     case 3: Col4=&N; break;
     case 4: Col4=&dN; break;
     case 5: Col4=&dN2; break;
     default: Col4=&dummy; break;
   }
     
   ifstream fi; 
   fi.open(const_cast<char*>(FileName.c_str())); // data file
        
   istringstream isst;// (stringstream::in | stringstream::out); 
   string OneLine;
   vector<SpecEntry> dataspec;
   SpecEntry tempdata;
  
    while(!fi.eof()){
        getline(fi, OneLine);
        if(!OneLine.empty() && !(OneLine[0] == '#')){   //drop empty lines and comments marked with #
          isst.str(OneLine);
          tempdata.dN=0;
           isst >> *Col1 >> *Col2 >> *Col3 >> *Col4;
	  tempdata.t = theta;
	  tempdata.E=En;
	  tempdata.N=N;
	  tempdata.dN=dN;
	  if(lastC1asc==5 || lastC2asc==5 || lastC3asc==5 || lastC4asc==5){
	    tempdata.dN=sqrt(abs(dN2));
	  }
          dataspec.push_back(tempdata);
          isst.clear();
        }
    }
    fi.close();
    
    vector<vector<SpecEntry> > returnvec;
    vector<SpecEntry> aDatVec;
    
    if(dataspec.size()==0) return returnvec;
    
    SortStructSpecAngle AngleSort;
    SortStructSpecEn EnSort;
    sort(dataspec.begin(), dataspec.end(), AngleSort);
        
    Double_t lastTheta=dataspec[0].t;
    aDatVec.push_back(dataspec[0]);
    
    for(unsigned int i=1; i<dataspec.size(); i++){ 
      if(dataspec[i].t == lastTheta){
	aDatVec.push_back(dataspec[i]);
      }else{
	sort(aDatVec.begin(), aDatVec.end(), EnSort);
	returnvec.push_back(aDatVec);
	aDatVec.clear();
	lastTheta=dataspec[i].t;
	aDatVec.push_back(dataspec[i]);
      }
    }
        
    if(aDatVec.size()){
	sort(aDatVec.begin(), aDatVec.end(), EnSort);
	returnvec.push_back(aDatVec);
    }
    
    for(unsigned int i=0; i<returnvec.size(); i++){
      if(returnvec[i][0].E<CurEmin){
	CurEmin=returnvec[i][0].E;
	lowerEval->SetNumber(CurEmin);
      }
      
      if(returnvec[i].back().E+returnvec[i][1].E-returnvec[i][0].E>CurEmax){
	CurEmax=returnvec[i].back().E+returnvec[i][1].E-returnvec[i][0].E;
	upperEval->SetNumber(CurEmax);
      }
      
    }
    
    return returnvec;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void LoadDataFrame::OpenSPE(){
   const char *filetypes[] = { "TV spectra",    "*.spe",
		               "All files",     "*",
		               0,               0 };
  
   vector<string> fNameVec;
   bool FoundFileName = false;
   string tmp_string;
   TGFileInfo fi;
   fi.fFileTypes = filetypes;
   fi.fIniDir    = StrDup(sHandler->GetCWD());
   new TGFileDialog(fClient->GetRoot(), this, kFDOpen, &fi);
   
   if (fi.fMultipleSelection && fi.fFileNamesList) {
	TObjString *el;
	TIter next(fi.fFileNamesList);
	while ((el = (TObjString *) next())) {	 
		fNameVec.push_back(string(el->GetString()));
		FoundFileName=true;
	}
   }else if (fi.fFilename) {
	tmp_string = string(fi.fFilename);
	fNameVec.push_back(tmp_string);
	FoundFileName=true;
   }
   
   if(!FoundFileName){
     return;
   }
   
   Int_t C1_choice=lastC1tv;
   Int_t C2_choice=lastC2tv;
  
   new TVdefWindow(fClient->GetRoot(), this, &C1_choice, &C2_choice);
   
   lastC1tv=C1_choice;
   lastC2tv=C2_choice;
   
   for(unsigned int i=0; i<fNameVec.size(); i++){
     ReadSPE(fNameVec[i]);
   }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void LoadDataFrame::ReadSPE(string filename){  
  //TV spectra always have 4096 channels
  int n_channels=4096;
  
 
   
   float* spec = new float[n_channels];
   
   //Read TV spectrum to array spec
   Int_t rdAnswer = histo->ReadSPE(const_cast<char*>(filename.c_str()), & n_channels, spec);
   
   if(rdAnswer!=0){	//reading spectrum unsucessfull
      new ShowMessage(0,this,const_cast<char*>("Spectrum could not be read."));
      return;
   }
   
   Double_t* Col1;
   Double_t* Col2;
   
   Double_t En=0;
   Double_t theta=0;
   Double_t N=0;
   Double_t dN=0;
   Double_t dN2=0;
   Double_t dummy=0;
   
   switch(lastC1tv){
     case 1: Col1=&theta; break;
     case 2: Col1=&En; break;
     case 3: Col1=&N; break;
     case 4: Col1=&dN; break;
     case 5: Col1=&dN2; break;
     default: Col1=&dummy; break;
   }
   
   switch(lastC2tv){
     case 1: Col2=&theta; break;
     case 2: Col2=&En; break;
     case 3: Col2=&N; break;
     case 4: Col2=&dN; break;
     case 5: Col2=&dN2; break;
     default: Col2=&dummy; break;
   }
      
   //make a SpecEntry vector from it
   vector<vector<SpecEntry> > fileDataVec;
   vector<SpecEntry> datVec;
   SpecEntry aDat;
   aDat.t=0.;
   aDat.E=0.;
   aDat.N=0.;
   aDat.dN=0.;
   
   for(int i=0; i<n_channels; i++){
     *Col1=i;
     *Col2=spec[i];
     
     aDat.t=theta;
     aDat.E=En;
     aDat.N=N;
     aDat.dN=dN;
     if(lastC1tv==5 || lastC2tv==5){
       aDat.dN=sqrt(abs(dN2));
     }
     
     datVec.push_back(aDat);
   }
      
   fileDataVec.push_back(datVec);
   SpectraVec.push_back(fileDataVec);
   
   dataFile thisDatFile;
   thisDatFile.fName=filename;
   thisDatFile.fType=1;	//TV spectrum (.spe)
   thisDatFile.tBins=SpectraVec.back().size();
   
   if(datVec[0].E<CurEmin){
	CurEmin=datVec[0].E;
	lowerEval->SetNumber(CurEmin);
   }
      
   if(datVec.back().E + datVec[1].E - datVec[0].E>CurEmax){
	CurEmax=datVec.back().E + datVec[1].E - datVec[0].E;
	upperEval->SetNumber(CurEmax);
   }
   
   //remember the content of the data (whats in it? energy, angle, bin-content....)
   
   string cont="'";
   switch(lastC1tv){
     case 1:{
       cont.append("t"); 
       break;
     }
     case 2: {
       cont.append("E"); 
       break;
     }
     case 3:{
       cont.append("N"); 
       break;
     }
     case 4:{
       cont.append("dN"); 
       break;
     }
     case 5:{
       cont.append("dN^2"); 
       break;
     }
   }
   
   switch(lastC2tv){
     case 1:{
       if(cont!="'") cont.append(":");
       cont.append("t"); 
       break;
     }
     case 2: {
       if(cont!="'") cont.append(":");
       cont.append("E"); 
       break;
     }
     case 3:{
       if(cont!="'") cont.append(":");
       cont.append("N"); 
       break;
     }
     case 4:{
       if(cont!="'") cont.append(":");
       cont.append("dN"); 
       break;
     }
     case 5:{
       if(cont!="'") cont.append(":");
       cont.append("dN^2"); 
       break;
     }
   }
      
   cont.append("'");
   
   thisDatFile.content = cont;
   
   DatFiles.push_back(thisDatFile);
   
   //update the "operation" vector of each angle object
   for(unsigned int i=0; i<TheBinList.size(); i++){
     TheBinList[i].Op.push_back(vector<Int_t> (SpectraVec.back().size(), 2));
   }
     
   
   UpdateDataEntry();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void LoadDataFrame::OpenROOT(){
   string fname;
   
   const char *filetypes[] = { "ROOT files",    "*.root",
		              "All files",     "*",
		              0,               0 };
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
  
  //ask for the syntax of the histograms
  Int_t C1_th1_choice=lastC1th1;
  Int_t C2_th1_choice=lastC2th1;
  Int_t C3_th1_choice=lastC3th1;
  
  Int_t C1_th2_choice=lastC1th2;
  Int_t C2_th2_choice=lastC2th2;
  Int_t C3_th2_choice=lastC3th2;
  Int_t C4_th2_choice=lastC4th2;
  
  if((TH1List.size()+TH2List.size())==0) return;
  
  new ROOTdefWindow(0,this, TH1List.size()>0, TH2List.size()>0, &C1_th1_choice, &C2_th1_choice, &C3_th1_choice, &C1_th2_choice, &C2_th2_choice, &C3_th2_choice, &C4_th2_choice);
  lastC1th1 = C1_th1_choice;
  lastC2th1 = C2_th1_choice;
  lastC3th1 = C3_th1_choice;
  
  lastC1th2 = C1_th2_choice;
  lastC2th2 = C2_th2_choice;
  lastC3th2 = C3_th2_choice;
  lastC4th2 = C4_th2_choice;
  
  for(unsigned int i=0; i<TH1List.size(); i++){
      ReadROOTth1(TH1List[i]);
  }
  
   for(unsigned int i=0; i<TH2List.size(); i++){
      ReadROOTth2(TH2List[i]);
  }
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void LoadDataFrame::ReadROOTth1(TH1* spec){
  
   Double_t* Col1;
   Double_t* Col2;
   Double_t* Col3;
   
   Double_t En=0;
   Double_t theta=0;
   Double_t N=0;
   Double_t dN=0;
   Double_t dN2=0;
   
   Double_t dummy=0;
   
   switch(lastC1th1){
     case 1: Col1=&theta; break;
     case 2: Col1=&En; break;
     case 3: Col1=&N; break;
     case 4: Col1=&dN; break;
     case 5: Col1=&dN2; break;
     default: Col1=&dummy; break;
   }
   
   switch(lastC2th1){
     case 1: Col2=&theta; break;
     case 2: Col2=&En; break;
     case 3: Col2=&N; break;
     case 4: Col2=&dN; break;
     case 5: Col2=&dN2; break;
     default: Col2=&dummy; break;
   }
   
   switch(lastC3th1){
     case 1: Col3=&theta; break;
     case 2: Col3=&En; break;
     case 3: Col3=&N; break;
     case 4: Col3=&dN; break;
     case 5: Col3=&dN2; break;
     default: Col3=&dummy; break;
   }
   
      
   //make a SpecEntry vector
   vector<vector<SpecEntry> > fileDataVec;
   vector<SpecEntry> datVec;
   SpecEntry aDat;
   aDat.t=0.;
   aDat.E=0.;
   aDat.N=0.;
   aDat.dN=0.;
   
   for(int i=1; i<=spec->GetNbinsX(); i++){
     *Col1=spec->GetBinLowEdge(i);
     *Col2=spec->GetBinContent(i);
     *Col3=spec->GetBinError(i);
     
     aDat.t=theta;
     aDat.E=En;
     aDat.N=N;
     aDat.dN=dN;
     if(lastC1th1==5 || lastC2th1==5 || lastC3th1==5){
       aDat.dN=sqrt(abs(dN2));
     }
     
     datVec.push_back(aDat);
   }
   
   SortStructSpecAngle AngleSort;
   SortStructSpecEn EnSort;
   sort(datVec.begin(), datVec.end(), AngleSort);
   sort(datVec.begin(), datVec.end(), EnSort);
      
   fileDataVec.push_back(datVec);
   SpectraVec.push_back(fileDataVec);
   
   dataFile thisDatFile;
   thisDatFile.fName=string(spec->GetName());
   thisDatFile.fType=2;	//ROOT spectrum
   thisDatFile.tBins=SpectraVec.back().size();
   
   if(datVec[0].E<CurEmin){
	CurEmin=datVec[0].E;
	lowerEval->SetNumber(CurEmin);
   }
      
   if(datVec.back().E + datVec[1].E - datVec[0].E>CurEmax){
	CurEmax=datVec.back().E + datVec[1].E - datVec[0].E;
	upperEval->SetNumber(CurEmax);
   }
   
   //remember the content of the data (whats in it? energy, angle, bin-content....)
   
   string cont="'";
   switch(lastC1th1){
     case 1:{
       cont.append("t"); 
       break;
     }
     case 2: {
       cont.append("E"); 
       break;
     }
     case 3:{
       cont.append("N"); 
       break;
     }
     case 4:{
       cont.append("dN"); 
       break;
     }
     case 5:{
       cont.append("dN^2"); 
       break;
     }
   }
   
   switch(lastC2th1){
     case 1:{
       if(cont!="'") cont.append(":");
       cont.append("t"); 
       break;
     }
     case 2: {
       if(cont!="'") cont.append(":");
       cont.append("E"); 
       break;
     }
     case 3:{
       if(cont!="'") cont.append(":");
       cont.append("N"); 
       break;
     }
     case 4:{
       if(cont!="'") cont.append(":");
       cont.append("dN"); 
       break;
     }
     case 5:{
       if(cont!="'") cont.append(":");
       cont.append("dN^2"); 
       break;
     }
   }
   
   switch(lastC3th1){
     case 1:{
       if(cont!="'") cont.append(":");
       cont.append("t"); 
       break;
     }
     case 2: {
       if(cont!="'") cont.append(":");
       cont.append("E"); 
       break;
     }
     case 3:{
       if(cont!="'") cont.append(":");
       cont.append("N"); 
       break;
     }
     case 4:{
       if(cont!="'") cont.append(":");
       cont.append("dN"); 
       break;
     }
     case 5:{
       if(cont!="'") cont.append(":");
       cont.append("dN^2"); 
       break;
     }
   }
      
   cont.append("'");
   
   thisDatFile.content = cont;
   
   DatFiles.push_back(thisDatFile);
   
   //update the "operation" vector of each angle object
   for(unsigned int i=0; i<TheBinList.size(); i++){
     TheBinList[i].Op.push_back(vector<Int_t> (SpectraVec.back().size(), 2));
   }
   
   UpdateDataEntry(); 
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void LoadDataFrame::ReadROOTth2(TH2* spec){
  
   Double_t* Col1;
   Double_t* Col2;
   Double_t* Col3;
   Double_t* Col4;
   
   Double_t En=0;
   Double_t theta=0;
   Double_t N=0;
   Double_t dN=0;
   Double_t dN2=0;
   
   Double_t dummy=0;
   
   switch(lastC1th2){
     case 1: Col1=&theta; break;
     case 2: Col1=&En; break;
     default: Col1=&dummy; break;
   }
   
   switch(lastC2th2){
     case 1: Col2=&theta; break;
     case 2: Col2=&En; break;
     default: Col2=&dummy; break;
   }
   
   switch(lastC3th2){
     case 3: Col3=&N; break;
     case 4: Col3=&dN; break;
     case 5: Col3=&dN2; break;
     default: Col3=&dummy; break;
   }
   
   switch(lastC4th2){
     case 3: Col4=&N; break;
     case 4: Col4=&dN; break;
     case 5: Col4=&dN2; break;
     default: Col4=&dummy; break;
   }
   
   vector<SpecEntry> datVec;
   SpecEntry tempdata;
   
   for(int i=1; i<=spec->GetNbinsX(); i++){
	for(int j=1; j<=spec->GetNbinsY(); j++){
	
	      *Col1=spec->GetXaxis()->GetBinCenter(i);
	      *Col2=spec->GetYaxis()->GetBinCenter(j);
	      *Col3=spec->GetBinContent(i,j);
	      *Col4=spec->GetBinError(i,j);
	      
	      
	      tempdata.t=theta;
	      tempdata.E=En;
	      tempdata.N=N;
	      tempdata.dN=dN;
	      if(lastC1th2==5 || lastC2th2==5 || lastC3th2==5 || lastC4th2==5){
		tempdata.dN=sqrt(abs(dN2));
	      }	    
	      datVec.push_back(tempdata);
	}
    }
   
    if(datVec.size()==0) return; //no data
   
    vector<vector<SpecEntry> > fileDataVec;
    vector<SpecEntry> aDatVec;
    
    
    SortStructSpecAngle AngleSort;
    SortStructSpecEn EnSort;
    sort(datVec.begin(), datVec.end(), AngleSort);
        
    Double_t lastTheta=datVec[0].t;
    aDatVec.push_back(datVec[0]);
    
    for(unsigned int i=1; i<datVec.size(); i++){ 
      if(datVec[i].t == lastTheta){
	aDatVec.push_back(datVec[i]);
      }else{
	sort(aDatVec.begin(), aDatVec.end(), EnSort);
	fileDataVec.push_back(aDatVec);
	aDatVec.clear();
	lastTheta=datVec[i].t;
	aDatVec.push_back(datVec[i]);
      }
   }
        
   if(aDatVec.size()){
	sort(aDatVec.begin(), aDatVec.end(), EnSort);
	fileDataVec.push_back(aDatVec);
   }
   
   //value are read by the center of the bins. this is correct for the angles, but wrong for the energies
   //-> have to decrease all energy values by half the energy resolution
   for(unsigned int i=0; i<fileDataVec.size(); i++){
    if(fileDataVec[i].size()>1){
      Double_t thisHalfEres=0.5*(fileDataVec[i][1].E - fileDataVec[i][0].E);
      for(unsigned int j=0; j<fileDataVec[i].size(); j++){
	fileDataVec[i][j].E = fileDataVec[i][j].E-thisHalfEres;
      }
    }
   }
   
   //miniumum, maximum energy
   for(unsigned int i=0; i<fileDataVec.size(); i++){
      if(fileDataVec[i][0].E<CurEmin){
	CurEmin=fileDataVec[i][0].E;
	lowerEval->SetNumber(CurEmin);
      }
      
      if(fileDataVec[i].back().E+fileDataVec[i][1].E-fileDataVec[i][0].E>CurEmax){
	CurEmax=fileDataVec[i].back().E+fileDataVec[i][1].E-fileDataVec[i][0].E;
	upperEval->SetNumber(CurEmax);
      }
      
   }
   
   if(fileDataVec.size()==0) return;
   
   SpectraVec.push_back(fileDataVec);
      
   dataFile thisDatFile;
   thisDatFile.fName=string(spec->GetName());
   thisDatFile.fType=2;	//ROOT spectrum
   thisDatFile.tBins=fileDataVec.size();
   
   for(unsigned int i=0; i<fileDataVec.size(); i++){
      if(fileDataVec[i][0].E<CurEmin){
	CurEmin=fileDataVec[i][0].E;
	lowerEval->SetNumber(CurEmin);
      }
      
      if(fileDataVec[i].back().E+fileDataVec[i][1].E-fileDataVec[i][0].E>CurEmax){
	CurEmax=fileDataVec[i].back().E+fileDataVec[i][1].E-fileDataVec[i][0].E;
	upperEval->SetNumber(CurEmax);
      } 
  }
   
   //remember the content of the data (whats in it? energy, angle, bin-content....)
   
   string cont="'";
   switch(lastC1th2){
     case 1:{
       cont.append("t"); 
       break;
     }
     case 2: {
       cont.append("E"); 
       break;
     }
     case 3:{
       cont.append("N"); 
       break;
     }
     case 4:{
       cont.append("dN"); 
       break;
     }
     case 5:{
       cont.append("dN^2"); 
       break;
     }
   }
   
   switch(lastC2th2){
     case 1:{
       if(cont!="'") cont.append(":");
       cont.append("t"); 
       break;
     }
     case 2: {
       if(cont!="'") cont.append(":");
       cont.append("E"); 
       break;
     }
     case 3:{
       if(cont!="'") cont.append(":");
       cont.append("N"); 
       break;
     }
     case 4:{
       if(cont!="'") cont.append(":");
       cont.append("dN"); 
       break;
     }
     case 5:{
       if(cont!="'") cont.append(":");
       cont.append("dN^2"); 
       break;
     }
   }
   
   switch(lastC3th2){
     case 1:{
       if(cont!="'") cont.append(":");
       cont.append("t"); 
       break;
     }
     case 2: {
       if(cont!="'") cont.append(":");
       cont.append("E"); 
       break;
     }
     case 3:{
       if(cont!="'") cont.append(":");
       cont.append("N"); 
       break;
     }
     case 4:{
       if(cont!="'") cont.append(":");
       cont.append("dN"); 
       break;
     }
     case 5:{
       if(cont!="'") cont.append(":");
       cont.append("dN^2"); 
       break;
     }
   }
      
   cont.append("'");
   
   thisDatFile.content = cont;
   
   DatFiles.push_back(thisDatFile);
   
   //update the "operation" vector of each angle object
   for(unsigned int i=0; i<TheBinList.size(); i++){
     TheBinList[i].Op.push_back(vector<Int_t> (SpectraVec.back().size(), 2));
   }
  
   UpdateDataEntry(); 
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void LoadDataFrame::ComposeAndClose(){
  if(TheBinList.size()==0){
      new ShowMessage(0,0,const_cast<char*>("No Spectrum composed!\n\nAdd polar angle(s) and associate spectra from files to them."));
      return;
  }
  
  vector<vector<SpecEntry> > SpecList;
  vector<SpecEntry> aSpec;
  
  Double_t AbsEmin=DBL_MAX;
  Double_t AbsEmax=-DBL_MAX;
  
  Double_t Eres=0.;
  
  //collect composed spectra for all angle bins and check if they are compatible
  for(unsigned int s=0; s<TheBinList.size(); s++){
    
    //check if an angle was specified for this bin
    if(TheBinList[s].theta==-1000){
      char mess[100];
      sprintf(mess, "No value for angle theta specified for angle bin %i!", s+1);
      new ShowMessage(0,0, mess);
      return;
    }
  
    aSpec.clear();
    aSpec=ComposeSpec(s);
    if(aSpec.size()>0){
	if(s==0){	//start values for Eres, AbsEmin and AbsEmax
	    Eres=aSpec[1].E - aSpec[0].E;	//ComposeSpec(..) made sure that aSpec contains at least 2 energy bins.
	    if(aSpec[0].E<AbsEmin) AbsEmin=aSpec[0].E;
	    if(aSpec.back().E+Eres>AbsEmax) AbsEmax=aSpec.back().E+Eres;
	}else{
	    if(aSpec[0].E<AbsEmin) AbsEmin=aSpec[0].E;
	    if(aSpec.back().E+Eres>AbsEmax) AbsEmax=aSpec.back().E+Eres;
	    
	    //check if the binning is the same
	    if(abs((aSpec[1].E - aSpec[0].E) - Eres) > 1.e-10){
	      new ShowMessage(0,0,const_cast<char*>("Spectra for different angles have different binning\n\nNot yet implemented!"));
	      return;
	    }
	    
	    //check if the bins are aligned
	    if( abs((abs((aSpec[0].E-AbsEmin)/Eres)-int(abs(((aSpec[0].E-AbsEmin)/Eres))+1.e-10)))>1.e-10){
	      new ShowMessage(0,0,const_cast<char*>("Bins in the spectra for different angles are not aligned\n\nNot yet implemented!"));
	      return;
	    }
		    	    
	}	
	SpecList.push_back(aSpec);  
	
    }else return;
  }
  
  
  Double_t thisEn;
  SpecEntry aDat;
  aDat.N = 0.;
  aDat.dN = 0.;
  
  //Find min and max energy from the TextEntryFields and suiting to the binning
  Double_t ThisEmin=lowerEval->GetNumber();
  Double_t ThisEmax=upperEval->GetNumber();
  
  //now, I have a set of spectra with aligned bins of the same widths. Next, I make sure the cover the same range
  for(unsigned int s=0; s<SpecList.size(); s++){
    
    aDat.t = SpecList[s][0].t;
    
    if(SpecList[s][0].E > (ThisEmin + 1.e-10)){	//the spectrum's low end is higher than the desire minimum energy
      //insert empty bins in the beginning of the spectrum
      thisEn = SpecList[s][0].E-Eres;
      while(SpecList[s][0].E > (ThisEmin + 1.e-10)){
	aDat.E=thisEn;
	SpecList[s].insert(SpecList[s].begin(), aDat);
	thisEn-=Eres;
      }
    }
    
    if((SpecList[s][0].E+Eres + 1.e-10) < ThisEmin){	//the spectrum's low end is lower than the desire minimum energy
      //erase bins at the beginning of the spectrum
      while((SpecList[s][0].E < (ThisEmin + 1.e-10)) && SpecList[s].size()>0){
	SpecList[s].erase(SpecList[s].begin());
      }
    }    
    
    if((SpecList[s].back().E+Eres + 1.e-10) < ThisEmax){	//the spectrum's upper end is lower than the desired maximum energy
      //insert empty bins at the end of the spectrum
      thisEn = SpecList[s].back().E+Eres;
      while((SpecList[s].back().E+Eres + 1.e-10) < ThisEmax){
	aDat.E=thisEn;
	SpecList[s].push_back(aDat);
	thisEn+=Eres;
      }
    }
    
    if(SpecList[s].back().E > (ThisEmax + 1.e-10)){	//the spectrum's upper end is higher than the desired maximum energy
      //erase bins at the end of the spectrum
      while((SpecList[s].back().E > (ThisEmax + 1.e-10)) && SpecList[s].size()>0){
	SpecList[s].erase(SpecList[s].end()-1);
      }
    }
    
  }
  
  //export the Spectra in the vector "SpecList" to an ASCII file with defined Syntax
  //ask for a file name
  
  const char *filetypes[] = {  "SPC spectra",    "*.spc",
				        "All files",     "*",
				        0,               0 };
  TGFileInfo fi;
  fi.fFileTypes = filetypes;
  fi.fIniDir    = StrDup(sHandler->GetCWD());
  fi.fOverwrite = kFALSE;
  new TGFileDialog(fClient->GetRoot(), this, kFDSave, &fi);
  
  string tmp_string;
  if(fi.fFilename){	//received a filename
      tmp_string = string(fi.fFilename);  
		
      //check for file ending - must be "*.spc"
      if(tmp_string.substr(tmp_string.length() -4,4)!= ".spc"){
          tmp_string.append(".spc");
      }
      
      ofstream of(const_cast<char*>(tmp_string.c_str()), ios::out | ios::trunc); // output file
      
      of << std::scientific << std::setprecision(15);
      //write spectra to the file
      for(unsigned int t=0; t<SpecList.size(); t++){
	  for(unsigned int e=0; e<SpecList[t].size(); e++){
	      of << SpecList[t][e].t << "	" << SpecList[t][e].E << "	" << SpecList[t][e].N << "	" << SpecList[t][e].dN << endl;
	  }
      }      
      
      of. close();
            
  }else{
      new ShowMessage(gClient->GetRoot(), this, (char*) "Could not export spectrum, invalid filename!");
      return;
  }
  
  LoadFullASCIIfromFile(tmp_string);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

vector<SpecEntry> LoadDataFrame::ComposeSpec(Int_t sel){
  vector<Double_t> Emin, Emax, Eres;
  vector<Int_t> Op, datfile, angle;
  
  vector<SpecEntry> dummy;
  
  Double_t AbsEmin=DBL_MAX;
  Double_t AbsEmax=-DBL_MAX;
    
  bool UseEmpty=(TheBinList[sel].Op[0][0]==0); //empty spectrum selected for this angular bin
  if(UseEmpty && SpectraVec[0][0].size()<2) DefineEmpty();
  
  //collect the info on what spectra to use  
  for(unsigned int i=0; i<TheBinList[sel].Op.size(); i++){
      for(unsigned int k=0; k<TheBinList[sel].Op[i].size(); k++){ 
	
	if(TheBinList[sel].Op[i][k]!=2){
	  Emin.push_back(SpectraVec[i][k][0].E);
	  Emax.push_back(SpectraVec[i][k][SpectraVec[i][k].size()-1].E);
	  if(Emin.back()<AbsEmin) AbsEmin=Emin.back();
	  if(Emax.back()>AbsEmax) AbsEmax=Emax.back();
	  Eres.push_back(SpectraVec[i][k][1].E-SpectraVec[i][k][0].E);
	  Op.push_back(TheBinList[sel].Op[i][k]);
	  datfile.push_back(i);
	  angle.push_back(k);
	}
      }
  }
  
  
  if(Emin.size()==0 ){
    char msg[200];
    sprintf(msg, "No spectrum selected for angular bin at %.1f deg", TheBinList[sel].theta);
    new ShowMessage(0,this,msg);
    return dummy;
  }
  
  bool added=false;
  
  //check compatibility of the spectra
  for(unsigned int s=0; s<Emin.size(); s++){
    //check for the same binning of the spectra
    if(abs((Eres[s]-Eres[0])) > 1.e-10){
      char msg[200];
      sprintf(msg, "Spectra for angular bin at %.1f deg have different binning\n\nNot yet implemented!\n\nDifference for spectrum 0 and %i: %f", TheBinList[sel].theta, s,abs((Eres[s]-Eres[0])));
      new ShowMessage(0,this,msg);
      return dummy;
    }
    
    //check for alignement of the  bins
    if( abs((abs((Emin[s]-AbsEmin)/Eres[0])-int(abs(((Emin[s]-AbsEmin)/Eres[0]))+1.e-10)))>1.e-10){
      char msg[200];
      sprintf(msg, "Spectra for angular bin at %.1f degare not aligned\n\nNot yet implemented!\n\nDifference for spectrum 0 and %i: %f", TheBinList[sel].theta, s,abs((abs((Emin[s]-AbsEmin)/Eres[0])-int(abs(((Emin[s]-AbsEmin)/Eres[0]))+1.e-10))));
      new ShowMessage(0,this,msg);
      return dummy;
    }

    //is there at least one spectrum that is added, not only spectra to be substracted?
    if(Op[s]==0) added=true;
  }
  
  if(!added){
      char msg[200];
      sprintf(msg, "For angular bin at %.1f deg:\nNo spectrum is selected for 'adding', only for 'substracting'!", TheBinList[sel].theta);
      new ShowMessage(0,this,msg);
      return dummy;
  }
  
  //create spectrum object - it's a vector of type SpecEntry
  SpecEntry EmptyPoint;
  EmptyPoint.t=TheBinList[sel].theta;
  EmptyPoint.E=0.;
  EmptyPoint.N=0.;
  EmptyPoint.dN=0.;
    
  vector<SpecEntry> ComposedSpec = vector<SpecEntry> (int(((AbsEmax-AbsEmin+Eres[0])/Eres[0])+1.e-10), EmptyPoint);
    
  // set the Enery values
  for(unsigned int i=0; i<ComposedSpec.size(); i++){
    ComposedSpec[i].E=AbsEmin + i*Eres[0];
  }
  
  //fill the spectrum
  Int_t bin;
  for(unsigned int s=0; s<Emin.size(); s++){   
    
    for(unsigned int b=0; b<SpectraVec[datfile[s]][angle[s]].size(); b++){
      if((SpectraVec[datfile[s]][angle[s]][b].E+1.e-10 > AbsEmin) && (SpectraVec[datfile[s]][angle[s]][b].E + Eres[0] < AbsEmax+1.e-10)){
	  bin=int(((SpectraVec[datfile[s]][angle[s]][b].E + 0.5*Eres[0] - AbsEmin)/Eres[0])+1.e-10);
	  if(Op[s]==0){	//add spec
	    ComposedSpec[bin].N+=SpectraVec[datfile[s]][angle[s]][b].N;
	  }else if(Op[s]==1){	//substract spec
	    ComposedSpec[bin].N-=SpectraVec[datfile[s]][angle[s]][b].N;
	  }
	  //set the bin error
	  if(TheBinList[sel].dNfromN){
	    ComposedSpec[bin].dN=sqrt(ComposedSpec[bin].dN*ComposedSpec[bin].dN + abs(SpectraVec[datfile[s]][angle[s]][b].N));
	  }else{	//from dN read from the file
	    ComposedSpec[bin].dN=sqrt(ComposedSpec[bin].dN*ComposedSpec[bin].dN + SpectraVec[datfile[s]][angle[s]][b].dN*SpectraVec[datfile[s]][angle[s]][b].dN);
	  }
      }
    }
  }
  
  //apply re-binning
  if(RebinVal->GetNumber() !=1){
    Int_t binfac=RebinVal->GetNumber();
    unsigned int OmittedBins=(ComposedSpec.size()%binfac);
    for(unsigned int i=0; i<=ComposedSpec.size()-binfac; i++){
      for(int b=1; b<binfac; b++){
	 
	 ComposedSpec[i].N+=ComposedSpec[i+1].N;
	 ComposedSpec[i].dN =sqrt((ComposedSpec[i].dN*ComposedSpec[i].dN)+(ComposedSpec[i+1].dN*ComposedSpec[i+1].dN));
	 ComposedSpec.erase(ComposedSpec.begin()+i+1);
      }
    }   
    
    //remove unsused bins
    for(unsigned int i=0; i<OmittedBins; i++) ComposedSpec.pop_back();
  
  }
  
  return ComposedSpec;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void LoadDataFrame::PlotAngleSpec(){
  
  Int_t sel=PolarListBox->GetSelected();
  if(sel==-1) return;	//no angle selected
      
  char title[100];
  
  if(TheBinList[sel].theta==-1000) sprintf(title, "Composed spectrum for unspecified angle");
  else sprintf(title, "Composed spectrum for angle theta=%.2f", TheBinList[sel].theta);
  
  vector<SpecEntry> CompSpec = ComposeSpec(sel);
  
  if(CompSpec.size()>0) new SimplePlotWindow(0,this,histo->exportSpec(CompSpec, "Data", title));
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void LoadDataFrame::PlotOneSpec(Int_t datafile, Int_t tBin){
  Int_t last_pos = DatFiles[datafile].fName.find_last_of('/');
  string filename_string, angle_string, label_string;
  if(last_pos!=int(string::npos)){
      filename_string = DatFiles[datafile].fName.substr(last_pos+1, DatFiles[datafile].fName.length());
  }else filename_string=DatFiles[datafile].fName;

  last_pos = DatFiles[datafile].content.find_last_of('t');
  if(last_pos!=int(string::npos)){	//was the angle read?
	  angle_string=", theta=";
	  angle_string.append(stringify(SpectraVec[datafile][tBin][0].t));
	  angle_string.append("deg");
  }else angle_string="";
        
  label_string=filename_string+" "+DatFiles[datafile].content+angle_string;    
  
  new SimplePlotWindow(0,this,histo->exportSpec(SpectraVec[datafile][tBin], "Data", const_cast<char*>(label_string.c_str())));
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

///......oooOO0OOooo..........oooOO0OOooo..........oooOO0OOooo..........oooOO0OOooo....
///......oooOO0OO.Empty spec definition Window class.oOO0OOooo..........oooOO0OOooo....
///......oooOO0OOooo..........oooOO0OOooo..........oooOO0OOooo..........oooOO0OOooo....

DefineEmptyWindow::DefineEmptyWindow(const TGWindow *p, const TGWindow *main, const vector<dataFile> *dFiles, vector<vector<vector<SpecEntry> > > *sV, bool *ch) : TGTransientFrame(p,main,UIS(550),UIS(330), kFixedSize){

  //private copy of spectrum vector and change flag
  sVec = sV;
  changed = ch;
  *changed=false;
  
  ULong_t whiteBGcolor;
  gClient->GetColorByName("#ffffff",whiteBGcolor);
  
    TGHorizontalFrame* EmptyDef_hf = new TGHorizontalFrame(this);
    AddFrame(EmptyDef_hf, new TGLayoutHints(kLHintsExpandX|kLHintsFillX|kLHintsExpandY|kLHintsFillY,0,0,0,0));
    
	TGVerticalFrame* EmptyDef_vf1 = new TGVerticalFrame(EmptyDef_hf);         
	EmptyDef_hf->AddFrame(EmptyDef_vf1, new TGLayoutHints(kLHintsLeft|kLHintsExpandY|kLHintsFillY,UIS(10),0,UIS(2),0));
	
	      TGHorizontalFrame* EmptyDef_hf1_1 = new TGHorizontalFrame(EmptyDef_vf1);
	      EmptyDef_vf1->AddFrame(EmptyDef_hf1_1, new TGLayoutHints(kLHintsCenterX|kLHintsTop,0,0,UIS(150),0));	 
	      
		      TGLabel* EmptyDef_Emin = new TGLabel(EmptyDef_hf1_1, "E min.: ");
		      EmptyDef_hf1_1->AddFrame(EmptyDef_Emin, new TGLayoutHints(kLHintsCenterY|kLHintsLeft,0,0,0,0));
		      
		      emptyEminVal = new TGNumberEntryField(EmptyDef_hf1_1, -1, 0, TGNumberFormat::kNESReal,TGNumberFormat::kNEANonNegative);
		      EmptyDef_hf1_1->AddFrame(emptyEminVal, new TGLayoutHints(kLHintsLeft|kLHintsCenterY,UIS(5),UIS(8),0,0));
		      emptyEminVal->Resize(UIS(60), UIS(20));
		      emptyEminVal->SetAlignment(kTextLeft);
	
	      TGHorizontalFrame* EmptyDef_hf1_2 = new TGHorizontalFrame(EmptyDef_vf1);
	      EmptyDef_vf1->AddFrame(EmptyDef_hf1_2, new TGLayoutHints(kLHintsCenterX|kLHintsTop,0,0,UIS(10),0));	 
	      
		      TGLabel* EmptyDef_Emax = new TGLabel(EmptyDef_hf1_2, "E max.: ");
		      EmptyDef_hf1_2->AddFrame(EmptyDef_Emax, new TGLayoutHints(kLHintsCenterY|kLHintsLeft,0,0,0,0));
		      
		      emptyEmaxVal = new TGNumberEntryField(EmptyDef_hf1_2, -1, 4096, TGNumberFormat::kNESReal,TGNumberFormat::kNEAPositive);
		      EmptyDef_hf1_2->AddFrame(emptyEmaxVal, new TGLayoutHints(kLHintsLeft|kLHintsCenterY,UIS(4),UIS(8),0,0));
		      emptyEmaxVal->Resize(UIS(60), UIS(20));
		      emptyEmaxVal->SetAlignment(kTextLeft);
	
	      TGHorizontalFrame* EmptyDef_hf1_3 = new TGHorizontalFrame(EmptyDef_vf1);
	      EmptyDef_vf1->AddFrame(EmptyDef_hf1_3, new TGLayoutHints(kLHintsCenterX|kLHintsTop,0,0,UIS(10),0));	 
	      
		      TGLabel* EmptyDef_Eres = new TGLabel(EmptyDef_hf1_3, "E res.: ");
		      EmptyDef_hf1_3->AddFrame(EmptyDef_Eres, new TGLayoutHints(kLHintsCenterY|kLHintsLeft,0,0,0,0));
		      
		      emptyEresVal = new TGNumberEntryField(EmptyDef_hf1_3, -1, 1, TGNumberFormat::kNESReal,TGNumberFormat::kNEAPositive);
		      EmptyDef_hf1_3->AddFrame(emptyEresVal, new TGLayoutHints(kLHintsLeft|kLHintsCenterY,UIS(5),UIS(8),0,0));
		      emptyEresVal->Resize(UIS(60), UIS(20));
		      emptyEresVal->SetAlignment(kTextLeft);
	
	      TGHorizontalFrame* EmptyDef_hf1_4 = new TGHorizontalFrame(EmptyDef_vf1);
	      EmptyDef_vf1->AddFrame(EmptyDef_hf1_4, new TGLayoutHints(kLHintsExpandX|kLHintsFillX|kLHintsBottom,0,0,UIS(10),0));	 
		      
		    TGTextButton* EmptyDef_apply = new TGTextButton(EmptyDef_hf1_4, "OK");
		    EmptyDef_hf1_4->AddFrame(EmptyDef_apply, new TGLayoutHints(kLHintsBottom|kLHintsExpandX|kLHintsFillX,0,UIS(2),UIS(5),UIS(5)));
		    EmptyDef_apply->Connect("Clicked()","DefineEmptyWindow",this, "Apply()");
			  
		    TGTextButton* EmptyDef_cancel = new TGTextButton(EmptyDef_hf1_4, "Cancel");
		    EmptyDef_hf1_4->AddFrame(EmptyDef_cancel, new TGLayoutHints(kLHintsBottom|kLHintsExpandX|kLHintsFillX,0,0,UIS(5),UIS(5)));
		    EmptyDef_cancel->Connect("Clicked()","DefineEmptyWindow",this, "Cancel()");
				           
	TGVerticalFrame* EmptyDef_vf2 = new TGVerticalFrame(EmptyDef_hf, kSunkenFrame);         
	EmptyDef_hf->AddFrame(EmptyDef_vf2, new TGLayoutHints(kLHintsLeft | kLHintsExpandY | kLHintsFillY,UIS(2),UIS(2),UIS(2),UIS(2)));
		      
		TGLabel* EmptyDef_Hints = new TGLabel(EmptyDef_vf2, "  Set minimum, maximum\n   energy and resultion\n    via the fields (left)\n\n                or\n\n    copy from existing\n     histogram (right)");
		EmptyDef_Hints->SetTextJustify(kTextCenterX);
		EmptyDef_vf2->AddFrame(EmptyDef_Hints, new TGLayoutHints(kLHintsCenterY|kLHintsCenterX,0,0,0,0));
				           
	TGVerticalFrame* EmptyDef_vf3 = new TGVerticalFrame(EmptyDef_hf,UIS(294));         
	EmptyDef_hf->AddFrame(EmptyDef_vf3, new TGLayoutHints(kLHintsExpandX | kLHintsFillX | kLHintsExpandY | kLHintsFillY,UIS(2),UIS(2),UIS(2),UIS(2)));
	
		// list box with loaded spectra
		selHist_list = new TGListBox(EmptyDef_vf3);
		selHist_list->Connect("Selected(Int_t)", "DefineEmptyWindow", this, "ChooseCopySpec(Int_t)");
		EmptyDef_vf3->AddFrame(selHist_list, new TGLayoutHints(kLHintsExpandX | kLHintsFillX | kLHintsExpandY | kLHintsFillY,0,UIS(2),UIS(2),UIS(2)));
		
		Int_t sCounter=0;
		for(unsigned int i=1; i<dFiles->size(); i++){
		  for(int j=0; j<(*dFiles)[i].tBins; j++){
		    
		      char tmp[200];
		      string fName = (*dFiles)[i].fName;
		      //show data filename without the path
		      unsigned int last_pos = fName.find_last_of('/');
		      if(last_pos!=string::npos){
			fName = fName.substr(last_pos+1, fName.length());
		      }
		      
		      string label_string=fName+" "+(*dFiles)[i].content+" "+stringify((*sVec)[i][j][0].t)+" deg";
		      sprintf(tmp, "%i) %s",++sCounter, const_cast<char*>(label_string.c_str()));
		      selHist_list->AddEntry(tmp, sCounter);
		    
		  }
		}
      
      // position relative to the parent's window
      CenterOnParent();
      
      SetWindowName("Define empty spectrum");
      Layout();
      MapSubwindows();
      MapWindow();
      gClient->WaitFor(this);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void DefineEmptyWindow::ChooseCopySpec(Int_t sel){
 
 Double_t Emin, Emax, Eres;
 
 //find spec number - they are ordered as [file-#][tBin-#]
 
 int specNum=0;
 int datNum=-1;
 int tNum=0;
 for(unsigned int i=0; i<sVec->size(); i++){
   for(unsigned int j=0; j<(*sVec)[i].size(); j++){
     if(specNum == sel){
       datNum=i;
       tNum=j;
     }
     specNum++;
   }
 }
 
 //min, max energy, resolution
 Emin = (*sVec)[datNum][tNum][0].E;
 Eres = (*sVec)[datNum][tNum][1].E-(*sVec)[datNum][tNum][0].E;
 Emax = (*sVec)[datNum][tNum].back().E + Eres;
 
 //set values
 emptyEminVal->SetNumber(Emin);
 emptyEmaxVal->SetNumber(Emax);
 emptyEresVal->SetNumber(Eres);
   
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void DefineEmptyWindow::Apply(){
  
  //delete "old" empty spectrum
  (*sVec)[0][0].clear();
  
  //fill according to new definition
  
  SpecEntry tempdata;
  tempdata.t=-1;
  tempdata.E=0;
  tempdata.N=0;
  tempdata.dN=0;
  
  for(Double_t en=emptyEminVal->GetNumber(); en+emptyEresVal->GetNumber()<=emptyEmaxVal->GetNumber(); en+=emptyEresVal->GetNumber()){
    tempdata.E=en;
    (*sVec)[0][0].push_back(tempdata);
  }
  
  *changed=true;
  
  CloseWindow();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void DefineEmptyWindow::Cancel(){
  
  CloseWindow();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

DefineEmptyWindow::~DefineEmptyWindow(){
    SetCleanup(kDeepCleanup);
    Cleanup();
}

///......oooOO0OOooo..........oooOO0OOooo..........oooOO0OOooo..........oooOO0OOooo....
///......oooOO0OOooo.ASCII definition Window class.oooOO0OOooo..........oooOO0OOooo....
///......oooOO0OOooo..........oooOO0OOooo..........oooOO0OOooo..........oooOO0OOooo....

ASCIIdefWindow::ASCIIdefWindow(const TGWindow *p, const TGWindow *main, Int_t* C1, Int_t* C2, Int_t* C3, Int_t* C4) : TGTransientFrame(p,main,UIS(300),UIS(230), kFixedSize){
   
   C1choice=C1;
   C2choice=C2;
   C3choice=C3;
   C4choice=C4;
          
         TGVerticalFrame* ASCIIdef_vf = new TGVerticalFrame(this);
         AddFrame(ASCIIdef_vf, new TGLayoutHints(kLHintsCenterX|kLHintsCenterY,UIS(5),UIS(5),UIS(5),UIS(5)));
		 
		TGHorizontalFrame* ASCIIdef_hf2 = new TGHorizontalFrame(ASCIIdef_vf);
		ASCIIdef_vf->AddFrame(ASCIIdef_hf2, new TGLayoutHints(kLHintsCenterX|kLHintsTop,0,0,UIS(10),0));
						
			TGLabel* ASCIIdef_TextLabel2 = new TGLabel(ASCIIdef_hf2, "Column 1: ");
		        ASCIIdef_hf2->AddFrame(ASCIIdef_TextLabel2, new TGLayoutHints(kLHintsCenterY|kLHintsCenterX,0,0,0,0));
				
			C1Combo = new TGComboBox(ASCIIdef_hf2,-1);
			  C1Combo->Resize(UIS(80),UIS(22));
			  C1Combo->AddEntry(" --- ", 0);
			  C1Combo->AddEntry("Angle", 1);
			  C1Combo->AddEntry("Energy", 2);
			  C1Combo->AddEntry("N", 3);
			  C1Combo->AddEntry("dN", 4);
			  C1Combo->AddEntry("dN^2", 5);
			  if(*C1>=0 && *C1<=4) C1Combo->Select(*C1);
			  else C1Combo->Select(0);
			ASCIIdef_hf2->AddFrame(C1Combo, new TGLayoutHints(kLHintsLeft |kLHintsTop,0,0,UIS(5),0));
				           
			
		TGHorizontalFrame* ASCIIdef_hf3 = new TGHorizontalFrame(ASCIIdef_vf);
		ASCIIdef_vf->AddFrame(ASCIIdef_hf3, new TGLayoutHints(kLHintsCenterX|kLHintsTop,0,0,UIS(10),0));
						
			TGLabel* ASCIIdef_TextLabel3 = new TGLabel(ASCIIdef_hf3, "Column 2: ");
		        ASCIIdef_hf3->AddFrame(ASCIIdef_TextLabel3, new TGLayoutHints(kLHintsCenterY|kLHintsCenterX,0,0,0,0));
				
			C2Combo = new TGComboBox(ASCIIdef_hf3,-1);
			  C2Combo->Resize(UIS(80),UIS(22));
			  C2Combo->AddEntry(" --- ", 0);
			  C2Combo->AddEntry("Angle", 1);
			  C2Combo->AddEntry("Energy", 2);
			  C2Combo->AddEntry("N", 3);
			  C2Combo->AddEntry("dN", 4);
			  C2Combo->AddEntry("dN^2", 5);
			  if(*C2>=0 && *C2<=5) C2Combo->Select(*C2);
			  else C2Combo->Select(0);
			ASCIIdef_hf3->AddFrame(C2Combo, new TGLayoutHints(kLHintsLeft |kLHintsTop,0,0,UIS(5),0));
			      
			
		TGHorizontalFrame* ASCIIdef_hf4 = new TGHorizontalFrame(ASCIIdef_vf);
		ASCIIdef_vf->AddFrame(ASCIIdef_hf4, new TGLayoutHints(kLHintsCenterX|kLHintsTop,0,0,UIS(10),0));
						
			TGLabel* ASCIIdef_TextLabel4 = new TGLabel(ASCIIdef_hf4, "Column 3: ");
		        ASCIIdef_hf4->AddFrame(ASCIIdef_TextLabel4, new TGLayoutHints(kLHintsCenterY|kLHintsCenterX,0,0,0,0));
				
			C3Combo = new TGComboBox(ASCIIdef_hf4,-1);
			  C3Combo->Resize(UIS(80),UIS(22));
			  C3Combo->AddEntry(" --- ", 0);
			  C3Combo->AddEntry("Angle", 1);
			  C3Combo->AddEntry("Energy", 2);
			  C3Combo->AddEntry("N", 3);
			  C3Combo->AddEntry("dN", 4);
			  C3Combo->AddEntry("dN^2", 5);
			  if(*C3>=0 && *C3<=5) C3Combo->Select(*C3);
			  else C3Combo->Select(0);
			ASCIIdef_hf4->AddFrame(C3Combo, new TGLayoutHints(kLHintsLeft |kLHintsTop,0,0,UIS(5),0));
			       
			
		TGHorizontalFrame* ASCIIdef_hf5 = new TGHorizontalFrame(ASCIIdef_vf);
		ASCIIdef_vf->AddFrame(ASCIIdef_hf5, new TGLayoutHints(kLHintsCenterX|kLHintsTop,0,0,UIS(10),0));
						
			TGLabel* ASCIIdef_TextLabel5 = new TGLabel(ASCIIdef_hf5, "Column 4: ");
		        ASCIIdef_hf5->AddFrame(ASCIIdef_TextLabel5, new TGLayoutHints(kLHintsCenterY|kLHintsCenterX,0,0,0,0));
				
			C4Combo = new TGComboBox(ASCIIdef_hf5,-1);
			  C4Combo->Resize(UIS(80),UIS(22));
			  C4Combo->AddEntry(" --- ", 0);
			  C4Combo->AddEntry("Angle", 1);
			  C4Combo->AddEntry("Energy", 2);
			  C4Combo->AddEntry("N", 3);
			  C4Combo->AddEntry("dN", 4);
			  C4Combo->AddEntry("dN^2", 5);
			  if(*C4>=0 && *C4<=5) C4Combo->Select(*C4);
			  else C4Combo->Select(0);
			ASCIIdef_hf5->AddFrame(C4Combo, new TGLayoutHints(kLHintsLeft |kLHintsTop,0,0,UIS(5),0));
		        
		TGHorizontalFrame* ASCIIdef_hf6 = new TGHorizontalFrame(ASCIIdef_vf, UIS(180), UIS(20), kFixedWidth);
		ASCIIdef_vf->AddFrame(ASCIIdef_hf6, new TGLayoutHints(kLHintsCenterX|kLHintsTop,0,0,UIS(10),0));
				        
		        TGTextButton* ASCIIdef_apply = new TGTextButton(ASCIIdef_hf6, "OK");
		        ASCIIdef_hf6->AddFrame(ASCIIdef_apply, new TGLayoutHints(kLHintsCenterX|kLHintsFillX,UIS(3),UIS(3),UIS(5),UIS(5)));
		        ASCIIdef_apply->Connect("Clicked()","ASCIIdefWindow",this, "ReadCombos()");
		        ASCIIdef_apply->Resize(UIS(200), ASCIIdef_apply->GetDefaultHeight());
		        
		        TGTextButton* ASCIIdef_cancel = new TGTextButton(ASCIIdef_hf6, "Cancel");
		        ASCIIdef_hf6->AddFrame(ASCIIdef_cancel, new TGLayoutHints(kLHintsCenterX|kLHintsFillX,UIS(3),UIS(3),UIS(5),UIS(5)));
		        ASCIIdef_cancel->Connect("Clicked()","ASCIIdefWindow",this,"Cancel()");
		        ASCIIdef_cancel->Resize(UIS(200), ASCIIdef_cancel->GetDefaultHeight());
			
     // Resize(ASCIIdef_TextLabel->GetWidth()+50, ASCIIdef_TextLabel->GetHeight()+60);
      
      // position relative to the parent's window
      CenterOnParent();
      
      SetWindowName("Define ASCII file syntax");
      Layout();
      MapSubwindows();
      MapWindow();
      gClient->WaitFor(this);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void ASCIIdefWindow::ReadCombos(){
  
  *C1choice=C1Combo->GetSelected();
  *C2choice=C2Combo->GetSelected();
  *C3choice=C3Combo->GetSelected();
  *C4choice=C4Combo->GetSelected();
  
  CloseWindow();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void ASCIIdefWindow::Cancel(){
 
  *C1choice=-1;
  *C2choice=-1;
  *C3choice=-1;
  *C4choice=-1;
  
  CloseWindow();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

ASCIIdefWindow::~ASCIIdefWindow(){
    SetCleanup(kDeepCleanup);
    Cleanup();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

///......oooOO0OOooo..........oooOO0OOooo..........oooOO0OOooo..........oooOO0OOooo....
///......oooOO0OOooo.TV definition Window class.oooOO0OOooo..........oooOO0OOooo....
///......oooOO0OOooo..........oooOO0OOooo..........oooOO0OOooo..........oooOO0OOooo....

TVdefWindow::TVdefWindow(const TGWindow *p, const TGWindow *main, Int_t* C1, Int_t* C2) : TGTransientFrame(p,main,UIS(250),UIS(155), kFixedSize){
   
   C1choice=C1;
   C2choice=C2;
          
         TGVerticalFrame* TVdef_vf = new TGVerticalFrame(this);
         AddFrame(TVdef_vf, new TGLayoutHints(kLHintsCenterX|kLHintsCenterY,UIS(5),UIS(5),UIS(5),UIS(5)));
		 
		TGHorizontalFrame* TVdef_hf2 = new TGHorizontalFrame(TVdef_vf);
		TVdef_vf->AddFrame(TVdef_hf2, new TGLayoutHints(kLHintsCenterX|kLHintsTop,0,0,UIS(10),0));
						
			TGLabel* TVdef_TextLabel2 = new TGLabel(TVdef_hf2, "X-Axis contains:");
		        TVdef_hf2->AddFrame(TVdef_TextLabel2, new TGLayoutHints(kLHintsCenterY|kLHintsCenterX,0,UIS(4),0,0));
				
			C1Combo = new TGComboBox(TVdef_hf2,-1);
			  C1Combo->Resize(UIS(80),UIS(22));
			  C1Combo->AddEntry(" --- ", 0);
			  C1Combo->AddEntry("Angle", 1);
			  C1Combo->AddEntry("Energy", 2);
			  C1Combo->AddEntry("N", 3);
			  C1Combo->AddEntry("dN", 4);
			  C1Combo->AddEntry("dN^2", 5);
			  if(*C1>=0 && *C1<=5) C1Combo->Select(*C1);
			  else C1Combo->Select(0);
			TVdef_hf2->AddFrame(C1Combo, new TGLayoutHints(kLHintsLeft |kLHintsTop,0,0,UIS(5),0));
				           
			
		TGHorizontalFrame* TVdef_hf3 = new TGHorizontalFrame(TVdef_vf);
		TVdef_vf->AddFrame(TVdef_hf3, new TGLayoutHints(kLHintsCenterX|kLHintsTop,0,0,UIS(10),0));
						
			TGLabel* TVdef_TextLabel3 = new TGLabel(TVdef_hf3, "Y-Axis contains:");
		        TVdef_hf3->AddFrame(TVdef_TextLabel3, new TGLayoutHints(kLHintsCenterY|kLHintsCenterX,0,UIS(4),0,0));
				
			C2Combo = new TGComboBox(TVdef_hf3,-1);
			  C2Combo->Resize(UIS(80),UIS(22));
			  C2Combo->AddEntry(" --- ", 0);
			  C2Combo->AddEntry("Angle", 1);
			  C2Combo->AddEntry("Energy", 2);
			  C2Combo->AddEntry("N", 3);
			  C2Combo->AddEntry("dN", 4);
			  C2Combo->AddEntry("dN^2", 5);
			  if(*C2>=0 && *C2<=5) C2Combo->Select(*C2);
			  else C2Combo->Select(0);
			TVdef_hf3->AddFrame(C2Combo, new TGLayoutHints(kLHintsLeft |kLHintsTop,0,0,UIS(5),0));
			      
		TGHorizontalFrame* TVdef_hf6 = new TGHorizontalFrame(TVdef_vf, UIS(180), UIS(20), kFixedWidth);
		TVdef_vf->AddFrame(TVdef_hf6, new TGLayoutHints(kLHintsCenterX|kLHintsTop,0,0,UIS(10),0));
				        
		        TGTextButton* TVdef_apply = new TGTextButton(TVdef_hf6, "OK");
		        TVdef_hf6->AddFrame(TVdef_apply, new TGLayoutHints(kLHintsCenterX|kLHintsFillX,UIS(3),UIS(3),UIS(5),UIS(5)));
		        TVdef_apply->Connect("Clicked()","TVdefWindow",this, "ReadCombos()");
		        TVdef_apply->Resize(UIS(200), TVdef_apply->GetDefaultHeight());
		        
		        TGTextButton* TVdef_cancel = new TGTextButton(TVdef_hf6, "Cancel");
		        TVdef_hf6->AddFrame(TVdef_cancel, new TGLayoutHints(kLHintsCenterX|kLHintsFillX,UIS(3),UIS(3),UIS(5),UIS(5)));
		        TVdef_cancel->Connect("Clicked()","TVdefWindow",this,"Cancel()");
		        TVdef_cancel->Resize(UIS(200), TVdef_cancel->GetDefaultHeight());
   
   
			
     // Resize(TVdef_TextLabel->GetWidth()+50, TVdef_TextLabel->GetHeight()+60);
      
      // position relative to the parent's window
      CenterOnParent();
      
      SetWindowName("Define TV spectrum axes");
      Layout();
      MapSubwindows();
      MapWindow();
      gClient->WaitFor(this);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void TVdefWindow::ReadCombos(){
  
  *C1choice=C1Combo->GetSelected();
  *C2choice=C2Combo->GetSelected();
  
  CloseWindow();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void TVdefWindow::Cancel(){
 
  *C1choice=-1;
  *C2choice=-1;
  
  CloseWindow();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

TVdefWindow::~TVdefWindow(){
    SetCleanup(kDeepCleanup);
    Cleanup();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

///......oooOO0OOooo..........oooOO0OOooo..........oooOO0OOooo..........oooOO0OOooo....
///......oooOO0OOooo.ROOT definition Window class.oooOO0OOooo..........oooOO0OOooo....
///......oooOO0OOooo..........oooOO0OOooo..........oooOO0OOooo..........oooOO0OOooo....

ROOTdefWindow::ROOTdefWindow(const TGWindow *p, const TGWindow *main, Bool_t haveTH1, Bool_t haveTH2, Int_t* C1th1, Int_t* C2th1, Int_t* C3th1, Int_t* C1th2, Int_t* C2th2, Int_t* C3th2, Int_t* C4th2)
: TGTransientFrame(p,main,UIS(300),UIS(260), kFixedSize){
   
   if(!haveTH1 && !haveTH2) CloseWindow();
   
   C1th1choice=C1th1;
   C2th1choice=C2th1;
   C3th1choice=C3th1;
   
   C1th2choice=C1th2;
   C2th2choice=C2th2;
   C3th2choice=C3th2;
   C4th2choice=C4th2;
   
   readTH1=haveTH1;
   readTH2=haveTH2;
          
         TGVerticalFrame* ROOTdef_vf = new TGVerticalFrame(this, kSunkenFrame);
         AddFrame(ROOTdef_vf, new TGLayoutHints(kLHintsCenterX|kLHintsTop,UIS(5),UIS(5),UIS(5),UIS(5)));
	 
         TGHorizontalFrame* ROOTdef_hf = new TGHorizontalFrame(ROOTdef_vf, kSunkenFrame);
         ROOTdef_vf->AddFrame(ROOTdef_hf, new TGLayoutHints(kLHintsCenterX|kLHintsTop,UIS(5),UIS(5),UIS(5),UIS(5)));
		
		if(haveTH1){		  
			TGVerticalFrame* ROOTdef_th1_vf = new TGVerticalFrame(ROOTdef_hf);
			ROOTdef_hf->AddFrame(ROOTdef_th1_vf, new TGLayoutHints(kLHintsCenterX|kLHintsTop,UIS(5),UIS(5),UIS(5),UIS(5)));
			
				TGLabel* ROOTdef_th1_TextLabel = new TGLabel(ROOTdef_th1_vf, "TH1 histograms: ");
				ROOTdef_th1_vf->AddFrame(ROOTdef_th1_TextLabel, new TGLayoutHints(kLHintsTop|kLHintsCenterX,0,0,0,0));
			
				TGHorizontalFrame* ROOTdef_th1_hf2 = new TGHorizontalFrame(ROOTdef_th1_vf);
				ROOTdef_th1_vf->AddFrame(ROOTdef_th1_hf2, new TGLayoutHints(kLHintsCenterX|kLHintsTop,0,0,UIS(10),0));
								
					TGLabel* ROOTdef_th1_TextLabel2 = new TGLabel(ROOTdef_th1_hf2, "X-Axis: ");
					ROOTdef_th1_hf2->AddFrame(ROOTdef_th1_TextLabel2, new TGLayoutHints(kLHintsCenterY|kLHintsCenterX,0,0,0,0));
						
					  C1th1Combo = new TGComboBox(ROOTdef_th1_hf2,-1);
					  C1th1Combo->Resize(UIS(80),UIS(22));
					  C1th1Combo->AddEntry(" --- ", 0);
					  C1th1Combo->AddEntry("Angle", 1);
					  C1th1Combo->AddEntry("Energy", 2);
					  C1th1Combo->AddEntry("N", 3);
					  C1th1Combo->AddEntry("dN", 4);
					  C1th1Combo->AddEntry("dN^2", 5);
					  if(*C1th1>=0 && *C1th1<=4) C1th1Combo->Select(*C1th1);
					  else C1th1Combo->Select(0);
					ROOTdef_th1_hf2->AddFrame(C1th1Combo, new TGLayoutHints(kLHintsLeft |kLHintsTop,0,0,UIS(5),0));
					
				TGHorizontalFrame* ROOTdef_th1_hf3 = new TGHorizontalFrame(ROOTdef_th1_vf);
				ROOTdef_th1_vf->AddFrame(ROOTdef_th1_hf3, new TGLayoutHints(kLHintsCenterX|kLHintsTop,0,0,UIS(10),0));
								
					TGLabel* ROOTdef_th1_TextLabel3 = new TGLabel(ROOTdef_th1_hf3, "Bin content: ");
					ROOTdef_th1_hf3->AddFrame(ROOTdef_th1_TextLabel3, new TGLayoutHints(kLHintsCenterY|kLHintsCenterX,0,0,0,0));
						
					C2th1Combo = new TGComboBox(ROOTdef_th1_hf3,-1);
					  C2th1Combo->Resize(UIS(80),UIS(22));
					  C2th1Combo->AddEntry(" --- ", 0);
					  C2th1Combo->AddEntry("Angle", 1);
					  C2th1Combo->AddEntry("Energy", 2);
					  C2th1Combo->AddEntry("N", 3);
					  C2th1Combo->AddEntry("dN", 4);
					  C2th1Combo->AddEntry("dN^2", 5);
					  if(*C2th1>=0 && *C2th1<=5) C2th1Combo->Select(*C2th1);
					  else C2th1Combo->Select(0);
					ROOTdef_th1_hf3->AddFrame(C2th1Combo, new TGLayoutHints(kLHintsLeft |kLHintsTop,0,0,UIS(5),0));
					
				TGHorizontalFrame* ROOTdef_th1_hf4 = new TGHorizontalFrame(ROOTdef_th1_vf);
				ROOTdef_th1_vf->AddFrame(ROOTdef_th1_hf4, new TGLayoutHints(kLHintsCenterX|kLHintsTop,0,0,UIS(10),0));
								
					TGLabel* ROOTdef_th1_TextLabel4 = new TGLabel(ROOTdef_th1_hf4, "Bin content error: ");
					ROOTdef_th1_hf4->AddFrame(ROOTdef_th1_TextLabel4, new TGLayoutHints(kLHintsCenterY|kLHintsCenterX,0,0,0,0));
						
					C3th1Combo = new TGComboBox(ROOTdef_th1_hf4,-1);
					  C3th1Combo->Resize(UIS(80),UIS(22));
					  C3th1Combo->AddEntry(" --- ", 0);
					  C3th1Combo->AddEntry("Angle", 1);
					  C3th1Combo->AddEntry("Energy", 2);
					  C3th1Combo->AddEntry("N", 3);
					  C3th1Combo->AddEntry("dN", 4);
					  C3th1Combo->AddEntry("dN^2", 5);
					  if(*C3th1>=0 && *C3th1<=5) C3th1Combo->Select(*C3th1);
					  else C3th1Combo->Select(0);
					ROOTdef_th1_hf4->AddFrame(C3th1Combo, new TGLayoutHints(kLHintsLeft |kLHintsTop,0,0,UIS(5),0));
					      
					
		}
		
		if(haveTH2){		  
			TGVerticalFrame* ROOTdef_th2_vf = new TGVerticalFrame(ROOTdef_hf);
			ROOTdef_hf->AddFrame(ROOTdef_th2_vf, new TGLayoutHints(kLHintsCenterX|kLHintsTop,UIS(5),UIS(5),UIS(5),UIS(5)));
			
				TGLabel* ROOTdef_th2_TextLabel = new TGLabel(ROOTdef_th2_vf, "TH2 histograms: ");
				ROOTdef_th2_vf->AddFrame(ROOTdef_th2_TextLabel, new TGLayoutHints(kLHintsTop|kLHintsCenterX,0,0,0,0));
			
				TGHorizontalFrame* ROOTdef_th2_hf2 = new TGHorizontalFrame(ROOTdef_th2_vf);
				ROOTdef_th2_vf->AddFrame(ROOTdef_th2_hf2, new TGLayoutHints(kLHintsCenterX|kLHintsTop,0,0,UIS(10),0));
								
					TGLabel* ROOTdef_th2_TextLabel2 = new TGLabel(ROOTdef_th2_hf2, "X-Axis: ");
					ROOTdef_th2_hf2->AddFrame(ROOTdef_th2_TextLabel2, new TGLayoutHints(kLHintsCenterY|kLHintsCenterX,0,0,0,0));
						
					C1th2Combo = new TGComboBox(ROOTdef_th2_hf2,-1);
					  C1th2Combo->Resize(UIS(80),UIS(22));
					  C1th2Combo->AddEntry(" --- ", 0);
					  C1th2Combo->AddEntry("Angle", 1);
					  C1th2Combo->AddEntry("Energy", 2);
					  C1th2Combo->AddEntry("N", 3);
					  C1th2Combo->AddEntry("dN", 4);
					  C1th2Combo->AddEntry("dN^2", 5);
					  if(*C1th2>=0 && *C1th2<=4) C1th2Combo->Select(*C1th2);
					  else C1th2Combo->Select(0);
					ROOTdef_th2_hf2->AddFrame(C1th2Combo, new TGLayoutHints(kLHintsLeft |kLHintsTop,0,0,UIS(5),0));
							  
					
				TGHorizontalFrame* ROOTdef_th2_hf3 = new TGHorizontalFrame(ROOTdef_th2_vf);
				ROOTdef_th2_vf->AddFrame(ROOTdef_th2_hf3, new TGLayoutHints(kLHintsCenterX|kLHintsTop,0,0,UIS(10),0));
								
					TGLabel* ROOTdef_th2_TextLabel3 = new TGLabel(ROOTdef_th2_hf3, "Y-Axis: ");
					ROOTdef_th2_hf3->AddFrame(ROOTdef_th2_TextLabel3, new TGLayoutHints(kLHintsCenterY|kLHintsCenterX,0,0,0,0));
						
					C2th2Combo = new TGComboBox(ROOTdef_th2_hf3,-1);
					  C2th2Combo->Resize(UIS(80),UIS(22));
					  C2th2Combo->AddEntry(" --- ", 0);
					  C2th2Combo->AddEntry("Angle", 1);
					  C2th2Combo->AddEntry("Energy", 2);
					  C2th2Combo->AddEntry("N", 3);
					  C2th2Combo->AddEntry("dN", 4);
					  C2th2Combo->AddEntry("dN^2", 5);
					  if(*C2th2>=0 && *C2th2<=5) C2th2Combo->Select(*C2th2);
					  else C2th2Combo->Select(0);
					ROOTdef_th2_hf3->AddFrame(C2th2Combo, new TGLayoutHints(kLHintsLeft |kLHintsTop,0,0,UIS(5),0));
					      
					
				TGHorizontalFrame* ROOTdef_th2_hf4 = new TGHorizontalFrame(ROOTdef_th2_vf);
				ROOTdef_th2_vf->AddFrame(ROOTdef_th2_hf4, new TGLayoutHints(kLHintsCenterX|kLHintsTop,0,0,UIS(10),0));
								
					TGLabel* ROOTdef_th2_TextLabel4 = new TGLabel(ROOTdef_th2_hf4, "Bin content: ");
					ROOTdef_th2_hf4->AddFrame(ROOTdef_th2_TextLabel4, new TGLayoutHints(kLHintsCenterY|kLHintsCenterX,0,0,0,0));
						
					C3th2Combo = new TGComboBox(ROOTdef_th2_hf4,-1);
					  C3th2Combo->Resize(UIS(80),UIS(22));
					  C3th2Combo->AddEntry(" --- ", 0);
					  C3th2Combo->AddEntry("Angle", 1);
					  C3th2Combo->AddEntry("Energy", 2);
					  C3th2Combo->AddEntry("N", 3);
					  C3th2Combo->AddEntry("dN", 4);
					  C3th2Combo->AddEntry("dN^2", 5);
					  if(*C3th2>=0 && *C3th2<=5) C3th2Combo->Select(*C3th2);
					  else C3th2Combo->Select(0);
					ROOTdef_th2_hf4->AddFrame(C3th2Combo, new TGLayoutHints(kLHintsLeft |kLHintsTop,0,0,UIS(5),0));
					      
					
				TGHorizontalFrame* ROOTdef_th2_hf5 = new TGHorizontalFrame(ROOTdef_th2_vf);
				ROOTdef_th2_vf->AddFrame(ROOTdef_th2_hf5, new TGLayoutHints(kLHintsCenterX|kLHintsTop,0,0,UIS(10),0));
								
					TGLabel* ROOTdef_th2_TextLabel5 = new TGLabel(ROOTdef_th2_hf5, "Bin content error: ");
					ROOTdef_th2_hf5->AddFrame(ROOTdef_th2_TextLabel5, new TGLayoutHints(kLHintsCenterY|kLHintsCenterX,0,0,0,0));
						
					C4th2Combo = new TGComboBox(ROOTdef_th2_hf5,-1);
					  C4th2Combo->Resize(UIS(80),UIS(22));
					  C4th2Combo->AddEntry(" --- ", 0);
					  C4th2Combo->AddEntry("Angle", 1);
					  C4th2Combo->AddEntry("Energy", 2);
					  C4th2Combo->AddEntry("N", 3);
					  C4th2Combo->AddEntry("dN", 4);
					  C4th2Combo->AddEntry("dN^2", 5);
					  if(*C4th2>=0 && *C4th2<=5) C4th2Combo->Select(*C4th2);
					  else C4th2Combo->Select(0);
					ROOTdef_th2_hf5->AddFrame(C4th2Combo, new TGLayoutHints(kLHintsLeft |kLHintsTop,0,0,UIS(5),0));
		}
			      
        TGHorizontalFrame* ROOTdef_hf6 = new TGHorizontalFrame(ROOTdef_vf, UIS(180), UIS(20), kFixedWidth);
        ROOTdef_vf->AddFrame(ROOTdef_hf6, new TGLayoutHints(kLHintsCenterX|kLHintsTop,0,0,UIS(10),0));
				        
		TGTextButton* ROOTdef_apply = new TGTextButton(ROOTdef_hf6, "OK");
		ROOTdef_hf6->AddFrame(ROOTdef_apply, new TGLayoutHints(kLHintsCenterX|kLHintsFillX,UIS(3),UIS(3),UIS(5),UIS(5)));
		ROOTdef_apply->Connect("Clicked()","ROOTdefWindow",this, "ReadCombos()");
		ROOTdef_apply->Resize(UIS(200), ROOTdef_apply->GetDefaultHeight());
		
		TGTextButton* ROOTdef_cancel = new TGTextButton(ROOTdef_hf6, "Cancel");
		ROOTdef_hf6->AddFrame(ROOTdef_cancel, new TGLayoutHints(kLHintsCenterX|kLHintsFillX,UIS(3),UIS(3),UIS(5),UIS(5)));
		ROOTdef_cancel->Connect("Clicked()","ROOTdefWindow",this,"Cancel()");
		ROOTdef_cancel->Resize(UIS(200), ROOTdef_cancel->GetDefaultHeight());
			
     // Resize(ROOTdef_TextLabel->GetWidth()+50, ROOTdef_TextLabel->GetHeight()+60);
      
      // position relative to the parent's window
      CenterOnParent();
      
      SetWindowName("Define ROOT spectrum axes");
      Layout();
      MapSubwindows();
      MapWindow();
      gClient->WaitFor(this);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void ROOTdefWindow::ReadCombos(){
  
  if(readTH1){
	*C1th1choice=C1th1Combo->GetSelected();
	*C2th1choice=C2th1Combo->GetSelected();
	*C3th1choice=C3th1Combo->GetSelected();
  }
  
  if(readTH2){
	*C1th2choice=C1th2Combo->GetSelected();
	*C2th2choice=C2th2Combo->GetSelected();
	*C3th2choice=C3th2Combo->GetSelected();
	*C4th2choice=C4th2Combo->GetSelected();
  }
  
  CloseWindow();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void ROOTdefWindow::Cancel(){
 
  if(readTH1){
    *C1th1choice=-1;
    *C2th1choice=-1;
    *C3th1choice=-1;
  }
  
  if(readTH2){
    *C1th2choice=-1;
    *C2th2choice=-1;
    *C3th2choice=-1;
    *C4th2choice=-1;
  }
  
  CloseWindow();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

ROOTdefWindow::~ROOTdefWindow(){
    SetCleanup(kDeepCleanup);
    Cleanup();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

///......oooOO0OOooo..........oooOO0OOooo..........oooOO0OOooo..........oooOO0OOooo....
///......oooOO0OOoo.ROOTspec selection Window class.ooOO0OOooo..........oooOO0OOooo....
///......oooOO0OOooo..........oooOO0OOooo..........oooOO0OOooo..........oooOO0OOooo....

ROOTselectWindow::ROOTselectWindow(const TGWindow *p, const TGWindow *main, vector<TH1*> *TH1vec, vector<TH2*> *TH2vec, TFile* rootFile)
: TGTransientFrame(p,main,UIS(800),UIS(500), kFixedSize){
   
  TH1vecAdd=TH1vec;
  TH2vecAdd=TH2vec;
  
  rFile=rootFile;
  DirDepth=0;
          
      TGVerticalFrame* ROOTchoice_vf = new TGVerticalFrame(this, kSunkenFrame);
      AddFrame(ROOTchoice_vf, new TGLayoutHints(kLHintsExpandX  | kLHintsExpandY ,UIS(5),UIS(5),UIS(5),UIS(5)));
      
	TGHorizontalFrame* ROOTchoice_hf = new TGHorizontalFrame(ROOTchoice_vf, UIS(180), UIS(20));
	ROOTchoice_vf->AddFrame(ROOTchoice_hf, new TGLayoutHints(kLHintsExpandX | kLHintsExpandY,0,0,UIS(10),0));
	    
	TGGroupFrame *Dir_gf = new TGGroupFrame(ROOTchoice_hf,"directories");
 	Dir_gf->SetLayoutManager(new TGVerticalLayout(Dir_gf));
	ROOTchoice_hf->AddFrame(Dir_gf, new TGLayoutHints(kLHintsExpandX  | kLHintsExpandY ,UIS(2),UIS(2),UIS(2),UIS(2)));

		// list box
 		listDir = new TGListBox(Dir_gf);
		listDir->Connect("DoubleClicked(Int_t)", "ROOTselectWindow", this, "SelectDir(Int_t)");
 		Dir_gf->AddFrame(listDir, new TGLayoutHints(kLHintsExpandX  | kLHintsExpandY ,0,0,UIS(2),UIS(2)));
		listDir->SetMultipleSelections(kFALSE);

	TGGroupFrame *Histo_gf = new TGGroupFrame(ROOTchoice_hf,"Histograms");
 	Histo_gf->SetLayoutManager(new TGVerticalLayout(Histo_gf));
	ROOTchoice_hf->AddFrame(Histo_gf, new TGLayoutHints(kLHintsExpandX  | kLHintsExpandY ,UIS(2),UIS(2),UIS(2),UIS(2)));

		// list box
 		listHisto = new TGListBox(Histo_gf);
// 		listHisto->Connect("DoubleClicked(Int_t)", "ROOTselectWindow", this, "SelectHist(Int_t)");
		listHisto->Connect("DoubleClicked(Int_t)", "ROOTselectWindow", this, "Apply()");
// 		listHisto->Connect("Selected(Int_t)", "ROOTselectWindow", this, "SelectHist(Int_t)");
 		Histo_gf->AddFrame(listHisto, new TGLayoutHints(kLHintsExpandX  | kLHintsExpandY ,0,0,UIS(2),UIS(2)));
		listHisto->SetMultipleSelections(kFALSE);
	    
	TGHorizontalFrame* ROOTchoice_button_hf = new TGHorizontalFrame(ROOTchoice_vf, UIS(180), UIS(20), kFixedWidth);
	ROOTchoice_vf->AddFrame(ROOTchoice_button_hf, new TGLayoutHints(kLHintsCenterX|kLHintsTop,0,0,UIS(10),0));
      
		ApplyButton = new TGTextButton(ROOTchoice_button_hf,"Apply");
		ApplyButton->Connect("Clicked()","ROOTselectWindow",this,"Apply()");
		ROOTchoice_button_hf->AddFrame(ApplyButton, new TGLayoutHints(kLHintsLeft | kLHintsExpandX | kLHintsTop,UIS(5),0,UIS(5),0));
		
		CancelButton = new TGTextButton(ROOTchoice_button_hf,"Cancel");
		CancelButton->Connect("Clicked()","ROOTselectWindow",this,"Cancel()");
		ROOTchoice_button_hf->AddFrame(CancelButton, new TGLayoutHints(kLHintsLeft | kLHintsExpandX | kLHintsTop,UIS(5),0,UIS(5),0));
		
	 
		
      
      SearchROOTdir((TDirectory*) rFile, 0, 0);
      SearchROOThist((TDirectory*) rFile);
		
      // position relative to the parent's window
      CenterOnParent();
      
      SetWindowName("Choose ROOT spectrum");
      Layout();
      MapSubwindows();
      MapWindow();
           
  
      gClient->WaitForUnmap(this);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void ROOTselectWindow::SelectDir(Int_t id){
  SearchROOTdir(DirVec[id], id+1, DirDepthVec[id]+1);
  SearchROOThist(DirVec[id]);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void ROOTselectWindow::UpdateDirList(){
  
  listDir->RemoveAll();
  
  char entryText[512];
  char entryText2[512];
  
  for(unsigned int i=0; i<DirVec.size(); i++){
      sprintf(entryText, "%s", DirVec[i]->GetName());
      for(int j=0; j<DirDepthVec[i];j++){
	sprintf(entryText2, ": %s", entryText);
	sprintf(entryText, "%s", entryText2);
      }
      listDir->AddEntry(entryText, i);
  } 
  
  Layout();
  MapSubwindows();
  MapWindow(); 
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void ROOTselectWindow::SearchROOTdir(TDirectory* aDir, Int_t position, Int_t depth){
  TList* keyList = aDir->GetListOfKeys();
  TIter nextInDir(keyList);
  TObject *object;
  
  while ((object = nextInDir())) {
    if(((TKey*) object)->ReadObj()->InheritsFrom(TDirectory::Class())){
      TDirectory* nextDir = (TDirectory*) aDir->FindObjectAny(object->GetName());
      if(find(DirVec.begin(), DirVec.end(), nextDir)==DirVec.end()){
	DirVec.insert(DirVec.begin()+position, nextDir);
	DirDepthVec.insert(DirDepthVec.begin()+position, depth);
      }
    }
  }
  
  UpdateDirList();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void ROOTselectWindow::SearchROOThist(TDirectory* aDir){
  TList* keyList = aDir->GetListOfKeys();
  TIter nextInDir(keyList);
  TObject *object;
  
  Int_t foundHists=0;
  if(HistoVecTH1.size()) HistoVecTH1.clear();
  if(HistoVecTH2.size()) HistoVecTH2.clear();
  listHisto->RemoveAll();
  
  char buff[512];
  
  while ((object = nextInDir())) {
    if(((TKey*) object)->ReadObj()->InheritsFrom(TH2::Class())){
	HistoVecTH2.push_back((TH2*) ((TKey*) object)->ReadObj());
	HistoVecTH1.push_back(NULL);
	sprintf(buff, "(TH2) %s", (((TKey*) object)->ReadObj())->GetName());
	listHisto->AddEntry(buff, HistoVecTH1.size()-1);
	foundHists++;
    }else if(((TKey*) object)->ReadObj()->InheritsFrom(TH1::Class())){
	HistoVecTH1.push_back((TH1*) ((TKey*) object)->ReadObj());
	HistoVecTH2.push_back(NULL);
	sprintf(buff, "(TH1) %s", (((TKey*) object)->ReadObj())->GetName());
	listHisto->AddEntry(buff, HistoVecTH1.size()-1);
	foundHists++;
    }
  }
  
  Layout();
  MapSubwindows();
  MapWindow();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void ROOTselectWindow::SelectHist(Int_t id){
  TH2vecAdd->clear();
  TH1vecAdd->clear();
  
  if(HistoVecTH2[id]){
    TH2vecAdd->push_back(HistoVecTH2[id]);
  }else{
    TH1vecAdd->push_back(HistoVecTH1[id]);
  }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void ROOTselectWindow::Apply(){
  int sel=listHisto->GetSelected();
  
  if(sel==-1){
    new ShowMessage(0,this,const_cast<char*>("No Spectrum selected"));
    return;
  }
  
  SelectHist(sel);
  
  CloseWindow();
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void ROOTselectWindow::Cancel(){
  TH2vecAdd->clear();
  TH1vecAdd->clear();
  DeleteWindow();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

ROOTselectWindow::~ROOTselectWindow(){
}

///......oooOO0OOooo..........oooOO0OOooo..........oooOO0OOooo..........oooOO0OOooo....
///......oooOO0OOooo..........    Simple Plot Window class    ..........oooOO0OOooo....
///......oooOO0OOooo..........oooOO0OOooo..........oooOO0OOooo..........oooOO0OOooo....

SimplePlotWindow::SimplePlotWindow(const TGWindow *p, const TGWindow *main, TH1* hist) : TGTransientFrame(p,main,UIS(600),UIS(400), kFixedSize){
  
      theHisto=hist;
      
      // position relative to the parent's window
      CenterOnParent();
      
      TGVerticalFrame *PlotVFrame = new TGVerticalFrame(this,UIS(103),UIS(78),kVerticalFrame);
      AddFrame(PlotVFrame, new TGLayoutHints(kLHintsExpandX | kLHintsFillX | kLHintsExpandY | kLHintsFillY));
      
      TRootEmbeddedCanvas* Plot_single_embcanvas = new TRootEmbeddedCanvas("Data-Plot",PlotVFrame, UIS(200),UIS(400)); 
      PlotVFrame->AddFrame(Plot_single_embcanvas, new TGLayoutHints(kLHintsExpandX|kLHintsFillX|kLHintsExpandY|kLHintsTop,0,0,0,UIS(5)));
        
      Plot_single_canvas = Plot_single_embcanvas->GetCanvas();
      Plot_single_canvas->SetBorderMode(0);
      
      
      Plot_single_canvas->SetEditable(kTRUE);
      
      //slider
      Hslider = new TGDoubleHSlider(PlotVFrame, 190, kDoubleScaleBoth, -1,
				   kHorizontalFrame);
            Hslider->Connect("PositionChanged()", "SimplePlotWindow", this, "SliderMoved()");
            Hslider->SetRange(0,theHisto->GetNbinsX());
            Hslider->SetPosition(0,theHisto->GetNbinsX());
      
      PlotVFrame->AddFrame(Hslider, new TGLayoutHints(kLHintsExpandX|kLHintsFillX|kLHintsTop,UIS(5),UIS(5),0,0));
      
      if(theHisto->InheritsFrom(TH2::Class())){
	gStyle->SetPalette(1.);
	theHisto->Draw("colz");
      }else{      
	theHisto->Draw("histo");
      }
      
      SetWindowName("Lineshape plot");
      Layout();
      MapSubwindows();
      MapWindow();
      
      
      RaiseWindow();  
      
      gClient->WaitFor(this);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void SimplePlotWindow::SliderMoved(){
  theHisto->GetXaxis()->SetRange(Hslider->GetMinPosition(), Hslider->GetMaxPosition());
  Plot_single_canvas->Modified();
  Plot_single_canvas->Update();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

SimplePlotWindow::~SimplePlotWindow(){
    SetCleanup(kDeepCleanup);
    Cleanup();
}
