/// ****************************************************************
/// ** FILE: stopsim.h
/// ** GUI for creating macros for MC simulation of ion excitation
/// ** and stopping in StopSim
/// **
/// ** author: Christian Stahl
/// **	 stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#ifndef stopsim_h
#define stopsim_h 1

#include "TGFrame.h"
#include <string>
#include "TGCanvas.h"
#include "RQ_OBJECT.h"
#include "TGWindow.h"
#include "TGLabel.h"
#include "TGWindow.h"
#include "TGTableLayout.h"
#include "TFrame.h"
#include "TGComboBox.h"
#include "TGButton.h"
#include "TGTab.h"
#include "TGProgressBar.h"
#include "TTimer.h"
#include <deque>
#include "TG3DLine.h"
#include "TGTextEntry.h"
#include "TGButtonGroup.h"
#include "TGFileDialog.h"
#include "TRootEmbeddedCanvas.h"
#include "TCanvas.h"
#include "TGraph.h"
#include "TH1.h"

#include <iostream>
#include <cstdlib>
#include <fstream>



#include <algorithm>

#include "rootapp.h"

using std::ios;
using namespace std;

class TGListBox;
class TGComboBox;
class TGLabel;
class TGTransientFrame;
class TGGroupFrame;
class TGHorizontalFrame;
class TMutexImp;
class TGTextButton;
class TGCompositeFrame;
class TGNumberEntry;
class TGNumberEntryField;
class TGCheckButton;
class TGVButtonGroup;
class TGRadioButton;
class TGTextEntry;
class TGCheckButton;
class RootApp;
class TCanvas;
class TGraph;

struct DefinedMaterial{
  string name;
  Double_t dens = 0;     // g/cm3
  Double_t temp = 0;     // K   (gas only)
  Double_t pres = 0;     // Pa  (gas only)
  string form;
  bool IsGas = false;
};

struct DEDXdata{
    double energy;
    double elec;
    double nucl;
};

class StopSim : public TGTransientFrame {
  RQ_OBJECT("StopSim")

public:
  
  StopSim(const TGWindow *p, const TGWindow *main);
  ~StopSim();
  
  bool SetupMacro();
  
  void LoadMacro();                      // asks for the file
  void LoadMacroFile(string fileName);
  void ProcessCommand(string cmd, char* arg1, char* arg2, char* arg3, char* arg4, char* arg5, char* arg6);
  
  void SaveMacro();
  
  void SetLayerNum(Int_t num);
  
  void DefineMaterial();
  
  void RemoveMaterial();                 // remove the user material chosen in UserMatCombo
  
  void SelectUserMaterial(Int_t id);     // show a user material's definition in the fields
  
  void DrawTarget();                     // redraw the 2D view of the target (Target tab)
  
  void SetThickUnit(Int_t row, Int_t unit);   // a layer's thickness unit menu: 0 mg/cm2, 1 um
  
  void MoveLayer();                      // a layer row's up/down button (widget id = 2*row + down)
  
  void ReverseLayers();                  // last layer first
  
  void SaveTargetDrawing();              // the 2D drawing as PNG/PDF/SVG/EPS
  
  void MaterialListKey(TGFrame*, UInt_t keysym, UInt_t mask);   // first-letter search in material lists
  
  void ToggleGasState();
  
  void ToggleGauss();
  
  void UpdateBeamIsotope();
  
  void DrawBeamEnergy();      // Gaussian beam energy, next to the energy rows   // e.g. "11B" next to the beam Z and A
  
  void ToggleCLX();
  
  void ToggleTransfer();
  
  void ToggleBSize();
  
  void SetSpotShape();        // circle or rectangle beam spot: relabel/show rows
  
  void DrawBeamSpot();        // beam's-eye view of the spot and its x, y projections
  
  void ToggleReactionTarget();
  
  void RunStopSim();   // Run button: start StopSim in the background, or stop it
  
  void CheckRun();     // timer: follow the log, update progress, detect the end
  
  void ToggleForceTExit();
  
  void ToggleForceBExit();
  
  void SetOutFile();
  
  void SetTransferXSecFile();
  
  void TransferXSecInfo();
  
  double TransferTableMaxAngle(const char* file);
  
  void PlotDEDXscale();
  
  void AddErrPt(int ElNuc);
  
  void RemErrPt(int ElNuc);
  
  void ShowHelpExtStopping();
  
  void ExtStopPower(int i, string fName="");
  
  void ParseSRIM();
  
  double GetUnitSRIM(string UnitString);
  
  void SetSRIMfile();
  
  void SelectSRIMtarget(int i);
  
