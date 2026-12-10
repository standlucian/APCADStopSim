/// ****************************************************************
/// ** FILE: rootapp.cc
/// ** Interface to ROOT instance, provides start window GUI (narrow window)
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#ifndef rootapp_h
#define rootapp_h 1

#include <vector>

#include "RQ_OBJECT.h"
//root classes needed

#include "TGFrame.h"
#include "TGNumberEntry.h"
#include "TGLabel.h"
#include "TGButton.h"

#include "sessionhandler.h"
#include "fitmanager3D.h"
#include "readmatrix.h"
#include "decayhandler.h"
#include "stopsim.h"
#include "GUIsessionWindow.h"

#include "GUIdialogs.h"

class SessionWindow;
class ChooseSessionWindow;

using std::ios;
using namespace std;

class RootApp : public TGMainFrame {
  RQ_OBJECT("RootApp")

public:
   RootApp(const TGWindow *win);
   
   virtual ~RootApp();
   
   void CloseSesWin();
   
   void DoButton();
   
   string GetValue(char Mess[]); 
      
   SessionWindow* GetSesWin(){return SesWin;};
   
   void OpenSession(char filename[]);
   
   void OpenSesWin();
   
   string OpenFile(const char *ftypes[]);
   
   string SaveFile(const char *ftypes[]);
   
   void SesWinExternalClose();
   
   void SetVal();
   
   void ShowProgInfo();
     
   static UInt_t n_mainwindow_buttons;
   
   void SetButtonState(int id, bool state);
   
   ClassDef(RootApp,0) //GUI example
   
   //public objects:
   
   
private:
  
   const TGWindow *myRoot;
   
   //instances of other classes:
   FitManager3D* fManager3D;
   SessionHandler* sHandler;
   DecayHandler* decayer;
   MatrixReader* mReader;
   SessionWindow* SesWin;
   ChooseSessionWindow* ChooseSesWin;
  
   //variables
   string OpenSes_filename;
   string tmp_string;
   TList                *fCleanup; 
   vector<sessionInfo> descriptions;
   sessionInfo* sInfo;
   
   //main menu items
   TGTextButton* LogoButton;
   TGVerticalFrame* button_frame;
   vector<TGTextButton*> buttons;  
   
   //Return value window objects and variables
   TGLabel* GetVal_TextLabel;
   TGTransientFrame* GetVal_window;
   TGVerticalFrame* GetVal_frame;
   TGHorizontalFrame* GetVal_button_frame, *GetVal_text_frame;
   TGTextButton *GetVal_button;
   TGTextEntry* GetVal_Text;
   string ReturnVal;
};

using std::ios;
using namespace std;

class ChooseSessionWindow : public TGTransientFrame {
  RQ_OBJECT("ChooseSessionWindow")

public:
  
   ChooseSessionWindow(const TGWindow *p, const TGWindow *main, char filename[]);
   ~ChooseSessionWindow();
   
   void ChooseSession();
   
   void ShowSesInfo();
   
   ClassDef(ChooseSessionWindow,0)

private:
   RootApp* rApp;
   vector<sessionInfo> descriptions;
   string OpenSes_filename;
   string tmp_string;
   unsigned int last_pos;
   
   //Open session objects and variables
   TGGroupFrame *OpenSes_TextGFrame, *OpenSes_LBoxGFrame;
   TGHorizontalFrame *loadses_button_frame, *OpenSes_upper_frame;
   TGListBox *OpenSes_ListBox;
   TGLabel *OpenSes_TextLabel;
   TGTextButton *OpenSes_button_1, *OpenSes_button_2, *OpenSes_button_3;
   Int_t OpenSes_selected;
};

#endif