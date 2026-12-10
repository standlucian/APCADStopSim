/// ****************************************************************
/// ** FILE: rootapp.cc
/// ** Interface to ROOT instance, provides start window GUI (narrow window)
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#include "rootapp.h"
#include "uiscale.h"

using std::ios;
using namespace std;

UInt_t RootApp::n_mainwindow_buttons=8;

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

RootApp::RootApp(const TGWindow *win) : TGMainFrame(win,UIS(200),UIS(n_mainwindow_buttons*35+210), kFixedSize)
{  
   myRoot = win;
  
   ///This Constructor defines the main application window  
   
   //instances of other classes:
   sHandler = SessionHandler::getInstance();
   mReader = MatrixReader::getInstance();
   decayer = NULL;
   
   //TStyle instance
   gStyle = new TStyle();
   
   //pointer to SessionHandler's SessionInfo
   sInfo = sHandler->GetSInfoPointer();

   button_frame = new TGVerticalFrame(this, UIS(200), UIS(n_mainwindow_buttons*35+210));
   
   TGVerticalFrame *LogoButtonFrame = new TGVerticalFrame(button_frame,UIS(192),UIS(192),kVerticalFrame| kFixedSize);   
      //logo
      LogoButton = new TGTextButton(LogoButtonFrame, "A nalysis\nP rogram for\nC ontinuous\nA ngle\nD SAM");
      LogoButton->Resize(LogoButton->GetWidth(), LogoButton->GetWidth()+UIS(4));
      LogoButton->Connect("Clicked()","RootApp",this, "ShowProgInfo()");   
      LogoButton->SetFont(fClient->GetFont(UIFont("-*-courier-bold-r-*-*-22-*-*-*-*-*-*-*"))->GetFontStruct());
      LogoButton->SetTextColor(0x700000);
      
   LogoButtonFrame->AddFrame(LogoButton, new TGLayoutHints(kLHintsExpandX | kLHintsFillX | kLHintsExpandY | kLHintsFillY,UIS(2),UIS(2),UIS(2),UIS(2)));
   button_frame->AddFrame(LogoButtonFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
   
   // Exit button is always the last...
   const char* button_name[] = {
       "&New Session", "&Load Session", "Load last &Autosave", "Save to &File", "&Save to Autosave", "&Close Session", "Simulate &Ion Stopping", "&Exit"
   };
   for (UInt_t ind = 0; ind < n_mainwindow_buttons; ++ind) {
      buttons.push_back(new TGTextButton(button_frame, button_name[ind], ind));
      button_frame->AddFrame(buttons[ind], new TGLayoutHints(kLHintsLeft|kLHintsExpandX|kLHintsExpandY |
                                    kLHintsFillX|kLHintsFillY,UIS(3),UIS(3),UIS(5),0));
      buttons[ind]->Connect("Clicked()","RootApp",this,"DoButton()");
   }

   AddFrame(button_frame, new TGLayoutHints(kLHintsCenterX|kLHintsExpandX|kLHintsExpandY |
                                    kLHintsFillX|kLHintsFillY,UIS(2),UIS(2),UIS(2),UIS(8)));
   
   buttons[3]->SetEnabled(kFALSE);
   buttons[4]->SetEnabled(kFALSE);
   buttons[5]->SetEnabled(kFALSE);

   // exit on close window
   Connect("CloseWindow()","TApplication",gApplication,"Terminate(=0)");
   
   // Set a name to the main frame
   SetWindowName("APCAD");

   // position the main window on the screen
   SetWMPosition(100,0);

   MapSubwindows();
   Layout();
   MapWindow();
   
   SesWin = NULL;
   ChooseSesWin = NULL;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

RootApp::~RootApp()
{
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void RootApp::ShowProgInfo(){
  new ShowMessage(myRoot, this, (char*) "Analysis Program for Continuous Angle DSAM\n\nVersion 1.0, 2016\n\nwritten by:\nChristian Stahl\nInstitute for nuclear physics\nTechnical University of Darmstadt, Germany\n\nstahl@ikp.tu-darmstadt.de");
 
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void RootApp::DoButton(){  
   TGButton* button = (TGButton*)gTQSender;
   UInt_t id = button->WidgetId();

   switch (id) {
   case 0: {                   /// New Session
      
	//ask for data file      
	new LoadDataWindow(myRoot, this, true, &tmp_string);
	
	if(tmp_string!=""){
	  sHandler->NewSession(const_cast<char*>(tmp_string.c_str()));
	  OpenSesWin();
	}
	  
	break;
   }
   case 1: {                   /// Load Session
     // Select file to load session from with a "load file" window
	const char *filetypes[] = { "APCAD Session files",    "*.dsam",
				    "All files",     "*",
				    0,               0 };
				    
	TGFileInfo fi;
	fi.fFileTypes = filetypes;
	fi.fIniDir    = StrDup(sHandler->GetCWD());
	new TGFileDialog(fClient->GetRoot(), this, kFDOpen, &fi);
	
	if(fi.fFilename) OpenSession(fi.fFilename); 

	break;
   }
   case 2: {                   /// Load last Autosave
	if(sHandler->Load(sHandler->GetAutosaveLoc(),0, true)){
	  OpenSesWin();
	}
	break;
   }
   case 3: {                   /// Save to File
     // Select file to save session from with a "save file" window
	const char *filetypes[] = {  "ACPAD Session files",    "*.dsam",
					"All files",     "*",
					0,               0 };
					
	TGFileInfo fi;
	fi.fFileTypes = filetypes;
	fi.fIniDir    = StrDup(sHandler->GetCWD());
	fi.fOverwrite = kTRUE;         //overwrite without asking - I check that myself
	new TGFileDialog(fClient->GetRoot(), this, kFDSave, &fi);
	
	string tmp_string;
	if(fi.fFilename){
	    tmp_string = string(fi.fFilename);
	    
	    //check for file ending - must be "*.dsam"
	    if(tmp_string.substr(tmp_string.length() -5,5)!= ".dsam"){
		  tmp_string.append(".dsam");
	    }
	    
	    sHandler->Save(true, const_cast<char*>(tmp_string.c_str()), false); 
	}
	
	break;
   }
   case 4: {                   /// Save to Autosave
	sHandler->AutoSave();
	break;
   }
   case 5: {                   /// Close Session
	delete SesWin;
	SesWin=NULL;
	break;
   }
   case 6:{                     /// Simulate Ion Stopping
	new StopSim(myRoot, this);
	break;
   }
   case 7:{                     /// Exit
	delete SesWin; //close session first
	SesWin=NULL;
	gApplication->Terminate(0);
	break;
   }
   } // end switch(id)
}
  
//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void RootApp::OpenSession(char filename[]){
      OpenSes_filename=filename;
      
      //get a vector with descriptions of the saved sessions in the selected file
      descriptions.clear();
      if(!sHandler->GetFileContentShortInfo(filename, &descriptions)) return;
      
      Int_t n_sessions = descriptions.size();
            
      if(n_sessions<=0){
         new ShowMessage(myRoot, this, (char*) "NO SESSIONS");
         return;
      }else if(n_sessions==1){	//only one session - open that one
	 sHandler->Load(const_cast<char*>(OpenSes_filename.c_str()),0, false);
	 OpenSesWin();
         return;
      }
      
      //if there are sessions in the file, open a window and create a list box with a list of the entries
      ChooseSesWin = new ChooseSessionWindow(myRoot, this, filename);

}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

string RootApp::OpenFile(const char *ftypes[]){
  
            TGFileInfo fi;
            fi.fFileTypes = ftypes;
            fi.fIniDir    = StrDup(sHandler->GetCWD());
            new TGFileDialog(fClient->GetRoot(), this, kFDOpen, &fi);
	    
	    if(!fi.fFilename){
	      return (char*) "0";
	    }
	    string fname(fi.fFilename);
	    return fname;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

string RootApp::SaveFile(const char *ftypes[]){
  
            TGFileInfo fi;
            fi.fFileTypes = ftypes;
            fi.fIniDir    = StrDup(sHandler->GetCWD());
	    fi.fOverwrite = kFALSE;         //overwrite without asking - I check that myself
            new TGFileDialog(fClient->GetRoot(), this, kFDSave, &fi);
	    
	    if(!fi.fFilename){
	      return (char*) "0";
	    }
	    string fname(fi.fFilename);
	    return fname;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

string RootApp::GetValue(char Mess[]){
  /// no cleanup need - that's done by 'CloseWindow' ????????????
  GetVal_window = new TGTransientFrame(fClient->GetRoot(), this, UIS(250), UIS(50));
  //GetVal_frame = new TGVerticalFrame(GetVal_window);
  GetVal_TextLabel = new TGLabel(GetVal_window, Mess);
  GetVal_TextLabel->SetTextJustify(kTextCenterY | kTextCenterX);
  GetVal_window->AddFrame(GetVal_TextLabel, new TGLayoutHints(kLHintsTop|kLHintsCenterX|kLHintsExpandY|kLHintsFillX|kLHintsFillY,UIS(10),UIS(10),0,0));

  GetVal_text_frame = new TGHorizontalFrame(GetVal_window);  
	  GetVal_Text = new TGTextEntry(GetVal_text_frame, new TGTextBuffer(50),-1,kSunkenFrame);
	  GetVal_Text->SetMaxLength(50);
	  GetVal_Text->SetAlignment(kTextLeft);
	  GetVal_Text->SetText("");
 	  GetVal_Text->Resize(UIS(50),GetVal_Text->GetDefaultHeight());
	  GetVal_text_frame->AddFrame(GetVal_Text, new TGLayoutHints(kLHintsTop|kLHintsCenterX|kLHintsExpandX,0,0,UIS(10),UIS(15)));  
  GetVal_window->AddFrame(GetVal_text_frame, new TGLayoutHints(kLHintsCenterX|kLHintsExpandX|kLHintsTop,UIS(20),UIS(20),0,0));
   
  GetVal_button_frame = new TGHorizontalFrame(GetVal_window);
          GetVal_button = new TGTextButton(GetVal_button_frame, "Set");
          GetVal_button_frame->AddFrame(GetVal_button, new TGLayoutHints(kLHintsTop|kLHintsCenterX|kLHintsExpandX,0,UIS(5),0,0));
          GetVal_button->Connect("Clicked()","RootApp",this,"SetVal()");
          GetVal_button->Resize(UIS(100), GetVal_button->GetDefaultHeight()); 
  GetVal_window->AddFrame(GetVal_button_frame, new TGLayoutHints(kLHintsCenterX|kLHintsExpandX|kLHintsBottom,UIS(20),UIS(20),0,UIS(10)));
  
  GetVal_window->Resize(GetVal_TextLabel->GetWidth()+UIS(50), GetVal_TextLabel->GetHeight()+UIS(80));    
  
  // position relative to the parent's window
  GetVal_window->CenterOnParent();

  GetVal_window->SetWindowName("Check this out:");
  GetVal_window->MapSubwindows();
  GetVal_window->Layout();
  
  GetVal_window->MapWindow();  

  gClient->WaitForUnmap(GetVal_window);

  return ReturnVal;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void RootApp::SetVal(){
  ReturnVal=stringify(GetVal_Text->GetText());
  delete GetVal_Text;
  delete GetVal_text_frame;
  
  GetVal_window->CloseWindow();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void RootApp::OpenSesWin(){
        //activate save/close session buttons
        buttons[3]->SetEnabled(kTRUE);
        buttons[4]->SetEnabled(kTRUE);
        buttons[5]->SetEnabled(kTRUE);
        
        //forbid opening another session
         buttons[0]->SetEnabled(kFALSE);
         buttons[1]->SetEnabled(kFALSE);
         buttons[2]->SetEnabled(kFALSE);
        
        fManager3D = FitManager3D::getInstance();
        mReader = MatrixReader::getInstance();
        
        if(SesWin) delete SesWin;
        SesWin = new SessionWindow(myRoot, this);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void RootApp::CloseSesWin(){
   //allow opening another session
   buttons[0]->SetEnabled(kTRUE);
   buttons[1]->SetEnabled(kTRUE);
   buttons[2]->SetEnabled(kTRUE);
   
   //no saving/closing without session   
   buttons[3]->SetEnabled(kFALSE);
   buttons[4]->SetEnabled(kFALSE);
   buttons[5]->SetEnabled(kFALSE);
   
   if(SesWin){
     SesWin->CloseWindow();
     SesWin->UnmapWindow();
     delete SesWin;
     SesWin=NULL;
   }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void RootApp::SetButtonState(int id, bool state){
  buttons[id]->SetEnabled(state);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void RootApp::SesWinExternalClose(){
  //don't delete SesWin Object
  
   //allow opening another session
   buttons[0]->SetEnabled(kTRUE);
   buttons[1]->SetEnabled(kTRUE);
   buttons[2]->SetEnabled(kTRUE);
   
   //no saving/closing without session   
   buttons[3]->SetEnabled(kFALSE);
   buttons[4]->SetEnabled(kFALSE);
   buttons[5]->SetEnabled(kFALSE);
   
   SesWin=NULL;
}

///....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....
///....oooOO0OOooo........      Open Session Window     ........oooOO0OOooo....
///....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

ChooseSessionWindow::ChooseSessionWindow(const TGWindow *p, const TGWindow *main, char filename[]) : TGTransientFrame(p,main,UIS(500),UIS(350), kFixedSize){    
    rApp=reinterpret_cast<RootApp*>(const_cast<TGWindow*>(main));
    
    OpenSes_filename=filename;
    descriptions.clear();
    
    SessionHandler::getInstance()->GetFileContentShortInfo(filename, &descriptions);
      
    Int_t n_sessions = descriptions.size();
     
    OpenSes_upper_frame = new TGHorizontalFrame(this);
    OpenSes_LBoxGFrame = new TGGroupFrame(OpenSes_upper_frame,"Sessions in file", kVerticalFrame);
    OpenSes_LBoxGFrame->SetTitlePos(TGGroupFrame::kLeft);

    OpenSes_ListBox = new TGListBox(OpenSes_LBoxGFrame);
            
    char tmp[20];
    OpenSes_ListBox->RemoveAll();
    for (int i = 0; i < n_sessions; i++) {
            sprintf(tmp, "Session %i", i+1);
            OpenSes_ListBox->AddEntry(tmp, i);
    }
    OpenSes_ListBox->Select(n_sessions-1, kTRUE);
      
            OpenSes_ListBox->Resize(UIS(120),UIS(280));
            OpenSes_ListBox->Connect("Selected(Int_t)","ChooseSessionWindow",this,"ShowSesInfo()");
            
            OpenSes_LBoxGFrame->AddFrame(OpenSes_ListBox,new TGLayoutHints(kLHintsLeft|kLHintsTop|kLHintsExpandY|kLHintsFillY,0,0,UIS(10),0));
            OpenSes_upper_frame->AddFrame(OpenSes_LBoxGFrame,new TGLayoutHints(kLHintsLeft|kLHintsTop|kLHintsExpandY|kLHintsFillY,UIS(5),0,UIS(10),0));
                                         
        // Text field for showing information on the saved session
            OpenSes_TextGFrame = new TGGroupFrame(OpenSes_upper_frame,"Session Description", kVerticalFrame);
            OpenSes_TextLabel = new TGLabel(OpenSes_TextGFrame, "Chosse session and click 'Show Info'\nto get information on the saved session");
            OpenSes_TextLabel->SetTextJustify(kTextTop | kTextLeft);
            OpenSes_TextGFrame->AddFrame(OpenSes_TextLabel, new TGLayoutHints(kLHintsLeft|kLHintsTop|kLHintsExpandX|kLHintsFillX|kLHintsExpandY|kLHintsFillY,0,0,UIS(3),0));
            OpenSes_upper_frame->AddFrame(OpenSes_TextGFrame,new TGLayoutHints(kLHintsRight|kLHintsTop|kLHintsExpandX|kLHintsFillX|kLHintsExpandY|kLHintsFillY,UIS(5),UIS(5),UIS(10),0));          
            AddFrame(OpenSes_upper_frame, new TGLayoutHints(kLHintsRight|kLHintsTop|kLHintsExpandX|kLHintsFillX|kLHintsExpandY|kLHintsFillY,0,0,0,UIS(3)));
            
        // "Load", "Show Info" and "Cancel" buttons
            loadses_button_frame = new TGHorizontalFrame(this);
            
            OpenSes_button_1 = new TGTextButton(loadses_button_frame, "Load Session");
            loadses_button_frame->AddFrame(OpenSes_button_1, new TGLayoutHints(kLHintsLeft|kLHintsExpandX|kLHintsExpandY|kLHintsFillX|kLHintsFillY,UIS(3),UIS(3),UIS(5),0));
            OpenSes_button_1->Connect("Clicked()","ChooseSessionWindow",this,"ChooseSession()");
            
            OpenSes_button_2 = new TGTextButton(loadses_button_frame, "Show Info");
            loadses_button_frame->AddFrame(OpenSes_button_2, new TGLayoutHints(kLHintsLeft|kLHintsExpandX|kLHintsExpandY|kLHintsFillX|kLHintsFillY,UIS(3),UIS(3),UIS(5),0));
            OpenSes_button_2->Connect("Clicked()","ChooseSessionWindow",this,"ShowSesInfo()");
            
            OpenSes_button_3 = new TGTextButton(loadses_button_frame, "Cancel");
            loadses_button_frame->AddFrame(OpenSes_button_3, new TGLayoutHints(kLHintsLeft|kLHintsExpandX|kLHintsExpandY|kLHintsFillX|kLHintsFillY,UIS(3),UIS(3),UIS(5),0));
            OpenSes_button_3->Connect("Clicked()","ChooseSessionWindow",this,"CloseWindow()");
            
            OpenSes_button_1->Resize(UIS(100), OpenSes_button_1->GetDefaultHeight());
            OpenSes_button_2->Resize(UIS(100), OpenSes_button_2->GetDefaultHeight());
            OpenSes_button_3->Resize(UIS(100), OpenSes_button_3->GetDefaultHeight());
            
            AddFrame(loadses_button_frame, new TGLayoutHints(kLHintsCenterX|kLHintsExpandX|kLHintsBottom,UIS(20),UIS(20),0,UIS(10)));

        CenterOnParent(kTRUE, TGTransientFrame::kLeft);

      SetWindowName("Load Session");
      Layout();
      MapSubwindows();
      
      // position relative to the parent's window
      CenterOnParent(TGTransientFrame::kTopRight);

      MapWindow();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

ChooseSessionWindow::~ChooseSessionWindow(){
    SetCleanup(kDeepCleanup);
    Cleanup();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void ChooseSessionWindow::ChooseSession(){
  OpenSes_selected=OpenSes_ListBox->GetSelected();
   
  SessionHandler::getInstance()->Load(const_cast<char*>(OpenSes_filename.c_str()), OpenSes_selected, false);
  
  rApp->OpenSesWin();
  
  CloseWindow();
  UnmapWindow();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void ChooseSessionWindow::ShowSesInfo(){
   TGString newtext;
   
   OpenSes_selected=OpenSes_ListBox->GetSelected();
   newtext+=("Data: ");
   
   //show data and stop filename without the path
   tmp_string = descriptions[OpenSes_selected].data_file;
   last_pos = tmp_string.find_last_of('/');
   if(last_pos!=string::npos){
     tmp_string = tmp_string.substr(last_pos+1, tmp_string.length());
   }     
   newtext+=tmp_string;
   newtext+=("\nStopping Matrix: ");

   
   tmp_string = descriptions[OpenSes_selected].stop_file;
   last_pos = tmp_string.find_last_of('/');
   if(last_pos!=string::npos){
     tmp_string = tmp_string.substr(last_pos+1, tmp_string.length());
   }     
   newtext+=tmp_string;
   
   OpenSes_TextLabel->SetText(newtext);  
}