  void ProcessSRIMFile();
  
  void ShowHelpParseSRIM();
  
  ClassDef(StopSim,0)

private:

  RootApp* rApp;
  TGWindow* MainWin;
  
  Int_t nLayers;
  
  string macro;
  string SRIMFileName;
  
  TGVerticalFrame *MainVFrame, *TListFrame, *pCLXVFrame, *pTransferVFrame, *PhysOptVFrame;
  TGCompositeFrame *pSetupFrame, *oSetupFrame;
  TGGroupFrame *TdefineGFrame, *oEffGFrame;
  TGHorizontalFrame **THFrame;
  TGHorizontalFrame *ActionHFrame, *DefMatGasHFrame, *BEnGaussHFrame, *BEnHFrame, *BWidthXFrame, *BWidthYFrame, *BSigmaXFrame, *BSigmaYFrame;
  TGCompositeFrame *bSetupFrame, *tSetupFrame;
  TGTextButton *LoadButton, *SaveButton, *RunButton, *DefMatButton;
  TGComboBox **TmatCombo, *BEnUnit, *BEnSigmaUnit, *TnumCombo, *pCLXexPNumber, *pCLXgsPNumber, *oKillTrackCombo, *ClxEnUnit, *DweikoEnUnit;
  TGComboBox *uPtElCombo, *uPtNucCombo, *BWidthXUnit, *BWidthYUnit, *BSigmaXUnit, *BSigmaYUnit, *extElCombo, *extNucCombo;
  TGLabel **TthickLabel, *BEnSigmaLabel, *BWidthYLabel, *BWidthXLabel, *BSigmaYLabel, *BSigmaXLabel;
  TGNumberEntryField **TthickNumber, *DefMatDensEntry, *DefMatTempEntry, *DefMatPresEntry, *BEnNumber, *BEnSigmaNumber, *pCLXBinningNumber;
  TGNumberEntryField *pCLXexENumber, *pCLXmaxThetaCOMNumber, *pCLXmaxEnergyClxNumber, *pCLXminEnergyDweikoNumber, *pCLXangleBinningNumber;
  TGNumberEntryField *pCLXenhanceNumber, *pCLXtransM12Number, *pCLXtransM22Number,*pTransferexENumber, *pTransferEnhanceNumber, *oTExitAngleMaxNumber, *oTExitAngleMinNumber, *oBExitAngleMaxNumber, *oBExitAngleMinNumber;
  TGNumberEntryField *oTResNumber, *oTMaxNumber, *BWidthXNumber, *BWidthYNumber, *BSigmaXNumber, *BSigmaYNumber, *TrotLabelNumber;
  TGNumberEntry *BAnumber, *BZnumber, *pCLXexJNumber, *pCLXgsJNumber, *pCLXtransLNumber;
  TGLabel *BprimLabel, *BIsotopeLabel;
  // running StopSim from the form
  TGHProgressBar *RunProgress;
  TGLabel *RunStatus;
  TTimer *RunTimer;
  int RunPid;                 // 0 = not running
  int RunStopClicks;
  long RunLogPos;
  string RunLogFile, RunOutFile, RunPartialLine;
  std::deque<string> RunLogTail;
  void SetRunButtonIdle(bool idle);
  TGCheckButton *BreacCheck;
  TGNumberEntry *BreacNumber;
  // with a reaction target: optional caps on beam ions (/run/beamOn) and wall-clock time (/StopSim/run/maxTime)
  TGVerticalFrame *BcapVFrame;
  TGCheckButton *BcapEvCheck, *BcapTimeCheck;
  TGNumberEntry *BcapEvNumber;
  TGNumberEntryField *BcapTimeNumber;
  TGComboBox *BcapTimeUnit;               // 0 s, 1 min, 2 h
  void ToggleCaps();
  Double_t MaxTimeSeconds();
  TGNumberEntry *RunThreadsNumber;   // CPU threads (/run/numberOfThreads, 0 = all)
  TGNumberEntry *Bprimnumber, *betaNucNumber, *dDEDXNucnumber, *betaElNumber, *dDEDXElnumber, *uStatNumber;
  TGNumberEntry *pTransferTrecoil_A_number, *pTransferTrecoil_Z_number, *pTransferT_A_number, *pTransferT_Z_number;
  TGLabel **TmatLabel, *DefMatPresLabel, *DefMatPresUnitLabel, *DefMatTempLabel, *pCLXLabel, *pTransferLabel;
  TGTextEntry *DefMatNameEntry, *DefMatFormEntry, *oFileName, *TransferXSecFileName;
  TGRadioButton *DefMatSolidRadio, *DefMatGasRadio, *oUseTarget, *oUseProjectile;
  TGCheckButton *BEnGaussCheck, *BSizeCheck, *pUseCLX, *pUseTransfer, *oSafeCoulexDweiko, *oSafeCoulexClx, *oForceExc, *oForceTargetLikeExit, *oForceBeamLikeExit, *oTExitAngle, *oBExitAngle;
  TCanvas *stoppingCanvas;
  TGCanvas *PhysOpt_Can;
  TGraph *ErrorGraphEl, *ErrorGraphNuc;
  
