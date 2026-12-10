/// ****************************************************************
/// ** FILE: GUIfitFrame.h
/// ** provides GUI for performing fits to experimental data
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#ifndef FitFrame_h
#define FitFrame_h 1

#include <iostream>
#include <vector>
#include <typeinfo>

#include "TGFrame.h"
#include "TGWindow.h"
#include "TGTableLayout.h"
#include "TGButton.h"
#include "TGNumberEntry.h"
#include "TGLabel.h"
#include "TGCanvas.h"
#include "TGComboBox.h"
#include "GuiTypes.h"

#include "fitmanager3D.h"
#include "sessionhandler.h"
#include "readmatrix.h"
#include "GUIplotSingle.h"

using std::ios;
using namespace std;

class LimitPar;
class PlotWindow;
class PlotSingleFrame;
class FitFrameContent;

class FitFrame : public TGVerticalFrame
{
public:
  FitFrame(const TGWindow* p, TGCompositeFrame* cont);
  
  ~FitFrame();
  
  void InitFriends();
  
  void CheckFixed();
  
  void GetFitStepMax();
  
  void PerformFit(int k);
  
  void TogglePlot(bool intern);
  
  void SetFCN(Double_t fcn);
  
  const TGWindow* GetTGwin(){return thisTGWindow;};
  
  void ConnectContainer();
  
  
  
  bool ShowDetPar;
  bool ShowDetParExcl;
  bool DetParFixed;
  bool ShowBG;
  bool ShowBGexcl;
  bool BGFixed;
  bool ShowAlign;
  bool ShowAlignExcl;
  bool AlignFixed;
  bool HaveExclAngles;
  vector<bool> ShowShape;
  vector<bool> ShapeFixed;
  vector<vector<bool> > ShowShapeFeeder;
  vector<vector<bool> > ShapeFeederFixed;
  

  ClassDef(FitFrame,0)

private:
  
  FitManager3D* fManager3D;
  SessionHandler* sHandler;
  MatrixReader* mReader;
  PlotWindow* PlotWin;
  
  FitFrameContent *FFcont;
  
  Int_t fit_stepmax;
  
  const TGWindow* thisTGWindow;
  TGCompositeFrame* container;
  
    TGHorizontalFrame *Fit_button_frame1, *Fit_button_frame2,*Fit_LogLikeli_hf;
    TGGroupFrame *Fit_pars_gf, *Set_pars_gf, *Fit_opt_gf;
    TGTextButton *Fit_button_seek, *Fit_button_simplex, *Fit_button_migrad, *Fit_button_minos;
    TGTextButton *Fit_button_apply, *Fit_button_reset, *Fit_PlotButton;
    TGTextButton *Fit_FixLOIButton, *Fit_ShowLOIButton, *Fit_ShowBGButton, *Fit_ShowBGexclButton, *Fit_FixBGButton, *Fit_FixAlignButton, *Fit_ShowAlignExclButton, *Fit_ShowAlignButton;
    TGLabel *Fit_stepmax,*Fit_parStep_label, *Fit_LogLikeli_label, *Fit_LogLikeli_val;
    TGLabel *Fit_det_lbl, *Fit_bg_lbl, *Fit_loi_lbl, *Fit_align_lbl;
    TGNumberEntry *Fit_stepmax_number;
    TGCanvas *Fit_pars_Can;
    TGComboBox *MinosParCombo;
    
};



/// ///////////////////
/// Content Class
/// //////////////////

typedef std::map<int, int> IntIntMap;
typedef std::pair<int, int> IntIntPair;

class FitFrameContent : public TGCanvas
{
public:
  //cstr
  FitFrameContent(FitFrame* FF, TGCompositeFrame* cont, TGGroupFrame *m_gf);
  
  //dstr
  ~FitFrameContent();

  void PlaceContent();
  
  void ApplyPars(bool DoCalc);
  
  void ReadPars();
  
  void ToggleFixed(int par);
  
  void ToggleLimit(int par);
  
  void FixAlign();
  void FixResp();
  void FixBG();
  void FixShape(int i);
  void FixShapeFeeder(int i, int j);
  
  void ToggleShowAlign();
  void ToggleShowResp();
  void ToggleShowBG();
  void ToggleShowShape(int i);
  void ToggleShowShapeFeeder(int i, int j);
  
  void ToggleShowAlignExcl();
  void ToggleShowRespExcl();
  void ToggleShowBGexcl();
  
  ClassDef(FitFrameContent,0)

private:
  
  void InitFriends();
  
  void AddPar(int ParNo, char* ParDescription);
  
  void AddMessage(char* Message, bool IsGray);
  
  void AddHLine(bool IsShort);
  
  void AddAlignHeadline();
  void AddRespHeadline();
  void AddBGheadline();
  void AddShapeHeadline(int i);
  void AddShapeFeederHeadline(int i, int j);
  
  void FixPars(int first, int last);
  
  void UnFixPars(int first, int last);
  
  FitManager3D* fManager3D;
  SessionHandler* sHandler;
  MatrixReader* mReader;
  LimitPar* LimitP;
  
  Double_t frameWidth;
  
  ULong_t red, gray, yellow, green;
  IntIntMap ParNoFieldMap;	// a Map showing which parameter is stored in which gui field
				// index of field is one to high, value of 0 is returned if for that parNo there is no field
  IntIntMap FieldParNoMap;	// a Map showing which gui field holds which parameter
				// index of par No is one to high, value of 0 is returned if hat field doesn't exist
				
  int RespButtonNo, RespHeadNo, AlignButtonNo, AlignHeadNo, BGbuttonNo, BGheadNo;
  vector<int> ShapeButtonNo, ShapeHeadNo;
  vector<vector<int> > ShapeFeederButtonNo, ShapeFeederHeadNo;
  
  char buff[512];  //buffer chars
  
  TGGroupFrame *mother_gf;
  TGCompositeFrame* container;
  FitFrame* FFrame;
  
  TGVerticalFrame *Fit_pars_ScrollFrame, *Fit_pars_VFrame;
  TGHorizontalFrame *Fit_parTable_hf;
  TGLabel *Fit_parName_label, *Fit_parVal_label, *Fit_parPrec_label;
  
  
  
   
   vector<TGHorizontalFrame*> HFrameVec;
   vector<TGHorizontalFrame*> ParHFrameVec;
   vector<TGLabel*> LabelVec;
   vector<TGNumberEntryField*> FitValVec;
   vector<TGTextButton*> ButtonLimitedVec;
   vector<TGTextButton*> ButtonFixedVec;
   vector<TGTextButton*> ExtraButtonVec;
   
   vector<TGHorizontal3DLine*> HLineVec;
  
};
#endif