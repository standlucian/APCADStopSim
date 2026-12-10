/// ****************************************************************
/// ** FILE: GUIresponseFunc.h
/// ** provides GUI for setting detector response functions
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#ifndef ResponseFuncFrame_h
#define ResponseFuncFrame_h 1

#include <iostream>
#include <vector>

#include "TGFrame.h"
#include "TGTableLayout.h"
#include "TGListBox.h"
#include "TGButton.h"
#include "TGLabel.h"
#include "TGNumberEntry.h"
#include "TCanvas.h"
#include "TGFileDialog.h"

#include "fitmanager3D.h"
#include "histohandler.h"

using std::ios;
using namespace std;

class SpecCreator;
class HistoHandler;

class ResponseFuncFrame : public TGVerticalFrame
{
public:
  ResponseFuncFrame(TGCompositeFrame* cont);
  ~ResponseFuncFrame();
  
  void SetRespFuncType();
  
  void Update();
  
  void CheckResponse();
  
  void SetResponse();
  
  void SetResponseAll();
  
  void ExportPars();
  
  void ImportPars();
  
  void SelectAngle(Int_t i);
  
  //public objects: 

  ClassDef(ResponseFuncFrame,0)

private:
  
  void InitFriends();
     
    TGTextButton *buttonSetType;
    TGGroupFrame *gf;
    TGHorizontalFrame *hf, *LowerHF;
    TGVerticalFrame *button_vf, *type_vf, *LeftVF, *ParsVF;
    vector<TGRadioButton*> ChoiceVec;
    vector<TGHorizontalFrame*> VarHFvec;
    vector<TGLabel*> VarLabelVec;
    vector<TGNumberEntryField*> VarNumberVec;
    TGButtonGroup *Bgroup;
    TGCheckButton *Step_check, *efunc_check;
    TCanvas *plot_canvas;
    TH1F *histoResp, *histoGauss, *histoTail, *histoStep;
    TGCompositeFrame* container;
    TGComboBox* Combo;
    Int_t curAngle;
    
  FitManager3D* fManager3D;
    SessionHandler* sHandler;
    sessionInfo* sInfo;
    HistoHandler* histoHandler;
    gammaSpec* testSpec;
    
    Double_t *RespPars;
    
};

#endif