  TGTransientFrame* ParseWindow;  
  TGTextEntry *SRIMFileNameText, *SRIMtargetText;
  TGNumberEntry *BZnumberSRIM, *BAnumberSRIM;
  TGComboBox *TmatComboSRIM;
  TGComboBox *pTransferTableAngleCombo;  // whose CM angle the table gives: 0 ejectile, 1 recoil
  TGComboBox *pTransferAboveMaxCombo;   // cross-section above the table's last angle: 0 not set, 1 zero, 2 last value
  TGNumberEntryField *scaleNumberSRIM;
  
  vector<vector<Double_t> > ErrPtElVec, ErrPtNucVec;
  
  vector<DefinedMaterial> Materials;
  
  vector<string> ExtElStopPowerFiles;
  vector<string> ExtElStopPowerText;
  vector<string> ExtNucStopPowerFiles;
  vector<string> ExtNucStopPowerText;
  
  unsigned int NoPreDefMat; // Number of pre-defined materials
  
  static const string ELU[111];
  
  // Target layers. The rows are rebuilt when the number of layers changes;
  // these keep each layer's material and thickness (mg/cm2) meanwhile.
  static const int kMaxLayers = 5;
  string LayerMatName[kMaxLayers];
  Double_t LayerThick[kMaxLayers];        // in the layer's unit
  int LayerUnit[kMaxLayers];              // 0 mg/cm2, 1 um
  TGComboBox **TthickUnitCombo;
  Double_t LayerDensity(int i) const;     // g/cm3 of the material layer i shows (0 if none)
  Double_t LayerMgcm2(int i) const;       // thickness of row i in mg/cm2
  Double_t LayerUm(int i) const;          // thickness of row i in um
  void ApplyLayerState();                 // show LayerMatName/LayerThick/LayerUnit in the rows
  TGLabel *TtotalLabel;                   // total thickness, under the layer rows
  void SaveLayerState();
  void BuildLayerRows(int n);
  void RefreshMaterialCombos();          // after Materials changed
  int MaterialIndex(const string& name) const;   // -1 if unknown
  bool CheckMaterial(const DefinedMaterial& m, string& why) const;
  void ResetTarget();                    // before loading a macro
  void BeamSpotMm(Double_t &halfX, Double_t &sigX, Double_t &halfY, Double_t &sigY);
  Double_t TargetSizeMm(Double_t rotY);  // what setTargetSize is given
  Double_t BeamEnergyMeV();              // beam energy in MeV (MeV/u converted)
  Double_t BeamSigmaMeV();               // width of the Gaussian beam energy in MeV
  TRootEmbeddedCanvas *TdrawECanvas;     // 2D drawing of the target
  TRootEmbeddedCanvas *BEnDrawECanvas;   // Gaussian beam energy distribution
  TRootEmbeddedCanvas *BSpotDrawECanvas; // beam spot, head on, with projections
  TGHorizontalFrame *BSpotOuterHFrame;   // spot rows (left) + that plot (right)
  TGComboBox *BSpotShapeCombo;           // 0 circle (/gps/pos/shape Circle), 1 rectangle (GPS default)
  bool SpotIsCircle(){ return BSpotShapeCombo && BSpotShapeCombo->GetSelected()==0; }
  TGHorizontalFrame *BEnOuterHFrame;     // energy rows (left) + that plot (right)
  bool TargetDrawReady;                  // set at the end of the constructor
  TGComboBox *UserMatCombo;
  TGTextButton *RemMatButton;
  TGCheckButton *TcenterCheck;           // /StopSim/target/CenterAtOrigin
  
  // macro import: what the macro set for each layer, applied after reading it
  bool ImportMatSet[kMaxLayers], ImportThickSet[kMaxLayers];
  Double_t ImportThickUm[kMaxLayers];
  Double_t ImportThickTolUm[kMaxLayers];  // half a unit of the last digit the macro wrote
  string ImportWarnings;
  bool killIn2, killIn3, tExitLimit, bExitLimit;

};

#endif