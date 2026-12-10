/// ****************************************************************
/// ** FILE: GUIdialogs.h
/// ** defines classes for PopUp-Windows
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#ifndef GUI_DIA
#define GUI_DIA 1

#include <iostream>

#include "TGFrame.h"
#include "TGTableLayout.h"
#include "TGWindow.h"
#include "TGButton.h"
#include "TGLabel.h"
#include "TCanvas.h"
#include "TRootEmbeddedCanvas.h"
#include "TH1.h"
#include "GUIplotSingle.h"
#include "GUIfitFrame.h"
#include "GUIdataFrame.h"
#include "TGProgressBar.h"
#include <time.h>
#include <TSystem.h>
#include "histohandler.h"

#include "RQ_OBJECT.h"

using std::ios;
using namespace std;

class PlotSingleFrame;
class FitFrame;
class LoadDataFrame;
class SessionHandler;

/// Notification

class ShowMessage : public TGTransientFrame {
  RQ_OBJECT("ShowMessage")

public:
  
   ShowMessage(const TGWindow *p, const TGWindow *main, char mess[]);
   ~ShowMessage();
   
   ClassDef(ShowMessage,0)

private:

};

/// YesNoDecision

class ShowYesNo : public TGTransientFrame {
  RQ_OBJECT("ShowYesNo")

public:
  
   ShowYesNo(const TGWindow *p, const TGWindow *main, char mess[], bool &dec);
   ~ShowYesNo();
   
   void answer(bool what){*decision=what; CloseWindow();};
   
   ClassDef(ShowYesNo,0)

private:
  bool* decision;
  
  TGHorizontalFrame* Decision_button_frame;
  TGLabel* Decision_TextLabel;
  TGTextButton *Decision_button_yes, *Decision_button_no;
  

};

/// Statement (Window without buttons, has to be closed by application)

class ShowStatement : public TGTransientFrame {
  RQ_OBJECT("ShowStatement")

public:
  
   ShowStatement(const TGWindow *p, const TGWindow *main, char mess[]);
   ~ShowStatement();
   
   ClassDef(ShowStatement,0)

private:
  bool decision;
  
  TGLabel* Statement_TextLabel;
  

};

/// Fit Tracker (shows the evolution of the parameter 'TrackPar' during the fitting process)

class FitTracker : public TGTransientFrame {
  RQ_OBJECT("FitTracker")

public:
  
   FitTracker(const TGWindow *p, const TGWindow *main, Int_t TPar);
   ~FitTracker();
   
   void FeedPars(Double_t* pars, Double_t chisq);
   
   void FillHist();
   
   void SetTrackPar(Int_t p);
   
   void SetSampleLength(Long_t len);
   
   void SliderMoved();
   
   void CancelFit();
   
   void ToggleShowShape();
   
   ClassDef(FitTracker,0)

private:
  FitManager3D* fManager3D;
  SessionHandler* sHandler;
  
  TCanvas *Track_canvas, *Chi_canvas;
  TGNumberEntry* Sample_number;
  TGDoubleHSlider *Hslider;
  TGCheckButton* ShowShapeCheck;
  
  Int_t TrackPar, TrackLength, NDF;
  
  vector<Double_t> ParTrack, ChiTrack;
  
  TH1F *TrackHist, *ChiHist;
  

};

/// Fit Status (shows status of the fitting process)

class FitStatus : public TGTransientFrame {
  RQ_OBJECT("FitStatus")

public:
  
   FitStatus(const TGWindow *p, const TGWindow *main, Int_t n_df);
   ~FitStatus();
   
   void Update(Double_t fcn);
   
   void CancelFit();
   
   void ToggleShowShape();
   
   ClassDef(FitStatus,0)

private:
  FitManager3D* fManager3D;
  SessionHandler* sHandler;
  
  Int_t Counter;
  Int_t ndf;
  
  TGLabel *StatusLabel;
  TGCheckButton* ShowShapeCheck;
  
  
  float LastTime, FirstTime;
  char buff[200];
  Int_t RUNtimeH, RUNtimeM, RUNtimeS, RUNs;
  
 TStopwatch timer;
 
  char msg[256];

};

/// Progress bar window

class ProgressWindow : public TGTransientFrame {
  RQ_OBJECT("ProgressWindow")

public:
  
   ProgressWindow(const TGWindow *p, const TGWindow *main, char mess[], char IncType[], Double_t maxVal, Bool_t CanCancel);
   ~ProgressWindow();
   
   Bool_t Increment(Double_t status);
   
   Bool_t SetStatus(Double_t* status);
   
   void CancelHit();
   
   ClassDef(ProgressWindow,0)

private:
  MatrixReader* mReader;
  
  TGHProgressBar** ProgBar;
  TGLabel* ETA_TextLabel;
  TGTextButton* CancelButton;
  TGVerticalFrame* ProgBar_frame;
  
  Float_t MaximumVal;
  time_t LastTime, FirstTime;
  char buff[200];
  Int_t ETAtimeH, ETAtimeM, ETAtimeS, RUNtimeH, RUNtimeM, RUNtimeS, ETAs, RUNs;
  
  Bool_t CancelB, SendCancel;

};

/// Plot Window class

class PlotWindow : public TGTransientFrame
{
public:
   PlotWindow(const TGWindow *p, const TGWindow *main);
  
  ~PlotWindow();
  
  void Update(bool CalcFCN=true);

  ClassDef(PlotWindow,0)

private:
  FitManager3D* fManager3D;
  SessionHandler* sHandler;
  MatrixReader* mReader;
  
  PlotSingleFrame* PlotSingle;
};

/// Limit Parameters Window class

class LimitPar : public TGTransientFrame
{
public:
   LimitPar(const TGWindow *p, const TGWindow *main, Int_t ParNo=-1);
  
  ~LimitPar();
  
  void InitFriends();
  
  void Limit();

  ClassDef(LimitPar,0)

private:
  FitManager3D* fManager3D;
  SessionHandler* sHandler;
  MatrixReader* mReader;
    
    TGLabel *Limit_TextLabel2, *Limit_TextLabel3;
    TGVerticalFrame* Limit_vf;
    TGHorizontalFrame *Limit_hf2, *Limit_hf3;
    TGTextButton *Limit_apply, *Limit_cancel;
    TGNumberEntryField *Limit_LO, *Limit_HI;
    
    Int_t SelectedPar;

};

/// Load Data Window class

class LoadDataWindow : public TGTransientFrame
{
public:
   LoadDataWindow(const TGWindow *p, const TGWindow *main, bool nSession=false, string* fName=NULL);
  
  ~LoadDataWindow();
  
  ClassDef(LoadDataWindow,0)

private:
  FitManager3D* fManager3D;
  SessionHandler* sHandler;
  MatrixReader* mReader;
  
  LoadDataFrame* LoadData;
};

#endif