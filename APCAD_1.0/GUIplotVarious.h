/// ****************************************************************
/// ** FILE: GUIplotVarious.cxx
/// ** provides GUIs for various plots
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#include <iostream>

#include "TGFrame.h"
#include "TGTableLayout.h"
#include "TRootEmbeddedCanvas.h"
#include "TCanvas.h"
#include "TH1.h"
#include "TH2.h"
#include "TH3.h"
#include "TGraph.h"
#include "TGButton.h"
#include "TGComboBox.h"
#include "TStyle.h"
#include "TFile.h"
#include "TVectorT.h"
#include "TGButtonGroup.h"
#include "TGraphAsymmErrors.h"
#include "TPaveText.h"
#include "TPaletteAxis.h"
#include "TPaveStats.h"
#include "TLine.h"
#include "TDirectory.h"
#include "TKey.h"

#include "fitmanager3D.h"
#include "sessionhandler.h"
#include "readmatrix.h"
#include "decayhandler.h"

#ifndef Plot3DFrame_h
#define Plot3DFrame_h 1

using std::ios;
using namespace std;

class Plot3DFrame : public TGVerticalFrame
{
public:
  Plot3DFrame(TGCompositeFrame* cont);
  
  void SelectHisto(Int_t sel);
  
  ~Plot3DFrame();
  ClassDef(Plot3DFrame,0)

private:
  FitManager3D* fManager3D;
  SessionHandler* sHandler;
  MatrixReader* mReader;
  
  TH2F *lastSpec;
  
  TRootEmbeddedCanvas *P3D_embcanvas;
  TCanvas *P3D_canvas;
  TStyle *gStyle;
  TGRadioButton *DataButton, *FitButton, *ResidualButton;
  TGHorizontalFrame* choose_histo_hf;
  TH2F *fit_hist, *data_hist, *residual_hist;
  
};

#endif

#ifndef PlotDEDXFrame_h
#define PlotDEDXFrame_h 1

using std::ios;
using namespace std;

class PlotDEDXFrame : public TGVerticalFrame
{
public:
  PlotDEDXFrame(TGCompositeFrame* cont);
  
  ~PlotDEDXFrame();
  
  void PlotDEDX(Int_t i);
  
  ClassDef(PlotDEDXFrame,0)

private:
  
  MatrixReader* mReader;
  SessionHandler* sHandler;
  sessionInfo* sInfo;  
  
  TRootEmbeddedCanvas *Pphi_embcanvas;
  TStyle *gStyle;
  TCanvas *PdEdx_canvas;
  TH1F *dEdx_el_hist, *dEdx_nuc_hist;
  
  vector<TH1F*> elHistVec, nucHistVec;  
  
  TGComboBox *Plot_DEDX_Combo;
  
  TFile* StopFile;
  
};

#endif

#ifndef PlotProjFrame_h
#define PlotProjFrame_h 1




using std::ios;
using namespace std;

class PlotProjFrame : public TGVerticalFrame
{
public:
  PlotProjFrame(TGCompositeFrame* cont);
  
  ~PlotProjFrame();
  
  void PlotShiftProj(int i);
  void PlotPhiCompProj(int i);
  
  void GetSize();
  
  ClassDef(PlotProjFrame,0)

private:
  FitManager3D* fManager3D;
  SessionHandler* sHandler;
  sessionInfo* sInfo;  
  MatrixReader* mReader;
  
  vector<vector<TH2D*> > projection_hist_vec;
  
  Int_t X1, X2, Y1, Y2, sel;
  
  TStyle *gStyle;
  TGHorizontalFrame *Plot_ShiftProj_hf;
  TRootEmbeddedCanvas *Plot_ShiftProj_embcanvas;
  TCanvas *Plot_ShiftProj_canvas;
  TGTextButton *Plot_ShiftProj_GoThetaForward_button, *Plot_ShiftProj_GoThetaBack_button, *Plot_ShiftProj_GoPhiCompForward_button, *Plot_ShiftProj_GoPhiCompBack_button;
  TGComboBox *Plot_ShiftProj_Combo, *Plot_ShiftProjPhiComp_Combo;
  
};

#endif

#ifndef PlotShiftDistFrame_h
#define PlotShiftDistFrame_h 1

using std::ios;
using namespace std;

class PlotShiftDistFrame : public TGVerticalFrame
{
public:
  PlotShiftDistFrame(TGCompositeFrame* cont);
  
  ~PlotShiftDistFrame();
  
  void PlotShiftDist(int i);
  
  void GetSize();
  
  ClassDef(PlotShiftDistFrame,0)

private:
  FitManager3D* fManager3D;
  SessionHandler* sHandler;
  sessionInfo* sInfo;  
  MatrixReader* mReader;
  
  TH1* shift_hist;
  
  Int_t X1, X2, Y1, Y2;
  
  TGHorizontalFrame *Plot_ShiftDist_hf;
  TRootEmbeddedCanvas *Plot_ShiftDist_embcanvas;
  TCanvas *Plot_ShiftDist_canvas;
  TGTextButton *Plot_ShiftDist_GoThetaForward_button, *Plot_ShiftDist_GoThetaBack_button;
  TGComboBox *Plot_ShiftDist_Combo;
  
};

#endif

#ifndef PlotStopmatFrame_h
#define PlotStopmatFrame_h 1

using std::ios;
using namespace std;

class PlotStopmatFrame : public TGVerticalFrame
{
public:
  PlotStopmatFrame(TGCompositeFrame* cont);
  
  ~PlotStopmatFrame();
  ClassDef(PlotStopmatFrame,0)

private:
  SessionHandler* sHandler;
  sessionInfo* sInfo; 
  
