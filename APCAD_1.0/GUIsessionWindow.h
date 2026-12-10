/// ****************************************************************
/// ** FILE: GUIsessionWindow.h
/// ** provides main window GUI
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#ifndef GUIsessionWindow_h
#define GUIsessionWindow_h 1

#include "TGFrame.h"
#include "TGShutter.h"
#include "TGWindow.h"
#include "TGLabel.h"
#include "TGWindow.h"
#include "TGTableLayout.h"
#include "TFrame.h"
#include "TGComboBox.h"
#include "TGButton.h"
#include "TGTab.h"
#include "TG3DLine.h"
#include "TGTextEntry.h"
#include "TGButtonGroup.h"
#include "TGFileDialog.h"
#include "TRootEmbeddedCanvas.h"
#include "TCanvas.h"
#include "TGraph.h"
#include "TGListBox.h"
#include "TH1.h"

#include <string>
#include <sstream>
#include <iostream>
#include <time.h>

#include "sessionhandler.h"
#include "fitmanager3D.h"
#include "readmatrix.h"
#include "rootapp.h"
#include "decayhandler.h"
#include "histohandler.h"

#include "GUIalignSpec.h"
#include "GUIfitFrame.h"
#include "GUIfitSetup.h"
#include "GUIgammaDet.h"
#include "GUIrecoilDet.h"
#include "GUImanageRecoilDet.h"
#include "GUIplotSingle.h"
#include "GUIbgFit.h"
#include "GUIaddCont.h"
#include "GUIremoveCont.h"
#include "GUIfitRegions.h"
#include "GUIexcludeAngles.h"
#include "GUIsetFeeding.h"
#include "GUIplotVarious.h"
#include "GUIplotAngDist.h"
#include "GUIgeometry.h"
#include "GUIresponseFunc.h"
#include "GUIdataFrame.h"
#include "GUIprojectionOptions.h"

#include "RQ_OBJECT.h"

class AlignSpecFrame;
class RecoilDetFrame;
class GammaDetFrame;
class ManageRecoilDetFrame;
class FitFrame;
class PlotSingleFrame;
class BGfitFrame;
class AddContFrame;
class RemoveContFrame;
class SetFeedingFrame;
class ExcludeAnglesFrame;
class FitRegionsFrame;
class Plot3DFrame;
class PlotAngDistFrame;
class PlotDFuncFrame;
class PlotP2P4Frame;
class PlotHitPatFrame;
class PlotDEDXFrame;
class PlotProjFrame;
class PlotStopmatFrame;
class PlotXSecFrame;
class PlotTargetLayerFrame;
class PlotShiftDistFrame;
class ResponseFuncFrame;
class FitSetupFrame;
class LoadDataFrame;
class GeometryFrame;
class ProjectOptionsFrame;

struct FitState;

using std::ios;
using namespace std;

class SessionWindow : public TGTransientFrame {
  RQ_OBJECT("SessionWindow")

public:
  
   SessionWindow(const TGWindow *p, const TGWindow *main);
   ~SessionWindow();
   
   void SetDataFile();
   
   void SetDataFileLabel(char* newText){datafile_TextLabel->SetText(newText); MapWindow(); Layout();};
   
   void AlignSpectra();
   
   void ExportProj();
   
   void ImportProj();
   
   void ExportSpec();
   
   void ExcludePolarAngles();
   
   void Fit3D();
   
   void FitBG();
   
   void SetupFit();
   
   void GammaResp();
  
   void InitFriends();
   
   void PlotSingleAngle();
   
   void Plot3DSpec();
   
   void PlotAngularDist();
   
   void PlotGeometry();
   
   void PlotShiftDist();
   
   void PlotProjection();
   
   void PlotDecayFunc();
   
   void PlotLayerDist();
   
   void PlotStoppingMat();
   
   void PlotP2P4Dist();
   
   void PlotHitPatHist();
   
   void PlotDEDXHist();
   
   void PlotXSection();
   
   void ProjectAllNow();
   
   void ProjectOptions();
   
   void ManageRecoilCond();
   
   void SetFitRegions();
   
   void SetProjText(string name);  
   
