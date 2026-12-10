/// ****************************************************************
/// ** FILE: GUIplotAngDist.h
/// ** provides GUI for plotting angular distribution functions
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#ifndef PlotAngDistFrame_h
#define PlotAngDistFrame_h 1

#include <iostream>
#include <sstream>

#include "TGFrame.h"
#include "TGTableLayout.h"
#include "TGComboBox.h"
#include "TGButton.h"
#include "TCanvas.h"
#include "TRootEmbeddedCanvas.h"
#include "TGraphPolar.h"
#include "TGraphPolargram.h"
#include "TGNumberEntry.h"
#include "TMath.h"

#include "fitmanager3D.h"
#include "sessionhandler.h"

using std::ios;
using namespace std;

class PlotAngDistFrame : public TGVerticalFrame
{
public:
  PlotAngDistFrame(TGCompositeFrame* cont);
  
  ~PlotAngDistFrame();
  
  void UpdateAngDistPlot();
  
  ClassDef(PlotAngDistFrame,0)

private:
  void InitFriends();
  
  FitManager3D* fManager3D;
  SessionHandler* sHandler;
  
  sessionInfo* sInfo;
  
    TGHorizontalFrame *AngDist_F_hf, *AngDist_buttons_hf, *AngDist_chooseShape_hf;
    TGComboBox *AngDist_chooseShape_combo;
    TGLabel *AngDist_formula_label, *AngDist_F2_label, *AngDist_F4_label;
    TRootEmbeddedCanvas *AngDist_embcanvas;
    TCanvas *AngDist_canvas;
    TGraphPolar *AngDistGraph;
    TGraphPolar *AngDistGraphAll;
    TGraphPolar *AngDistGraphFull;
};

#endif