  TH2F* stopmat_hist;
  TFile* stopfile;
  TRootEmbeddedCanvas *Plot_stop_embcanvas;
  TCanvas *Plot_stop_canvas;
  
};

#endif


#ifndef PlotXSecFrame_h
#define PlotXSecFrame_h 1

using std::ios;
using namespace std;

class PlotXSecFrame : public TGVerticalFrame
{
public:
  PlotXSecFrame(TGCompositeFrame* cont, bool HaveXSecs);
  
  ~PlotXSecFrame();
  
  void ToggleDiffTotal(Int_t n);
  void ToggleCode(Int_t n);
  void PlotSpec(Int_t sel);
  
  ClassDef(PlotXSecFrame,0)

private:
  SessionHandler* sHandler;
  sessionInfo* sInfo; 
  
  TFile* xsecfile;
  TGRadioButton *DiffButton, *TotalButton, *CombinedButton, *clxButton, *dweikoButton;
  TGHorizontalFrame *choose_reaction_hf; 
  TGVerticalFrame *choose_reaction_vf; 
  TGComboBox *Plot_Target_Combo;
  TRootEmbeddedCanvas *Plot_xsec_embcanvas;
  TCanvas *Plot_xsec_canvas;
  Bool_t plotDiff, plotCombined, plotCLX, plotDWEIKO;
  
  vector<TH2F*> histoListComb, histoListCLX, histoListDWEIKO;
  vector<TH1D*> histoListCombProj, histoListCLXProj, histoListDWEIKOProj;
  vector<Int_t> A_list;
  vector<Int_t> Z_list;
  
  bool IsTransfer;
};

#endif


#ifndef PlotTargetLayerFrame_h
#define PlotTargetLayerFrame_h 1

using std::ios;
using namespace std;

class PlotTargetLayerFrame : public TGVerticalFrame
{
public:
  PlotTargetLayerFrame(TGCompositeFrame* cont);
  
  void SelectHisto(Int_t sel);
  
  ~PlotTargetLayerFrame();
  ClassDef(PlotTargetLayerFrame,0)

private:
  MatrixReader* mReader;
  SessionHandler* sHandler;
  sessionInfo* sInfo; 
  
  TStyle *gStyle;
  TH3F* layer_hist;
  TH2F *layer_beta_hist, *layer_time_hist;
  TFile* layerfile;
  TRootEmbeddedCanvas *Plot_layer_embcanvas;
  TCanvas *Plot_layer_canvas;
  TGRadioButton *Dist3DButton, *LayerTimeButton, *LayerBetaButton;
  TGHorizontalFrame* choose_histo_hf;
  
  vector<TPaveText*> LayerLabel;
  
};

#endif

#ifndef PlotDFuncFrame_h
#define PlotDFuncFrame_h 1

using std::ios;
using namespace std;

class PlotDFuncFrame : public TGVerticalFrame
{
public:
  PlotDFuncFrame(TGCompositeFrame* cont);
  
  void UpdateDFuncPlot();
  
  ~PlotDFuncFrame();
  ClassDef(PlotDFuncFrame,0)

private:
  FitManager3D* fManager3D;
  DecayHandler* decayer;
  SessionHandler* sHandler;
  sessionInfo* sInfo;  
  
  TH1F* dhist;
  TRootEmbeddedCanvas *Plot_decay_embcanvas;
  TCanvas *Plot_decay_canvas;
  TGComboBox *Plot_decay_chooseShape_combo;
  
  d_data* aDfunc;
  
};

#endif

#ifndef PlotP2P4Frame_h
#define PlotP2P4Frame_h 1

using std::ios;
using namespace std;

class PlotP2P4Frame : public TGVerticalFrame
{
public:
  PlotP2P4Frame(TGCompositeFrame* cont);
  
  void PlotPoly(int theta_bin);
  
  
  ~PlotP2P4Frame();
  ClassDef(PlotP2P4Frame,0)

private:
  MatrixReader* mReader;
  FitManager3D* fManager3D;
  DecayHandler* decayer;
  SessionHandler* sHandler;
  sessionInfo* sInfo;  
  
  vector<TH1F*> P2hist, P4hist;
  vector<Double_t> yMin, yMax;
  vector<TLine*> P2theoVec, P4theoVec;
 
  TGHorizontalFrame* Plot_P2P4_hf;
  TRootEmbeddedCanvas *Plot_P2P4_embcanvas;
  TCanvas *Plot_P2P4_canvas;
  TGTextButton *Plot_P2P4_GoThetaForward_button, *Plot_P2P4_GoThetaBack_button;
  TGComboBox *Plot_P2P4_Combo;
};

#endif

#ifndef PlotCDhitPat_h
#define PlotCDhitPat_h 1

using std::ios;
using namespace std;

class PlotHitPatFrame : public TGVerticalFrame
{
public:
  PlotHitPatFrame(TGCompositeFrame* cont);
  
  void SelectDet(Int_t sel);

  void SelectHisto(Int_t opt);

  void PlotExp(Int_t id);

  void PlotSel(Int_t id);
  
  ~PlotHitPatFrame();
  ClassDef(PlotHitPatFrame,0)

private:
  MatrixReader* mReader;
  FitManager3D* fManager3D;
  DecayHandler* decayer;
  SessionHandler* sHandler;
  sessionInfo* sInfo;  
  
  TH2F* HitPatHist;
 
  TRootEmbeddedCanvas *Plot_HitPat_embcanvas;
  TCanvas *Plot_HitPat_canvas;
  TGComboBox *Choose_recoilDet_Combo;
  TGRadioButton *ExpButton, *SelectedButton;
};

#endif


