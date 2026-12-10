/// ****************************************************************
/// ** FILE: GUIaddCont.h
/// ** provides GUI for adding contaminants
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#ifndef AddContFrame_h
#define AddContFrame_h 1

#include <iostream>
#include <vector>

#include "TGFrame.h"
#include "TGTableLayout.h"
#include "TCanvas.h"
#include "TRootEmbeddedCanvas.h"
#include "TGComboBox.h"
#include "TGButton.h"
#include "TGLabel.h"
#include "TGNumberEntry.h"
#include "TGButtonGroup.h"
#include "TH1.h"

#include "fitmanager3D.h"
#include "sessionhandler.h"
#include "histohandler.h"
#include "gammaSpec.h"

using std::ios;
using namespace std;

class HistoHandler;
class gammaSpec;


class AddContFrame : public TGVerticalFrame
{
public:
  AddContFrame(TGCompositeFrame* cont);
  
  ~AddContFrame();
  
  void InitFriends();
  
  void ChooseContShortLived(Int_t);
  //function to set wether contaminant is shortlived or not.
  //stangly, this funtion also sets wether is has an own angular distribution or not
  
  void ContSelectAngle(int);
  
  void SetContaminants(bool);
  
  void SliderMoved();
  
  void GetSize();
  
  void GetHistos();
  
  void CalcCheckCont(vector<Double_t> pars);

  ClassDef(AddContFrame,0)

private:

    FitManager3D* fManager3D;
    SessionHandler* sHandler;
    HistoHandler* histo;
    
    TH1F *datahist, *fithist, *bghist, *temphist1D;
    gammaSpec *CheckContHist;
    
    vector<TH1F*> datahistVec, fithistVec, bghistVec;
    
    Int_t X1, X2;
    Double_t Y1, Y2;
    
    TGVerticalFrame *D3D_contaminants_vf, *cont_parameter_vf;
    TGHorizontalFrame *cont_anglechoice_hf, *cont_upper_hf, *cont_button_hf;
    TGTextButton *cont_GoThetaBack_button, *cont_GoThetaForward_button;
    TGComboBox *cont_Combo;
    TRootEmbeddedCanvas *cont_embcanvas;
    TCanvas *cont_canvas;
    TGVButtonGroup *cont_choice_Bgroup;
    TGRadioButton *LongLivedRadio, *ShortLivedRadio, *StoppedRadio;
    vector<TGHorizontalFrame*> cont_parameter_hf;
    vector<TGLabel*> cont_parameter_label;
    vector<TGNumberEntryField*> cont_parameter_number;
    TGDoubleHSlider *Hslider;
    vector<bool> cont_par_show;
};

#endif