/// ****************************************************************
/// ** FILE: GUIalign.cxx
/// ** provides GUI for setting, saving and loading energy offsets to
/// ** the gamma-ray spectra
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#include "GUIalignSpec.h"
#include "uiscale.h"


//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

AlignSpecFrame::AlignSpecFrame(TGCompositeFrame* cont) : TGVerticalFrame(cont){
  
  InitFriends();
   
  cont->AddFrame(this, new TGLayoutHints(kLHintsExpandX | kLHintsExpandY | kLHintsFillY | kLHintsFillX, 0,0,0,0));
  
  char buff[100];
  
  TGCanvas* Scroll_Can = new TGCanvas(this, UIS(300), UIS(100));
  AddFrame(Scroll_Can, new TGLayoutHints(kLHintsExpandY | kLHintsCenterY | kLHintsExpandX | kLHintsCenterX));
  TGVerticalFrame* Scroll_VFrame = new TGVerticalFrame(Scroll_Can->GetViewPort(), 0, 0);
  Scroll_Can->SetContainer(Scroll_VFrame);
  
  for(int t=0; t<fManager3D->GetThetaBins(); t++){
      FrameVec.push_back(new TGHorizontalFrame(Scroll_VFrame,kHorizontalFrame));
      
	  sprintf(buff, "Angle %i (%.2fdeg)", t+1, fManager3D->GetTheta(t));
	  
	  LabelVec.push_back(new TGLabel(FrameVec[t], buff));
	  FrameVec[t]->AddFrame(LabelVec[t], new TGLayoutHints(kLHintsCenterX | kLHintsCenterY,0,UIS(10),UIS(2),UIS(2)));
	  
	  NumberVec.push_back(new TGNumberEntryField(FrameVec[t], -1,fManager3D->GetAlignment(t), TGNumberFormat::kNESReal,TGNumberFormat::kNEAAnyNumber));
	  FrameVec[t]->AddFrame(NumberVec[t], new TGLayoutHints(kLHintsCenterX | kLHintsCenterY,0,0,UIS(2),UIS(2)));
	  
      Scroll_VFrame->AddFrame(FrameVec[t], new TGLayoutHints(kLHintsCenterX | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
  }     
  
  TGHorizontalFrame* ButtonHFrame = new TGHorizontalFrame(Scroll_VFrame,kHorizontalFrame);
  
      ApplyButton=new TGTextButton(ButtonHFrame,"Apply Values");
      ApplyButton->SetTextJustify(36);
      ApplyButton->SetMargins(0,0,0,0);
      ApplyButton->SetWrapLength(-1);
      ApplyButton->Resize(UIS(15),UIS(22));
      ApplyButton->Connect("Clicked()","AlignSpecFrame",this,"ApplyVals()");
      ButtonHFrame->AddFrame(ApplyButton, new TGLayoutHints(kLHintsCenterX | kLHintsTop,0,UIS(5),UIS(5),0));
      
      ClearButton=new TGTextButton(ButtonHFrame,"Clear Values");
      ClearButton->SetTextJustify(36);
      ClearButton->SetMargins(0,0,0,0);
      ClearButton->SetWrapLength(-1);
      ClearButton->Resize(UIS(15),UIS(22));
      ClearButton->Connect("Clicked()","AlignSpecFrame",this,"ResetForm()");
      ButtonHFrame->AddFrame(ClearButton, new TGLayoutHints(kLHintsCenterX | kLHintsTop,0,UIS(5),UIS(5),0));
  
  Scroll_VFrame->AddFrame(ButtonHFrame, new TGLayoutHints(kLHintsCenterX | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
  
     
  
  TGHorizontalFrame* ButtonHFrame2 = new TGHorizontalFrame(Scroll_VFrame,kHorizontalFrame);
  
      ExportButton=new TGTextButton(ButtonHFrame2,"Export Values");
      ExportButton->SetTextJustify(36);
      ExportButton->SetMargins(0,0,0,0);
      ExportButton->SetWrapLength(-1);
      ExportButton->Resize(UIS(15),UIS(22));
      ExportButton->Connect("Clicked()","AlignSpecFrame",this,"Export()");
      ButtonHFrame2->AddFrame(ExportButton, new TGLayoutHints(kLHintsCenterX | kLHintsTop,0,UIS(5),UIS(5),0));
      
      ImportButton=new TGTextButton(ButtonHFrame2,"Import Values");
      ImportButton->SetTextJustify(36);
      ImportButton->SetMargins(0,0,0,0);
      ImportButton->SetWrapLength(-1);
      ImportButton->Resize(UIS(15),UIS(22));
      ImportButton->Connect("Clicked()","AlignSpecFrame",this,"Import()");
      ButtonHFrame2->AddFrame(ImportButton, new TGLayoutHints(kLHintsCenterX | kLHintsTop,0,UIS(5),UIS(5),0));
  
  Scroll_VFrame->AddFrame(ButtonHFrame2, new TGLayoutHints(kLHintsCenterX | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
  
  MapSubwindows();    
  Layout();
  MapWindow();  
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

AlignSpecFrame::~AlignSpecFrame(){
    SetCleanup(kDeepCleanup);
    Cleanup();
    NumberVec.clear();
    LabelVec.clear();
    FrameVec.clear();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void AlignSpecFrame::ApplyVals(){  
  for(int t=0; t<fManager3D->GetThetaBins(); t++){
      fManager3D->SetAlignment(t, NumberVec[t]->GetNumber());
  }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void AlignSpecFrame::ResetForm(){
  for(int t=0; t<fManager3D->GetThetaBins(); t++){
      fManager3D->SetAlignment(t, 0);
      NumberVec[t]->SetNumber(0.);
  }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void AlignSpecFrame::Export(){
  const char *filetypes[] = {  "ACPAD spectrum alignment",    "*.align",
                                        "All files",     "*",
                                        0,               0 };
  TGFileInfo fi;
  fi.fFileTypes = filetypes;
  fi.fIniDir    = StrDup(SessionHandler::getInstance()->GetCWD());
  fi.fOverwrite = kFALSE;
  new TGFileDialog(fClient->GetRoot(), this, kFDSave, &fi);
  
  string tmp_string;
  if(fi.fFilename){
      tmp_string = string(fi.fFilename);
                
      //check for file ending - must be "*.dsam"
      if(tmp_string.substr(tmp_string.length() -6,6)!= ".align"){
          tmp_string.append(".align");
      }
      
      cout << "** Exporting Spec align parameters to file '" << tmp_string << "'" << endl;
      
      ofstream of(const_cast<char*>(tmp_string.c_str()), ios::out | ios::trunc); // output file
      of << fManager3D->GetThetaBins() << endl;
      for(int i=0; i<fManager3D->GetThetaBins(); i++){
        of << fManager3D->GetTheta(i) << "  " << fManager3D->GetAlignment(i) << endl;
      }
      of. close();
      
      
  }else{
      new ShowMessage(0,0, (char*) "Didn't receive a valid filename, parameters not exported!");
      return;
  }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void AlignSpecFrame::Import(){
  const char *filetypes[] = {  "spectrum alignment",    "*.align",
                                        "All files",     "*",
                                        0,               0 };
					
  SessionHandler *sHandler = SessionHandler::getInstance();
					
  TGFileInfo fi;
  fi.fFileTypes = filetypes;
  fi.fIniDir    = StrDup(sHandler->GetCWD());
  new TGFileDialog(fClient->GetRoot(), this, kFDOpen, &fi);
  
  if(fi.fFilename){
      ifstream fs; 
      
      string tmp_string(fi.fFilename);
      
      cout << "** Importing Spec align parameters from file '" << tmp_string << "'" << endl;
      fs.open(const_cast<char*>(tmp_string.c_str())); // data file
      
      string OneLine;
      Int_t linecount=0;
      
      //read first line (contains the response function type)
      getline(fs, OneLine);
      istringstream isst;
      isst.clear();
      isst.str(OneLine);
      
      //Read the first line as an integer
      Int_t theta_bins=0;
      isst >> theta_bins;
      
      char mess[200];
      
      Double_t angle;
      Double_t par;
      isst.clear();
      
      bool problems_angle=false;
      
      //check if number polar angle bins in the file is the same as set in the FitManger3D
      if(theta_bins != fManager3D->GetThetaBins()){
            sprintf(mess, "The alignment file contains data for %i angle bins, \nbut in the current session there are %i angle bins.\n\n Do you want to import the data anyways?", theta_bins, fManager3D->GetThetaBins());
            bool dec;
            new ShowYesNo(gClient->GetRoot(), this, mess, dec);
            if(!dec) return;
            else{
                //read as many data points as possible
                while(!fs.eof() && linecount < fManager3D->GetThetaBins() && linecount < theta_bins){
                    getline(fs, OneLine);
                    if(!OneLine.empty()){   //drop empty lines
                      isst.str(OneLine);
                      isst >> angle >> par;
                      isst.clear();
                      
                      //Set paramter in FitManager3D's alignment list
                      fManager3D->SetAlignment(linecount, par);
		      //If alignment is fitted simultaneously, update the corresponding fit parameters as well
                      if(sHandler->GetSInfoPointer()->SimFitAlignment){
			  (*(fManager3D->GetAlignmentParListPointer())).start[linecount] = par;
		      }
                      
                      linecount++;
                    }
                }
            }
      }else{
                //read all data points
                while(!fs.eof() && linecount < fManager3D->GetThetaBins() && linecount < theta_bins){
                    getline(fs, OneLine);
                    if(!OneLine.empty()){   //drop empty lines
                      isst.str(OneLine);
                      isst >> angle >> par;
                      isst.clear();
                      
                      //Set paramter in FitManager3D's alignment list
                      fManager3D->SetAlignment(linecount, par);
		      //If alignment is fitted simultaneously, update the corresponding fit parameters as well
                      if(sHandler->GetSInfoPointer()->SimFitAlignment){
			  (*(fManager3D->GetAlignmentParListPointer())).start[linecount] = par;
		      }
		      
                      //check if angles given in the file coincide with the angles in this session
                      if(fabs(angle - fManager3D->GetTheta(linecount))>1e-4){
			problems_angle=true;
			cout << "Reading angle " << angle << ", in this data it should be " << fManager3D->GetTheta(linecount) << endl;
		      }
                      
                      linecount++;
                    }
                }
      
      }
      fs.close();
      
      //If alignment is fitted simultaneously, distribute the corresponding fit parameters
      if(sHandler->GetSInfoPointer()->SimFitAlignment) fManager3D->ConstructCommonParList();
      
      if(problems_angle){
        new ShowMessage(gClient->GetRoot(), this, (char*) "At least one of the angles given in the alignment file doesn't coincide with the angles in this session.");
      }
  }else{
      new ShowMessage(gClient->GetRoot(), this, (char*) "Cannot process file. Parameters not importet.");
      return;
  }
  
  //Update form
   for(int t=0; t<fManager3D->GetThetaBins(); t++){
      NumberVec[t]->SetNumber(fManager3D->GetAlignment(t));
  }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void AlignSpecFrame::InitFriends(){
  fManager3D = FitManager3D::getInstance();
}