   void SetStopText(string name);   
      
   void SetRecoilCond();
   
   void SetGammaSolid();
   
   void SetContaminants();
   
   void SetFeeders();
   
   void SetStopFile();
   
   void RemoveContaminants();
  
   ClassDef(SessionWindow,0)

private:
      
   void D3DInfo();

   RootApp* rApp;
   SessionHandler* sHandler;
   sessionInfo* sInfo;
   FitManager3D* fManager3D;
   MatrixReader* mReader;
   DecayHandler* decayer;
   
   AlignSpecFrame* AlignSpec;
   RecoilDetFrame* RecoilDet;
   GammaDetFrame* GammaDet;
   ManageRecoilDetFrame* ManageRecoilDet;
   FitFrame* FitF;
   FitSetupFrame* FitSetup;
   PlotSingleFrame* PlotSingle;
   BGfitFrame* BGfit;
   AddContFrame* AddCont;
   RemoveContFrame* RemoveCont;
   SetFeedingFrame* SetFeeding;
   ExcludeAnglesFrame* ExcludeAngles;
   FitRegionsFrame* FitRegions;
   Plot3DFrame* Plot3D;
   PlotAngDistFrame* PlotAngDist;
   PlotDFuncFrame* PlotDFunc;
   PlotProjFrame* PlotProj;
   PlotStopmatFrame* PlotStopmat;
   PlotXSecFrame* PlotXSec;
   PlotP2P4Frame* PlotP2P4;
   PlotHitPatFrame* PlotHitPat;
   
   PlotDEDXFrame* PlotDEDX;
   
   PlotTargetLayerFrame* PlotLayer;
   PlotShiftDistFrame* PlotShift;
   ResponseFuncFrame* ResponseFunc;
   LoadDataFrame* LoadData;
   GeometryFrame* PlotGeo;
   ProjectOptionsFrame* ProjectOpt;
  
   TGTransientFrame* thisTFrame;
   const TGWindow* thisTGWindow;
  
   TGShutter *MenuShutter;   
   TGShutterItem *Data_Shutter, *Fit_Shutter, *DetSetup_Shutter, *Plot_Shutter;
           
   TGVerticalFrame **cur_cont, *shutter_frame, *fitfunc_button_vf, *action_vf, *mframe_start;
   TGVerticalFrame *info, *P3D_vf, *P3D_vf2, *DataVFrame, *FitVFrame, *PlotVFrame, *DetVFrame;
        
   TGHorizontalFrame * h_divider, *datafile_hf, *stopfile_hf, *proj_hf, *circ_recoil_theta_hf, *circ_recoil_phi_hf;
   TGHorizontalFrame *fitfunc_hf, *P3D_hf1, *P3D_hf2, *P3D_hf3, *P3D_hf4, *P3D_gf_cont;
        
   TGGroupFrame *datafile_gf, *stopfile_gf, *proj_gf, *fitfunc_gf, *action_gf, *P3D_pItem_gf;
        
   TGCompositeFrame *stopfile_cf, *proj_cf, *datafile_cf, *container;
   TGCompositeFrame *Data_Shutter_container, *Fit_Shutter_container, *DetSetup_Shutter_container, *Plot_Shutter_container;
       
   TGTextButton *datafile_button, *stopfile_button, *proj_button, *fitfunc_button1, *performfit_button,  *Contaminants_button,  *Remove_Contaminants_button;
   TGTextButton *FitRegions_button, *Feeder_button, *perfromfit_button, *call_exclude_button, *fit_settings_button;
   TGTextButton *fitfunc_button2, *P3D_buttonP2D, *P3D_buttonP3D, *P3D_buttonPDFunc, *P3D_buttonPStop, *P3D_buttonPVDist;
        
   TGLabel *datafile_TextLabel, *stopfile_TextLabel, *proj_TextLabel, *info_Text, *info_Text2, *info_Text3, *info_Text4, *info_Text5, *info_Text6;
      
   int par_bar_width; //width of the bar concerning the parameters on the left side of the window
   string tmp_string;
   char *typelabel1, *typelabel2;
   unsigned int last_pos;
   bool stopfile_set;
   
};

#endif