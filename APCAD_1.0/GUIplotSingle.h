/// ****************************************************************
/// ** FILE: GUIplotSingle.h
/// ** provides GUI for plotting exp. data and fits for single
/// ** angular bins
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#ifndef PlotSingleFrame_h
#define PlotSingleFrame_h 1

#include <iostream>

#include "TGFrame.h"
#include "TGTableLayout.h"
#include "TGComboBox.h"
#include "TCanvas.h"
#include "TRootEmbeddedCanvas.h"
#include "TGButton.h"
#include "TH1.h"
#include "TAxis.h" 
#include "TLine.h"
#include "TPave.h"
#include "TGDoubleSlider.h"

#include "readmatrix.h"
#include "fitmanager3D.h"
#include "sessionhandler.h"
#include "histohandler.h"
#include "GUIdialogs.h"

using std::ios;
using namespace std;

class PlotSingleFrame : public TGVerticalFrame
{
public:
  PlotSingleFrame(TGCompositeFrame* cont);
  
  ~PlotSingleFrame();
  
  void InitFriends();
  
  void SelectAngle(Int_t i);
  
  void GetComponents();
  
  void GetSize();
  
  void UpdateHistos(bool CalcFCN=false);
  
  void UpdatePos(Int_t event, Int_t px, Int_t py, TObject *);
  
  void SliderMoved();
  
  void ToggleResidual();
  
  ClassDef(PlotSingleFrame,0)

private:
  MatrixReader* mReader;
  FitManager3D* fManager3D;
  SessionHandler* sHandler;
  HistoHandler* hHandler;
  
  Int_t X1, X2, nDataPoints;
  Double_t Y1, Y2;
  Double_t meanRes;
  int firstHist;
  bool ResScaleSet;
  
  TGCompositeFrame* container;
  
  TH1F *datahist, *datahistRange, *fithist, *bghist, *reshist, *reshistRange, *resDistHist;
  vector<TPave*> resDistPave;
  TPad *pad1, *pad2;
  vector<TH1F*> LOIcomps, LOIvisFeeders;
  TLine *w1, *w2, *w3, *w4, *w5, *w6, *w7;
  
  TGVerticalFrame *P3D_vf2;
  TGVerticalFrame *Plot_single_vf;
  TRootEmbeddedCanvas *Plot_single_embcanvas;
  TCanvas *Plot_single_canvas;
  TGHorizontalFrame *Plot_single_hf, *Status_hf;
  TGTextButton *Plot_single_GoThetaBack_button, *Plot_single_GoThetaForward_button;
  TGComboBox *Plot_single_Combo;
  TGCheckButton *P3D_pData, *P3D_pFit, *P3D_pBG, *P3D_pRes, *P3D_pComp;
  TGLabel *PosXlabel1, *PosYlabel1, *CountsOverBGlabel1, *PosXlabel2, *PosYlabel2, *CountsOverBGlabel2;
  
  TGDoubleHSlider *Hslider;
  
  vector<TH1F*> datahistVec, datahistRangeVec, fithistVec, bghistVec, reshistVec, reshistRangeVec;
  vector<vector<TH1F*> > CompsVec, SingleShapeVec;
  TH1F *datahistTotalProj, *fithistTotalProj, *bghistTotalProj;
  vector<TH1F*> CompsTotalProjVec, SingleShapeTotalProjVec;
  
  vector<Int_t> activeHistos;
  
};

#endif