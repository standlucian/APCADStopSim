/// ****************************************************************
/// ** FILE: stopsim.cxx
/// ** GUI for creating macros for MC simulation of ion excitation
/// ** and stopping in StopSim
/// **
/// ** author: Christian Stahl
/// **	 stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#include "stopsim.h"
#include <thread>
#include "uiscale.h"
#include "TColor.h"
#include "TGFont.h"
#include "TSystem.h"
#include "TMath.h"
#include "TGListBox.h"
#include "TCanvas.h"
#include "TLine.h"
#include "TBox.h"
#include "TArrow.h"
#include "TPolyLine.h"
#include "TLatex.h"
#include "TGraph.h"
#include "TH1F.h"
#include "TGaxis.h"
#include "TEllipse.h"
#include "TGPicture.h"
#include "TGButton.h"
#include "TQObject.h"
#include "TGFileDialog.h"
#include "TStyle.h"
#include <algorithm>
#include <fcntl.h>
#include <signal.h>
#include <sys/wait.h>
#include <unistd.h>
#include <iterator>
#include <map>

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

  
  //element names
const string StopSim::ELU[111] = 
{ "  ",
  "H","He","Li","Be","B","C","N","O","F","Ne",
  "Na","Mg","Al","Si","P","S","Cl","Ar","K","Ca",
  "Sc","Ti","V","Cr","Mn","Fe","Co","Ni","Cu","Zn",
  "Ga","Ge","As","Se","Br","Kr","Rb","Sr","Y","Zr",
  "Nb","Mo","Tc","Ru","Rh","Pd","Ag","Cd","In","Sn",
  "Sb","Te","I","Xe","Cs","Ba","La","Ce","Pr","Nd",
  "Pm","Sm","Eu","Gd","Tb","Dy","Ho","Er","Tm","Yb",
  "Lu","Hf","Ta"," W","Re","Os","Ir","Pt","Au","Hg",
  "Tl","Pb","Bi","Po","At","Rn","Fr","Ra","Ac","Th",
  "Pa","U","Np","Pu","Am","Cm","Bk","Cf","Es","Fm",
  "Md","No","Lr","Rf","Db","Sg","Bh","Hs","Mt","UN"
};

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

StopSim::StopSim(const TGWindow *p, const TGWindow *main) : TGTransientFrame(p,main,UIS(450),UIS(670), kFixedSize)
{  
  RunTimer=0; RunPid=0; RunStopClicks=0; RunLogPos=0;
  nLayers=0;
  DefinedMaterial aMat;
  
  MainWin = const_cast<TGWindow*>(main);
  rApp = reinterpret_cast<RootApp*>(const_cast<TGWindow*>(main));
  
  UserMatCombo=0; RemMatButton=0; TcenterCheck=0; TdrawECanvas=0; BEnDrawECanvas=0; BSpotDrawECanvas=0; BSpotShapeCombo=0; TargetDrawReady=false; TtotalLabel=0;
  for(int i=0; i<kMaxLayers; i++){
    LayerMatName[i]="Aluminium";
    LayerThick[i]=1.;
    LayerUnit[i]=0;
    ImportMatSet[i]=ImportThickSet[i]=false;
    ImportThickUm[i]=0.;
    ImportThickTolUm[i]=0.;
  }
  
  //Predefined Materials: the materials StopSim itself defines (StopSimMaterial.cc,
  //StopSimDetectorConstruction.cc), with the same densities: keep them in step.
  //Single elements: every element solid at room temperature and long-lived up to U,
  //all with the Geant4 NIST densities. They are not written
  //to the macro. Vacuum is StopSim's world material and not offered here.
  struct { const char* name; Double_t dens; bool gas; } preDef[] = {
    {"Air", 0.00129, true},
    {"Aluminium", 2.699, false},
    {"Antimony", 6.691, false},
    {"Arsenic", 5.73, false},
    {"Barium", 3.5, false},
    {"Beryllium", 1.848, false},
    {"Bismuth", 9.747, false},
    {"Boron", 2.37, false},
    {"Cadmium", 8.65, false},
    {"Caesium", 1.873, false},
    {"Calcium", 1.55, false},
    {"Carbon", 2.0, false},
    {"Cerium", 6.657, false},
    {"Chromium", 7.18, false},
    {"Cobalt", 8.9, false},
    {"Copper", 8.96, false},
    {"CsI", 4.51, false},
    {"Dysprosium", 8.55, false},
    {"Erbium", 9.066, false},
    {"Europium", 5.243, false},
    {"Gadolinium", 7.9004, false},
    {"Gallium", 5.904, false},
    {"Germanium", 5.323, false},
    {"Gold", 19.32, false},
    {"Hafnium", 13.31, false},
    {"HeGold", 19.395, false},    // gold with 0.3853 % (by mass) 3He
    {"Holmium", 8.795, false},
    {"Indium", 7.31, false},
    {"Iodine", 4.93, false},
    {"Iridium", 22.42, false},
    {"Iron", 7.874, false},
    {"Lanthanum", 6.154, false},
    {"Lead", 11.35, false},
    {"Lithium", 0.534, false},
    {"Lutetium", 9.84, false},
    {"Magnesium", 1.74, false},
    {"Manganese", 7.44, false},
    {"Molybdenum", 10.22, false},
    {"Neodymium", 6.9, false},
    {"Nickel", 8.902, false},
    {"Niobium", 8.57, false},
    {"Osmium", 22.57, false},
    {"Palladium", 12.02, false},
    {"Phosphorus", 2.2, false},
    {"Platinum", 21.45, false},
    {"Potassium", 0.862, false},
    {"Praseodymium", 6.71, false},
    {"Rhenium", 21.02, false},
    {"Rhodium", 12.41, false},
    {"Rubidium", 1.532, false},
    {"Ruthenium", 12.41, false},
    {"Samarium", 7.46, false},
    {"Scandium", 2.989, false},
    {"Selenium", 4.5, false},
    {"Silicon", 2.33, false},
    {"Silver", 10.5, false},
    {"Sodium", 0.971, false},
    {"Strontium", 2.54, false},
    {"Sulfur", 2.0, false},
    {"Tantalum", 16.654, false},
    {"Tellurium", 6.24, false},
    {"Terbium", 8.229, false},
    {"Thallium", 11.72, false},
    {"Thorium", 11.72, false},
    {"Thulium", 9.321, false},
    {"Tin", 7.31, false},
    {"Titanium", 4.54, false},
    {"Tungsten", 19.3, false},
    {"Uranium", 18.95, false},
    {"Vanadium", 6.11, false},
    {"Ytterbium", 6.73, false},
    {"Yttrium", 4.469, false},
    {"Zinc", 7.133, false},
    {"Zirconium", 6.506, false},
  };
  for(auto &m : preDef){
    aMat.name = m.name;
    aMat.dens = m.dens;
    aMat.IsGas = m.gas;
    if(m.gas){ aMat.temp = 293.15; aMat.pres = 101325.; }
    else { aMat.temp = 0; aMat.pres = 0; }
    Materials.push_back(aMat);
  }
  
  NoPreDefMat=Materials.size();
  
  MainVFrame = new TGVerticalFrame(this,UIS(450),UIS(500), kFixedSize);
  AddFrame(MainVFrame, new TGLayoutHints(kLHintsExpandX|kLHintsFillX|kLHintsExpandY|kLHintsFillY,UIS(5),UIS(5),UIS(10),0));
  
	// tab widget
	TGTab *TabFrame = new TGTab(MainVFrame,UIS(450),UIS(500));
	MainVFrame->AddFrame(TabFrame, new TGLayoutHints(kLHintsExpandX|kLHintsFillX|kLHintsExpandY|kLHintsFillY,UIS(2),UIS(2),UIS(2),UIS(2)));
	
/// Target Setup
	tSetupFrame = TabFrame->AddTab("Target");
	tSetupFrame->SetLayoutManager(new TGVerticalLayout(tSetupFrame));

	// Number of layers
	TGHorizontalFrame *TSetupHFrame = new TGHorizontalFrame(tSetupFrame,UIS(119),UIS(26),kHorizontalFrame);
	tSetupFrame->AddFrame(TSetupHFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(20),UIS(2),UIS(20),UIS(2)));
		TGLabel *TnumLabel = new TGLabel(TSetupHFrame,"Layers:");
		TnumLabel->SetTextJustify(36);
		TnumLabel->SetMargins(0,0,0,0);
		TnumLabel->SetWrapLength(-1);
		TSetupHFrame->AddFrame(TnumLabel, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));

		// combo box
		TnumCombo = new TGComboBox(TSetupHFrame,-1,kHorizontalFrame | kSunkenFrame | kDoubleBorder | kOwnBackground);
		TSetupHFrame->AddFrame(TnumCombo, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
		TnumCombo->AddEntry("1 ",0);
		TnumCombo->AddEntry("2 ",1);
		TnumCombo->AddEntry("3 ",2);
		TnumCombo->AddEntry("4 ",3);
		TnumCombo->AddEntry("5 ",4);
		TnumCombo->Resize(UIS(56),UIS(22));
		TnumCombo->Connect("Selected(Int_t)", "StopSim", this, "SetLayerNum(Int_t)");	
		
		TGLabel *TrotLabel = new TGLabel(TSetupHFrame,"Rotation (Y):");
		TrotLabel->SetTextJustify(36);
		TrotLabel->SetMargins(0,0,0,0);
		TrotLabel->SetWrapLength(-1);
		TSetupHFrame->AddFrame(TrotLabel, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(15),UIS(2),UIS(2),UIS(2)));

		TrotLabelNumber = new TGNumberEntryField(TSetupHFrame, -1, 0., TGNumberFormat::kNESReal,TGNumberFormat::kNEAAnyNumber);
		TrotLabelNumber->Resize(UIS(50),TrotLabelNumber->GetDefaultHeight());
		TSetupHFrame->AddFrame(TrotLabelNumber, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
		
		TGLabel *TrotLabel2 = new TGLabel(TSetupHFrame,"deg");
		TrotLabel2->SetTextJustify(36);
		TrotLabel2->SetMargins(0,0,0,0);
		TrotLabel2->SetWrapLength(-1);
		TSetupHFrame->AddFrame(TrotLabel2, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
		TrotLabelNumber->Connect("TextChanged(char*)", "StopSim", this, "DrawTarget()");
		TrotLabelNumber->SetToolTipText("Rotation of the target around the vertical (Y) axis.\nMust be between -90 and 90 deg (exclusive);\nfor the beam to enter through the last layer, reverse the layer order instead.");

		// in the top row, to leave room for 5 layers and the totals row
		TcenterCheck = new TGCheckButton(TSetupHFrame,"Origin at target centre");
		TcenterCheck->SetState(kButtonDown);   // StopSim's default
		TcenterCheck->SetToolTipText("/StopSim/target/CenterAtOrigin: the positions in the output (reaction vertices,\nexit points) are given relative to the centre of the whole target (on)\nor to the point where the beam enters its front face (off).");
		TSetupHFrame->AddFrame(TcenterCheck, new TGLayoutHints(kLHintsLeft | kLHintsCenterY,UIS(15),UIS(2),UIS(2),UIS(2)));

	TListFrame = new TGVerticalFrame(tSetupFrame,UIS(119),UIS(26),kVerticalFrame);
	tSetupFrame->AddFrame(TListFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(20),UIS(2),UIS(2),UIS(2)));
 		
	// under the layer rows: reverse button, total thickness, save the drawing
	TGHorizontalFrame *TtotalHFrame = new TGHorizontalFrame(tSetupFrame,UIS(469),UIS(26),kHorizontalFrame);
	tSetupFrame->AddFrame(TtotalHFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsExpandX,UIS(22),UIS(5),UIS(2),UIS(2)));
		TGTextButton *TrevButton = new TGTextButton(TtotalHFrame, "Reverse");
		TrevButton->SetToolTipText("Reverse the order of the layers (the last layer becomes layer 1, facing the beam).\nThe kill-tracking choice on the Output tab counts layers from the beam side\nand is not changed.");
		TrevButton->Connect("Clicked()","StopSim",this,"ReverseLayers()");
		TtotalHFrame->AddFrame(TrevButton, new TGLayoutHints(kLHintsLeft | kLHintsCenterY,UIS(2),UIS(8),UIS(2),UIS(2)));
		TtotalLabel = new TGLabel(TtotalHFrame,"Total:");
		TtotalLabel->SetTextJustify(kTextLeft);
		TtotalHFrame->AddFrame(TtotalLabel, new TGLayoutHints(kLHintsLeft | kLHintsCenterY | kLHintsExpandX,UIS(2),UIS(2),UIS(2),UIS(2)));
		TGTextButton *TsaveDrawButton = new TGTextButton(TtotalHFrame, "Save drawing...");
		TsaveDrawButton->SetToolTipText("Save the drawing below as PNG, PDF, SVG or EPS\n(PDF/SVG/EPS are vector graphics and scale without blurring).");
		TsaveDrawButton->Connect("Clicked()","StopSim",this,"SaveTargetDrawing()");
		TtotalHFrame->AddFrame(TsaveDrawButton, new TGLayoutHints(kLHintsRight | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
 		
		TnumCombo->Select(0);  

	// Define Materials
	TdefineGFrame = new TGGroupFrame(tSetupFrame,"Define Material");
	TdefineGFrame->SetLayoutManager(new TGVerticalLayout(TdefineGFrame));
	TdefineGFrame->Resize(UIS(672),UIS(280));
	tSetupFrame->AddFrame(TdefineGFrame, new TGLayoutHints(kLHintsLeft | kLHintsBottom | kLHintsExpandX,UIS(5),UIS(5),UIS(2),UIS(2)));
	
	// 2D drawing of the target (top view), right above "Define Material"
	TdrawECanvas = new TRootEmbeddedCanvas("TargetDrawing", tSetupFrame, UIS(430), UIS(118));
	TabFrame->Connect("Selected(Int_t)", "StopSim", this, "DrawTarget()");   // beam settings live on another tab
	tSetupFrame->AddFrame(TdrawECanvas, new TGLayoutHints(kLHintsLeft | kLHintsBottom | kLHintsExpandX,UIS(5),UIS(5),UIS(2),UIS(2)));
	
		// horizontal frame
		TGHorizontalFrame *DefMatHFrame = new TGHorizontalFrame(TdefineGFrame,UIS(368),UIS(64),kHorizontalFrame);
		TdefineGFrame->AddFrame(DefMatHFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
			
			TGLabel *DefMatNameLabel = new TGLabel(DefMatHFrame,"Name:");
			DefMatNameLabel->SetTextJustify(36);
			DefMatNameLabel->SetMargins(0,0,0,0);
			DefMatNameLabel->SetWrapLength(-1);
			DefMatHFrame->AddFrame(DefMatNameLabel, new TGLayoutHints(kLHintsLeft | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));

			DefMatNameEntry = new TGTextEntry(DefMatHFrame, new TGTextBuffer(15),-1,kSunkenFrame | kDoubleBorder);
			DefMatNameEntry->SetMaxLength(4096);
			DefMatNameEntry->SetAlignment(kTextLeft);
			DefMatNameEntry->SetText("NewMat");
			DefMatNameEntry->Resize(UIS(100),DefMatNameEntry->GetDefaultHeight());
			DefMatHFrame->AddFrame(DefMatNameEntry, new TGLayoutHints(kLHintsLeft | kLHintsCenterY,UIS(10),UIS(2),UIS(2),UIS(2)));
			
			TGLabel *DefMatDensLabel = new TGLabel(DefMatHFrame,"Density:");
			DefMatDensLabel->SetTextJustify(36);
			DefMatDensLabel->SetMargins(0,0,0,0);
			DefMatDensLabel->SetWrapLength(-1);
			DefMatHFrame->AddFrame(DefMatDensLabel, new TGLayoutHints(kLHintsLeft | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));

			DefMatDensEntry = new TGNumberEntryField(DefMatHFrame, -1, 1, TGNumberFormat::kNESReal,TGNumberFormat::kNEANonNegative);
			DefMatDensEntry->Resize(UIS(50),DefMatDensEntry->GetDefaultHeight());
			DefMatHFrame->AddFrame(DefMatDensEntry, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(10),UIS(2),UIS(2),UIS(2)));
			
			TGLabel *DefMatDensUnitLabel = new TGLabel(DefMatHFrame,"g/cm3");
			DefMatDensUnitLabel->SetTextJustify(36);
			DefMatDensUnitLabel->SetMargins(0,0,0,0);
			DefMatDensUnitLabel->SetWrapLength(-1);
			DefMatHFrame->AddFrame(DefMatDensUnitLabel, new TGLayoutHints(kLHintsLeft | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
			
			// horizontal frame
			TGHorizontalFrame *DefMatFormulaHFrame = new TGHorizontalFrame(TdefineGFrame,UIS(233),UIS(26),kHorizontalFrame);
			TdefineGFrame->AddFrame(DefMatFormulaHFrame, new TGLayoutHints(kLHintsLeft| kLHintsTop,UIS(2),UIS(2),UIS(2),0));
			
				TGLabel *DefMatFormulaLabel = new TGLabel(DefMatFormulaHFrame,"Formula (e.g. H2-O for water, N0.78-O0.22 by mass)");
				DefMatFormulaLabel->SetTextJustify(36);
				DefMatFormulaLabel->SetMargins(0,0,0,0);
				DefMatFormulaLabel->SetWrapLength(-1);
				DefMatFormulaHFrame->AddFrame(DefMatFormulaLabel, new TGLayoutHints(kLHintsLeft | kLHintsCenterY,UIS(2),UIS(2),UIS(2),00));
			
				DefMatFormEntry = new TGTextEntry(DefMatFormulaHFrame, new TGTextBuffer(15),-1,kSunkenFrame | kDoubleBorder);
				DefMatFormEntry->SetMaxLength(4096);
				DefMatFormEntry->SetAlignment(kTextLeft);
				DefMatFormEntry->Resize(UIS(100),DefMatFormEntry->GetDefaultHeight());
				DefMatFormulaHFrame->AddFrame(DefMatFormEntry, new TGLayoutHints(kLHintsLeft | kLHintsCenterY,UIS(10),UIS(2),UIS(2),0));
				
			// horizontal frame
			TGHorizontalFrame *DefMatStateHFrame = new TGHorizontalFrame(TdefineGFrame,UIS(370),UIS(30),kHorizontalFrame|kFixedSize);
			TdefineGFrame->AddFrame(DefMatStateHFrame, new TGLayoutHints(kLHintsLeft| kLHintsTop,0,0,0,0));
			
				TGButtonGroup *DefMatStateBGroup = new TGButtonGroup(DefMatStateHFrame,328,26,kHorizontalFrame);
				DefMatStateHFrame->AddFrame(DefMatStateBGroup, new TGLayoutHints(kLHintsLeft | kLHintsTop, 0,0,0,0));
				DefMatStateBGroup->Connect("Clicked(Int_t)","StopSim",this,"ToggleGasState()");
				
					DefMatSolidRadio = new TGRadioButton(DefMatStateBGroup,"Solid");
					DefMatSolidRadio->SetState(kButtonDown);
					DefMatStateBGroup->AddFrame(DefMatSolidRadio, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
					
					DefMatGasRadio = new TGRadioButton(DefMatStateBGroup,"Gas State");
					DefMatStateBGroup->AddFrame(DefMatGasRadio, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
					
			DefMatGasHFrame = new TGHorizontalFrame(TdefineGFrame,UIS(328),UIS(26),kHorizontalFrame);
			TdefineGFrame->AddFrame(DefMatGasHFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),0,0));
			
				DefMatTempLabel = new TGLabel(DefMatGasHFrame,"Temperature:");
				DefMatTempLabel->SetTextJustify(36);
				DefMatTempLabel->SetMargins(0,0,0,0);
				DefMatTempLabel->SetWrapLength(-1);
				
				DefMatTempEntry = new TGNumberEntryField(DefMatGasHFrame, -1, 300, TGNumberFormat::kNESReal,TGNumberFormat::kNEAPositive);
				DefMatTempEntry->Resize(UIS(40),DefMatTempEntry->GetDefaultHeight());
				
				DefMatPresLabel = new TGLabel(DefMatGasHFrame,"Kelvin   Pressure:");
				DefMatPresLabel->SetTextJustify(36);
				DefMatPresLabel->SetMargins(0,0,0,0);
				DefMatPresLabel->SetWrapLength(-1);
				
				DefMatPresEntry = new TGNumberEntryField(DefMatGasHFrame, -1, 1, TGNumberFormat::kNESReal,TGNumberFormat::kNEAPositive);
				DefMatPresEntry->Resize(UIS(40),DefMatPresEntry->GetDefaultHeight());

				DefMatPresUnitLabel = new TGLabel(DefMatGasHFrame,"Pascal");
				DefMatPresUnitLabel->SetTextJustify(36);
				DefMatPresUnitLabel->SetMargins(0,0,0,0);
				DefMatPresUnitLabel->SetWrapLength(-1);
			
	TGHorizontalFrame *DefMatButtonHFrame = new TGHorizontalFrame(TdefineGFrame,UIS(400),UIS(30),kHorizontalFrame);
	TdefineGFrame->AddFrame(DefMatButtonHFrame, new TGLayoutHints(kLHintsLeft|kLHintsExpandX,UIS(2),UIS(2),UIS(10),UIS(5)));
	
		DefMatButton = new TGTextButton(DefMatButtonHFrame, "Add to List");
		DefMatButtonHFrame->AddFrame(DefMatButton, new TGLayoutHints(kLHintsLeft|kLHintsCenterY|kLHintsExpandX,UIS(2),UIS(10),UIS(2),UIS(2)));
		DefMatButton->Connect("Clicked()","StopSim",this,"DefineMaterial()");
		
		TGLabel *UserMatLabel = new TGLabel(DefMatButtonHFrame,"User materials:");
		DefMatButtonHFrame->AddFrame(UserMatLabel, new TGLayoutHints(kLHintsLeft | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
		
		UserMatCombo = new TGComboBox(DefMatButtonHFrame,-1,kHorizontalFrame | kSunkenFrame | kDoubleBorder | kOwnBackground);
		DefMatButtonHFrame->AddFrame(UserMatCombo, new TGLayoutHints(kLHintsLeft | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
		UserMatCombo->Resize(UIS(100),UIS(22));
		UserMatCombo->Connect("Selected(Int_t)", "StopSim", this, "SelectUserMaterial(Int_t)");
		UserMatCombo->GetListBox()->GetContainer()->Connect("KeyPressed(TGFrame*,UInt_t,UInt_t)", "StopSim", this, "MaterialListKey(TGFrame*,UInt_t,UInt_t)");
		
		RemMatButton = new TGTextButton(DefMatButtonHFrame, "Remove");
		RemMatButton->SetToolTipText("Remove the user-defined material chosen on the left.\n(Choosing one also shows its definition above.)");
		DefMatButtonHFrame->AddFrame(RemMatButton, new TGLayoutHints(kLHintsLeft|kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
		RemMatButton->Connect("Clicked()","StopSim",this,"RemoveMaterial()");
		RefreshMaterialCombos();

/// Beam Setup
	bSetupFrame = TabFrame->AddTab("Beam");
	bSetupFrame->SetLayoutManager(new TGVerticalLayout(bSetupFrame));
	
		TGLabel *BspeciesLabel = new TGLabel(bSetupFrame,"Beam Species");
		BspeciesLabel->SetTextJustify(36);
		BspeciesLabel->SetMargins(0,0,0,0);
		BspeciesLabel->SetWrapLength(-1);
		bSetupFrame->AddFrame(BspeciesLabel, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(20),UIS(2),UIS(20),UIS(2)));

		// horizontal frame
		TGHorizontalFrame *BspeciesHFrame = new TGHorizontalFrame(bSetupFrame,UIS(406),UIS(26),kHorizontalFrame);
		bSetupFrame->AddFrame(BspeciesHFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(20),UIS(2),UIS(2),UIS(2)));
		
			TGLabel *BZlabel = new TGLabel(BspeciesHFrame,"Z");
			BZlabel->SetTextJustify(36);
			BZlabel->SetMargins(0,0,0,0);
			BZlabel->SetWrapLength(-1);
			BspeciesHFrame->AddFrame(BZlabel, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
			
			BZnumber = new TGNumberEntry(BspeciesHFrame, (Double_t) 1,5,-1, TGNumberFormat::kNESInteger, TGNumberFormat::kNEAPositive);
			BspeciesHFrame->AddFrame(BZnumber, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
			
			TGLabel *BAlabel = new TGLabel(BspeciesHFrame,"A");
			BAlabel->SetTextJustify(36);
			BAlabel->SetMargins(0,0,0,0);
			BAlabel->SetWrapLength(-1);
			BspeciesHFrame->AddFrame(BAlabel, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(20),UIS(2),UIS(2),UIS(2)));
			
			BAnumber = new TGNumberEntry(BspeciesHFrame, (Double_t) 1,5,-1, TGNumberFormat::kNESInteger, TGNumberFormat::kNEAPositive);
			BspeciesHFrame->AddFrame(BAnumber, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
			
			// the isotope the Z and A make, e.g. "11B"
			BIsotopeLabel = new TGLabel(BspeciesHFrame,"");
			BIsotopeLabel->SetTextJustify(kTextLeft);
			BIsotopeLabel->SetMinWidth(UIS(120));
			BspeciesHFrame->AddFrame(BIsotopeLabel, new TGLayoutHints(kLHintsLeft | kLHintsCenterY,UIS(20),UIS(2),UIS(2),UIS(2)));
			BZnumber->GetNumberEntry()->Connect("TextChanged(char*)", "StopSim", this, "UpdateBeamIsotope()");
			BAnumber->GetNumberEntry()->Connect("TextChanged(char*)", "StopSim", this, "UpdateBeamIsotope()");
			UpdateBeamIsotope();
			
			// no initial charge state field for now: the ion starts fully stripped
			// (Q = Z, Geant4's default). See ROADMAP "To investigate".
			
		TGHorizontal3DLine *fHorizontal3DLine1458 = new TGHorizontal3DLine(bSetupFrame);
		bSetupFrame->AddFrame(fHorizontal3DLine1458, new TGLayoutHints(kLHintsExpandX | kLHintsTop,UIS(20),UIS(20),UIS(10),UIS(10)));

		BEnGaussCheck = new TGCheckButton(bSetupFrame,"Gaussian Energy Distribution");
		BEnGaussCheck->SetTextJustify(36);
		BEnGaussCheck->SetMargins(0,0,0,0);
		BEnGaussCheck->SetWrapLength(-1);
		BEnGaussCheck->Connect("Clicked()","StopSim",this,"ToggleGauss()");
		bSetupFrame->AddFrame(BEnGaussCheck, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(20),UIS(2),UIS(2),UIS(2)));
		
		// energy and width rows on the left, the Gaussian drawn on the right
		BEnOuterHFrame = new TGHorizontalFrame(bSetupFrame,UIS(430),UIS(70),kHorizontalFrame);
		bSetupFrame->AddFrame(BEnOuterHFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsExpandX,0,0,0,0));
		TGVerticalFrame *BEnRowsVFrame = new TGVerticalFrame(BEnOuterHFrame);
		BEnOuterHFrame->AddFrame(BEnRowsVFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop,0,0,0,0));
		BEnDrawECanvas = new TRootEmbeddedCanvas("BeamEnergyDrawing", BEnOuterHFrame, UIS(165), UIS(66));
		BEnOuterHFrame->AddFrame(BEnDrawECanvas, new TGLayoutHints(kLHintsRight | kLHintsTop,UIS(2),UIS(10),UIS(2),UIS(2)));
		
		// horizontal frame
		BEnHFrame = new TGHorizontalFrame(BEnRowsVFrame,UIS(736),UIS(36),kHorizontalFrame);
		BEnRowsVFrame->AddFrame(BEnHFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(20),UIS(2),UIS(2),UIS(2)));
				
			TGLabel *BEnLabel = new TGLabel(BEnHFrame,"Beam Energy");
			BEnLabel->SetTextJustify(36);
			BEnLabel->SetMargins(0,0,0,0);
			BEnLabel->SetWrapLength(-1);
			BEnHFrame->AddFrame(BEnLabel, new TGLayoutHints(kLHintsLeft | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
			
 			BEnNumber = new TGNumberEntryField(BEnHFrame, -1, 300, TGNumberFormat::kNESReal,TGNumberFormat::kNEAPositive);
 			BEnNumber->Resize(UIS(60),BEnNumber->GetDefaultHeight());
 			BEnHFrame->AddFrame(BEnNumber, new TGLayoutHints(kLHintsLeft | kLHintsCenterY,UIS(10),UIS(2),UIS(2),UIS(2)));
			
			BEnUnit = new TGComboBox(BEnHFrame,-1,kHorizontalFrame | kSunkenFrame | kDoubleBorder | kOwnBackground);
			BEnHFrame->AddFrame(BEnUnit, new TGLayoutHints(kLHintsLeft | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
			BEnUnit->AddEntry("MeV",0);
			BEnUnit->AddEntry("MeV/u",1);
			BEnUnit->Resize(UIS(65),UIS(22));
			BEnUnit->Select(0);

		// horizontal frame
		BEnGaussHFrame = new TGHorizontalFrame(BEnRowsVFrame,UIS(736),UIS(32),kHorizontalFrame);
		BEnRowsVFrame->AddFrame(BEnGaussHFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(20),UIS(2),UIS(2),UIS(2)));
		
			BEnSigmaLabel = new TGLabel(BEnGaussHFrame,"Width Sigma:");
			BEnSigmaLabel->SetTextJustify(36);
			BEnSigmaLabel->SetMargins(0,0,0,0);
			BEnSigmaLabel->SetWrapLength(-1);
			
			BEnSigmaNumber = new TGNumberEntryField(BEnGaussHFrame, -1, 3, TGNumberFormat::kNESReal,TGNumberFormat::kNEAPositive);
 			BEnSigmaNumber->Resize(UIS(60),BEnSigmaNumber->GetDefaultHeight());
			
			BEnSigmaUnit = new TGComboBox(BEnGaussHFrame,-1,kHorizontalFrame | kSunkenFrame | kDoubleBorder | kOwnBackground);
			BEnSigmaUnit->AddEntry("MeV",0);
			BEnSigmaUnit->AddEntry("MeV/u",1);
			BEnSigmaUnit->AddEntry("%",2);
			BEnSigmaUnit->Resize(UIS(65),UIS(22));
			BEnSigmaUnit->Select(0);
			
			// redraw the Gaussian on any change of energy, width, units or A (MeV/u)
			BEnNumber->Connect("TextChanged(char*)", "StopSim", this, "DrawBeamEnergy()");
			BEnSigmaNumber->Connect("TextChanged(char*)", "StopSim", this, "DrawBeamEnergy()");
			BEnUnit->Connect("Selected(Int_t)", "StopSim", this, "DrawBeamEnergy()");
			BEnSigmaUnit->Connect("Selected(Int_t)", "StopSim", this, "DrawBeamEnergy()");
			BAnumber->GetNumberEntry()->Connect("TextChanged(char*)", "StopSim", this, "DrawBeamEnergy()");
			
		TGHorizontal3DLine *fHorizontal3DLine1459 = new TGHorizontal3DLine(bSetupFrame);
		bSetupFrame->AddFrame(fHorizontal3DLine1459, new TGLayoutHints(kLHintsExpandX | kLHintsTop,UIS(20),UIS(20),UIS(10),UIS(10)));
		
		
		BSizeCheck = new TGCheckButton(bSetupFrame,"Spatially extended beam");
		BSizeCheck->SetTextJustify(36);
		BSizeCheck->SetMargins(0,0,0,0);
		BSizeCheck->SetWrapLength(-1);
		BSizeCheck->Connect("Clicked()","StopSim",this,"ToggleBSize()");
		bSetupFrame->AddFrame(BSizeCheck, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(20),UIS(2),UIS(2),UIS(2)));
		
		// spot rows on the left, the spot drawn on the right (all hidden for a pencil beam)
		BSpotOuterHFrame = new TGHorizontalFrame(bSetupFrame,UIS(430),UIS(120),kHorizontalFrame);
		bSetupFrame->AddFrame(BSpotOuterHFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsExpandX,0,0,0,0));
		TGVerticalFrame *BSpotRowsVFrame = new TGVerticalFrame(BSpotOuterHFrame);
		BSpotOuterHFrame->AddFrame(BSpotRowsVFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop,0,0,0,0));
		BSpotDrawECanvas = new TRootEmbeddedCanvas("BeamSpotDrawing", BSpotOuterHFrame, UIS(120), UIS(120));
		BSpotOuterHFrame->AddFrame(BSpotDrawECanvas, new TGLayoutHints(kLHintsRight | kLHintsTop,UIS(2),UIS(10),UIS(2),UIS(2)));
		
		// one row: a label in a fixed-width box (so the numbers line up), number, unit
		auto spotRow = [&](const char *text, TGLabel *&label, TGNumberEntryField *&number, TGComboBox *&unit) -> TGHorizontalFrame* {
			TGHorizontalFrame *row = new TGHorizontalFrame(BSpotRowsVFrame,UIS(300),UIS(26),kHorizontalFrame);
			BSpotRowsVFrame->AddFrame(row, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(20),0,0,0));
			TGHorizontalFrame *box = new TGHorizontalFrame(row,UIS(80),UIS(22),kHorizontalFrame | kFixedWidth);
			row->AddFrame(box, new TGLayoutHints(kLHintsLeft | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
			label = new TGLabel(box,text);
			box->AddFrame(label, new TGLayoutHints(kLHintsLeft | kLHintsCenterY,0,0,0,0));
			number = new TGNumberEntryField(row, -1, 0, TGNumberFormat::kNESReal,TGNumberFormat::kNEANonNegative);
			number->Resize(UIS(60),number->GetDefaultHeight());
			number->Connect("TextChanged(char*)", "StopSim", this, "DrawBeamSpot()");
			row->AddFrame(number, new TGLayoutHints(kLHintsLeft | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
			unit = new TGComboBox(row,-1,kHorizontalFrame | kSunkenFrame | kDoubleBorder | kOwnBackground);
			unit->AddEntry("um",0);
			unit->AddEntry("mm",1);
			unit->AddEntry("cm",2);
			unit->Resize(UIS(50),UIS(22));
			unit->Select(1);
			unit->Connect("Selected(Int_t)", "StopSim", this, "DrawBeamSpot()");
			row->AddFrame(unit, new TGLayoutHints(kLHintsLeft | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
			return row;
		};
		
		TGHorizontalFrame *BShapeFrame = new TGHorizontalFrame(BSpotRowsVFrame,UIS(300),UIS(26),kHorizontalFrame);
		BSpotRowsVFrame->AddFrame(BShapeFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(20),0,0,0));
			TGHorizontalFrame *BShapeBox = new TGHorizontalFrame(BShapeFrame,UIS(80),UIS(22),kHorizontalFrame | kFixedWidth);
			BShapeFrame->AddFrame(BShapeBox, new TGLayoutHints(kLHintsLeft | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
			BShapeBox->AddFrame(new TGLabel(BShapeBox,"Shape"), new TGLayoutHints(kLHintsLeft | kLHintsCenterY,0,0,0,0));
			BSpotShapeCombo = new TGComboBox(BShapeFrame,-1,kHorizontalFrame | kSunkenFrame | kDoubleBorder | kOwnBackground);
			BSpotShapeCombo->AddEntry("Circle",0);
			BSpotShapeCombo->AddEntry("Rectangle",1);
			BSpotShapeCombo->Resize(UIS(114),UIS(22));
			BSpotShapeCombo->Select(0, kFALSE);
			BSpotShapeCombo->Connect("Selected(Int_t)", "StopSim", this, "SetSpotShape()");
			BShapeFrame->AddFrame(BSpotShapeCombo, new TGLayoutHints(kLHintsLeft | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
		
		// GPS (/gps/pos/type Beam): x = uniform over the circle or the rectangle,
		// plus a Gaussian of sigma_x; the same in y
		BWidthXFrame = spotRow("Radius", BWidthXLabel, BWidthXNumber, BWidthXUnit);
		BWidthYFrame = spotRow("Half width Y", BWidthYLabel, BWidthYNumber, BWidthYUnit);
		BSigmaXFrame = spotRow("Sigma X", BSigmaXLabel, BSigmaXNumber, BSigmaXUnit);
		BSigmaYFrame = spotRow("Sigma Y", BSigmaYLabel, BSigmaYNumber, BSigmaYUnit);
		BWidthXNumber->SetToolTipText("Circle: radius of the uniformly filled disc (/gps/pos/radius).\nRectangle: half width in x (/gps/pos/halfx); the spot is uniform over +-this.");
		BWidthYNumber->SetToolTipText("Half width in y (/gps/pos/halfy); the spot is uniform over +-this.");
		BSigmaXNumber->SetToolTipText("Gaussian smearing added to each ion's x (/gps/pos/sigma_x).\nWith radius / half width 0 the spot is a pure Gaussian.");
		BSigmaYNumber->SetToolTipText("Gaussian smearing added to each ion's y (/gps/pos/sigma_y).\nWith radius / half width 0 the spot is a pure Gaussian.");
		
		
		TGHorizontal3DLine *fHorizontal3DLine1452 = new TGHorizontal3DLine(bSetupFrame);
		bSetupFrame->AddFrame(fHorizontal3DLine1452, new TGLayoutHints(kLHintsExpandX | kLHintsTop,UIS(20),UIS(20),UIS(10),UIS(10)));
			
		// horizontal frame
		TGHorizontalFrame *BprimHFrame = new TGHorizontalFrame(bSetupFrame,UIS(406),UIS(26),kHorizontalFrame);
		bSetupFrame->AddFrame(BprimHFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(20),UIS(2),UIS(2),UIS(2)));
		
			BprimLabel = new TGLabel(BprimHFrame,"Number of primary Ions");
			BprimLabel->SetTextJustify(36);
			BprimLabel->SetMargins(0,0,0,0);
			BprimLabel->SetWrapLength(-1);
			BprimHFrame->AddFrame(BprimLabel, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
			
			Bprimnumber = new TGNumberEntry(BprimHFrame, (Double_t) 100000,8,-1, TGNumberFormat::kNESInteger, TGNumberFormat::kNEAPositive);
			BprimHFrame->AddFrame(Bprimnumber, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
		
		// stop the run after a number of recorded reactions (/StopSim/run/stopAfterReactions)
		TGHorizontalFrame *BreacHFrame = new TGHorizontalFrame(bSetupFrame,UIS(406),UIS(26),kHorizontalFrame);
		bSetupFrame->AddFrame(BreacHFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(20),UIS(2),UIS(2),UIS(2)));
		
			BreacCheck = new TGCheckButton(BreacHFrame,"Stop after");
			BreacCheck->SetToolTipText("End the run once this many reactions have been recorded (written as traces).\nThe run can also be capped on beam ions or time (rows below).");
			BreacCheck->Connect("Clicked()","StopSim",this,"ToggleReactionTarget()");
			BreacHFrame->AddFrame(BreacCheck, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
			
			BreacNumber = new TGNumberEntry(BreacHFrame, (Double_t) 5000,8,-1, TGNumberFormat::kNESInteger, TGNumberFormat::kNEAPositive);
			BreacHFrame->AddFrame(BreacNumber, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
			
			TGLabel *BreacLabel = new TGLabel(BreacHFrame,"recorded reactions");
			BreacHFrame->AddFrame(BreacLabel, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
			BreacNumber->SetState(kFALSE);
		
		// caps for a run that ends on the reaction target (shown with it)
		BcapVFrame = new TGVerticalFrame(bSetupFrame);
		bSetupFrame->AddFrame(BcapVFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(42),UIS(2),0,UIS(2)));
			TGHorizontalFrame *BcapEvFrame = new TGHorizontalFrame(BcapVFrame);
			BcapVFrame->AddFrame(BcapEvFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop,0,0,0,0));
			BcapEvCheck = new TGCheckButton(BcapEvFrame,"At most");
			BcapEvCheck->SetState(kButtonDown);
			BcapEvCheck->SetToolTipText("Also end the run after this many beam ions (/run/beamOn),\neven if the reaction target is not reached.");
			BcapEvCheck->Connect("Clicked()","StopSim",this,"ToggleCaps()");
			BcapEvFrame->AddFrame(BcapEvCheck, new TGLayoutHints(kLHintsLeft | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
			BcapEvNumber = new TGNumberEntry(BcapEvFrame, (Double_t) 10000000,10,-1, TGNumberFormat::kNESInteger, TGNumberFormat::kNEAPositive, TGNumberFormat::kNELLimitMinMax, 1, 2147483646);
			BcapEvFrame->AddFrame(BcapEvNumber, new TGLayoutHints(kLHintsLeft | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
			BcapEvFrame->AddFrame(new TGLabel(BcapEvFrame,"beam ions"), new TGLayoutHints(kLHintsLeft | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
			
			TGHorizontalFrame *BcapTimeFrame = new TGHorizontalFrame(BcapVFrame);
			BcapVFrame->AddFrame(BcapTimeFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop,0,0,0,0));
			BcapTimeCheck = new TGCheckButton(BcapTimeFrame,"At most");
			BcapTimeCheck->SetToolTipText("Also end the run after this much wall-clock time (/StopSim/run/maxTime),\neven if the reaction target is not reached. The events in progress are\nfinished and the output is written as usual.");
			BcapTimeCheck->Connect("Clicked()","StopSim",this,"ToggleCaps()");
			BcapTimeFrame->AddFrame(BcapTimeCheck, new TGLayoutHints(kLHintsLeft | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
			BcapTimeNumber = new TGNumberEntryField(BcapTimeFrame, -1, 60, TGNumberFormat::kNESReal, TGNumberFormat::kNEAPositive);
			BcapTimeNumber->Resize(UIS(60),BcapTimeNumber->GetDefaultHeight());
			BcapTimeFrame->AddFrame(BcapTimeNumber, new TGLayoutHints(kLHintsLeft | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
			BcapTimeUnit = new TGComboBox(BcapTimeFrame,-1,kHorizontalFrame | kSunkenFrame | kDoubleBorder | kOwnBackground);
			BcapTimeUnit->AddEntry("s",0);
			BcapTimeUnit->AddEntry("min",1);
			BcapTimeUnit->AddEntry("h",2);
			BcapTimeUnit->Resize(UIS(50),UIS(22));
			BcapTimeUnit->Select(1, kFALSE);
			BcapTimeFrame->AddFrame(BcapTimeUnit, new TGLayoutHints(kLHintsLeft | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
			BcapTimeFrame->AddFrame(new TGLabel(BcapTimeFrame,"of run time"), new TGLayoutHints(kLHintsLeft | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
		
		// widgets of the optional rows (shown/hidden by ToggleGauss/ToggleBSize)

	BEnGaussHFrame->AddFrame(BEnSigmaLabel, new TGLayoutHints(kLHintsLeft | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
	BEnGaussHFrame->AddFrame(BEnSigmaNumber, new TGLayoutHints(kLHintsLeft | kLHintsCenterY,UIS(15),UIS(2),UIS(2),UIS(2)));
	BEnGaussHFrame->AddFrame(BEnSigmaUnit, new TGLayoutHints(kLHintsLeft | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));

		
/// Physics Setup
	pSetupFrame = TabFrame->AddTab("Physics");
	pSetupFrame->SetLayoutManager(new TGVerticalLayout(pSetupFrame));
		
		// vertical frame
		TGVerticalFrame *pMyListVFrame = new TGVerticalFrame(pSetupFrame,UIS(139),UIS(42),kVerticalFrame);
		pSetupFrame->AddFrame(pMyListVFrame, new TGLayoutHints(kLHintsTop | kLHintsExpandX,UIS(2),UIS(2),UIS(2),UIS(2)));
		
		// "fGroupFrame793" group frame
		TGGroupFrame *pExcGFrame = new TGGroupFrame(pMyListVFrame,"Excitation Reaction");
		pMyListVFrame->AddFrame(pExcGFrame, new TGLayoutHints(kLHintsTop | kLHintsExpandX | kLHintsFillX,UIS(5),UIS(5),UIS(20),UIS(2)));
		pExcGFrame->SetLayoutManager(new TGVerticalLayout(pExcGFrame));
		
			pUseCLX = new TGCheckButton(pExcGFrame,"Use Coulomb Excitation");
			pUseCLX->SetTextJustify(36);
			pUseCLX->SetMargins(0,0,0,0);
			pUseCLX->SetWrapLength(-1);
			pUseCLX->SetState(kButtonUp);
			pUseCLX->Connect("Clicked()","StopSim",this,"ToggleCLX()");
			pExcGFrame->AddFrame(pUseCLX, new TGLayoutHints(kLHintsLeft | kLHintsCenterY,UIS(30),UIS(2),0,0));
			
			pUseTransfer = new TGCheckButton(pExcGFrame,"Use Transfer Reaction");
			pUseTransfer->SetTextJustify(36);
			pUseTransfer->SetMargins(0,0,0,0);
			pUseTransfer->SetWrapLength(-1);
			pUseTransfer->SetState(kButtonUp);
			pUseTransfer->Connect("Clicked()","StopSim",this,"ToggleTransfer()");
			pExcGFrame->AddFrame(pUseTransfer, new TGLayoutHints(kLHintsLeft | kLHintsCenterY,UIS(30),UIS(2),UIS(10),0));
					
		//place the options in a scrollable VFrame
		PhysOpt_Can = new TGCanvas(pSetupFrame, UIS(100), UIS(100), kFixedSize);
		pSetupFrame->AddFrame(PhysOpt_Can, new TGLayoutHints(kLHintsExpandY | kLHintsExpandX));
		
		PhysOptVFrame  = new TGVerticalFrame(PhysOpt_Can->GetViewPort(),kVerticalFrame);
		PhysOpt_Can->SetContainer(PhysOptVFrame);
			
		// vertical frame
		pCLXVFrame = new TGVerticalFrame(PhysOptVFrame,UIS(59),UIS(20),kVerticalFrame);
		PhysOptVFrame->AddFrame(pCLXVFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(18),UIS(10),0,UIS(10)));
			
			pCLXLabel = new TGLabel(pCLXVFrame,"Coulomb Excitation Settings:");
			pCLXLabel->SetTextFont(fClient->GetFont(UIFont("-*-helvetica-bold-*-*-*-14-*-*-*-*-*-*-*"))->GetFontStruct());
			pCLXVFrame->AddFrame(pCLXLabel, new TGLayoutHints(kLHintsLeft | kLHintsTop,0,0,0,0));
			pCLXLabel->SetTextJustify(36);
			pCLXLabel->SetMargins(0,0,0,0);
			pCLXLabel->SetWrapLength(-1);
					
			// vertical frame
			TGLabel *pCLXexcLabel = new TGLabel(pCLXVFrame,"Beam or Target - excitation will be chosen\naccording to the setting in 'Output'");
			pCLXexcLabel->SetTextFont(fClient->GetFont(UIFont("-*-*-bold-*-*-*-*-*-*-*-*-*-*-*"))->GetFontStruct());
			pCLXVFrame->AddFrame(pCLXexcLabel, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,0,0,UIS(2),UIS(2)));
				
			TGHorizontalFrame *pCLXBinningHFrame = new TGHorizontalFrame(pCLXVFrame,UIS(76),UIS(46),kHorizontalFrame);
			pCLXVFrame->AddFrame(pCLXBinningHFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop,0,0,UIS(5),UIS(2)));
			
				TGLabel *pCLXBinningLabel = new TGLabel(pCLXBinningHFrame,"Cross Section Energy Binning:");
				pCLXBinningHFrame->AddFrame(pCLXBinningLabel, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
				
				pCLXBinningNumber= new TGNumberEntryField(pCLXBinningHFrame, -1, 25, TGNumberFormat::kNESReal,TGNumberFormat::kNEANonNegative);
				pCLXBinningNumber->Resize(UIS(50),DefMatDensEntry->GetDefaultHeight());
				pCLXBinningHFrame->AddFrame(pCLXBinningNumber, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
							
				TGLabel *pCLXBinningUnitLabel = new TGLabel(pCLXBinningHFrame,"MeV");
				pCLXBinningHFrame->AddFrame(pCLXBinningUnitLabel, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
								
			// ground state
			TGHorizontalFrame *pCLXgsHFrame = new TGHorizontalFrame(pCLXVFrame,UIS(277),UIS(26),kHorizontalFrame);
			pCLXVFrame->AddFrame(pCLXgsHFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop,0,0,UIS(5),UIS(2)));
				
				TGLabel *pCLXgsJLabel = new TGLabel(pCLXgsHFrame,"Ground State:   Spin");
				pCLXgsJLabel->SetTextJustify(36);
				pCLXgsJLabel->SetMargins(0,0,0,0);
				pCLXgsJLabel->SetWrapLength(-1);
				pCLXgsHFrame->AddFrame(pCLXgsJLabel, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
				
				pCLXgsJNumber = new TGNumberEntry(pCLXgsHFrame, 0,6,-1, TGNumberFormat::kNESInteger, TGNumberFormat::kNEANonNegative);
				pCLXgsJNumber->Resize(UIS(40),UIS(26));
				pCLXgsHFrame->AddFrame(pCLXgsJNumber, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
				
				TGLabel *pCLXgsPLabel = new TGLabel(pCLXgsHFrame,"Parity");
				pCLXgsHFrame->AddFrame(pCLXgsPLabel, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(10),UIS(2),UIS(2),UIS(2)));
				
				pCLXgsPNumber = new TGComboBox(pCLXgsHFrame,-1,kHorizontalFrame | kSunkenFrame | kDoubleBorder | kOwnBackground);
				pCLXgsHFrame->AddFrame(pCLXgsPNumber, new TGLayoutHints(kLHintsLeft | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
				pCLXgsPNumber->AddEntry("+ ",1);
				pCLXgsPNumber->AddEntry("- ",0);
				pCLXgsPNumber->Select(1);
				pCLXgsPNumber->Resize(UIS(40),UIS(22));
				
			// excited state
			TGHorizontalFrame *pCLXexHFrame = new TGHorizontalFrame(pCLXVFrame,UIS(277),UIS(26),kHorizontalFrame);
			pCLXVFrame->AddFrame(pCLXexHFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop,0,0,UIS(5),UIS(2)));
				
				TGLabel *pCLXexJLabel = new TGLabel(pCLXexHFrame,"Excited State:   Spin");
				pCLXexHFrame->AddFrame(pCLXexJLabel, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
				
				pCLXexJNumber = new TGNumberEntry(pCLXexHFrame, 2,6,-1, TGNumberFormat::kNESInteger, TGNumberFormat::kNEANonNegative);
				pCLXexJNumber->Resize(UIS(40),UIS(26));
				pCLXexHFrame->AddFrame(pCLXexJNumber, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
				
				TGLabel *pCLXexPLabel = new TGLabel(pCLXexHFrame,"Parity");
				pCLXexHFrame->AddFrame(pCLXexPLabel, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(10),UIS(2),UIS(2),UIS(2)));
				
				pCLXexPNumber = new TGComboBox(pCLXexHFrame,-1,kHorizontalFrame | kSunkenFrame | kDoubleBorder | kOwnBackground);
				pCLXexHFrame->AddFrame(pCLXexPNumber, new TGLayoutHints(kLHintsLeft | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
				pCLXexPNumber->AddEntry("+ ",1);
				pCLXexPNumber->AddEntry("- ",0);
				pCLXexPNumber->Select(1);
				pCLXexPNumber->Resize(UIS(40),UIS(22));	
				
				TGLabel *pCLXexELabel = new TGLabel(pCLXexHFrame,"Energy");
				pCLXexHFrame->AddFrame(pCLXexELabel, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
				
				pCLXexENumber= new TGNumberEntryField(pCLXexHFrame, -1, 1000.0, TGNumberFormat::kNESReal,TGNumberFormat::kNEAPositive);
				pCLXexENumber->Resize(UIS(50),pCLXexENumber->GetDefaultHeight());
				pCLXexHFrame->AddFrame(pCLXexENumber, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
				
				TGLabel *pCLXexEUnitLabel = new TGLabel(pCLXexHFrame,"keV");
				pCLXexHFrame->AddFrame(pCLXexEUnitLabel, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
				
			// horizontal frame
			TGHorizontalFrame *pCLXtransHFrame = new TGHorizontalFrame(pCLXVFrame,UIS(334),UIS(26),kHorizontalFrame);
			pCLXVFrame->AddFrame(pCLXtransHFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop,0,0,UIS(5),UIS(2)));
				
				TGLabel *pCLXtransLLabel = new TGLabel(pCLXtransHFrame,"Transition Multipole Order (L)");
				pCLXtransHFrame->AddFrame(pCLXtransLLabel, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
				
				pCLXtransLNumber = new TGNumberEntry(pCLXtransHFrame, 2,9,-1, TGNumberFormat::kNESInteger, TGNumberFormat::kNEANonNegative);
				pCLXtransLNumber->Resize(UIS(40),UIS(26));
				pCLXtransHFrame->AddFrame(pCLXtransLNumber, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
				
			// horizontal frame
			TGHorizontalFrame *pCLXtransMEHFrame = new TGHorizontalFrame(pCLXVFrame,UIS(334),UIS(26),kHorizontalFrame);
			pCLXVFrame->AddFrame(pCLXtransMEHFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop,0,0,UIS(5),UIS(2)));
				TGLabel *pCLXtransM12Label = new TGLabel(pCLXtransMEHFrame,"red. Matrix Elements (efm^2):  Transition");
				pCLXtransMEHFrame->AddFrame(pCLXtransM12Label, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
				
				pCLXtransM12Number= new TGNumberEntryField(pCLXtransMEHFrame, -1, 10.0, TGNumberFormat::kNESReal,TGNumberFormat::kNEAPositive);
				pCLXtransM12Number->Resize(UIS(40),DefMatDensEntry->GetDefaultHeight());
				pCLXtransMEHFrame->AddFrame(pCLXtransM12Number, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
				
				TGLabel *pCLXtransM22Label = new TGLabel(pCLXtransMEHFrame,"Diagonal");
				pCLXtransMEHFrame->AddFrame(pCLXtransM22Label, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(8),UIS(2),UIS(2),UIS(2)));
				
				pCLXtransM22Number= new TGNumberEntryField(pCLXtransMEHFrame, -1, 0.0, TGNumberFormat::kNESReal,TGNumberFormat::kNEAPositive);
				pCLXtransM22Number->Resize(UIS(40),DefMatDensEntry->GetDefaultHeight());
				pCLXtransMEHFrame->AddFrame(pCLXtransM22Number, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));

			// horizontal frame
			TGHorizontalFrame *pCLXenhanceHFrame = new TGHorizontalFrame(pCLXVFrame,UIS(142),UIS(26),kHorizontalFrame);
			pCLXVFrame->AddFrame(pCLXenhanceHFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop,0,0,UIS(2),UIS(2)));
				
				TGLabel *pCLXenhanceLabel = new TGLabel(pCLXenhanceHFrame,"Cross Section Enhancement Factor");
				pCLXenhanceHFrame->AddFrame(pCLXenhanceLabel, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
				
				pCLXenhanceNumber= new TGNumberEntryField(pCLXenhanceHFrame, -1, 1.0, TGNumberFormat::kNESReal,TGNumberFormat::kNEAPositive);
				pCLXenhanceNumber->Resize(UIS(40),pCLXenhanceNumber->GetDefaultHeight());
				pCLXenhanceHFrame->AddFrame(pCLXenhanceNumber, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
				
			// horizontal frame
			TGHorizontalFrame *pCLXmaxEnergyClxHFrame = new TGHorizontalFrame(pCLXVFrame,UIS(142),UIS(26),kHorizontalFrame);
			pCLXVFrame->AddFrame(pCLXmaxEnergyClxHFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop,0,0,UIS(2),UIS(2)));
				
				TGLabel *pCLXmaxEnergyClxLabel = new TGLabel(pCLXmaxEnergyClxHFrame,"Max. energy for CLX:     ");
				pCLXmaxEnergyClxHFrame->AddFrame(pCLXmaxEnergyClxLabel, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
				
				pCLXmaxEnergyClxNumber= new TGNumberEntryField(pCLXmaxEnergyClxHFrame, -1, 35, TGNumberFormat::kNESReal,TGNumberFormat::kNEAPositive);
				pCLXmaxEnergyClxNumber->Resize(UIS(40),pCLXmaxEnergyClxNumber->GetDefaultHeight());
				pCLXmaxEnergyClxHFrame->AddFrame(pCLXmaxEnergyClxNumber, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
				
				ClxEnUnit = new TGComboBox(pCLXmaxEnergyClxHFrame,-1,kHorizontalFrame | kSunkenFrame | kDoubleBorder | kOwnBackground);
				pCLXmaxEnergyClxHFrame->AddFrame(ClxEnUnit, new TGLayoutHints(kLHintsLeft | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
				ClxEnUnit->AddEntry("MeV",0);
				ClxEnUnit->AddEntry("MeV/u",1);
				ClxEnUnit->Resize(UIS(65),UIS(22));
				ClxEnUnit->Select(1);
				
			// horizontal frame
			TGHorizontalFrame *pCLXminEnergyDweikoHFrame = new TGHorizontalFrame(pCLXVFrame,UIS(142),UIS(26),kHorizontalFrame);
			pCLXVFrame->AddFrame(pCLXminEnergyDweikoHFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop,0,0,UIS(2),UIS(2)));
				
				TGLabel *pCLXminEnergyDweikoLabel = new TGLabel(pCLXminEnergyDweikoHFrame,"Min. energy for DWEIKO:");
				pCLXminEnergyDweikoHFrame->AddFrame(pCLXminEnergyDweikoLabel, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
				
				pCLXminEnergyDweikoNumber= new TGNumberEntryField(pCLXminEnergyDweikoHFrame, -1, 25.0, TGNumberFormat::kNESReal,TGNumberFormat::kNEAPositive);
				pCLXminEnergyDweikoNumber->Resize(UIS(40),pCLXminEnergyDweikoNumber->GetDefaultHeight());
				pCLXminEnergyDweikoHFrame->AddFrame(pCLXminEnergyDweikoNumber, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
				
				DweikoEnUnit = new TGComboBox(pCLXminEnergyDweikoHFrame,-1,kHorizontalFrame | kSunkenFrame | kDoubleBorder | kOwnBackground);
				pCLXminEnergyDweikoHFrame->AddFrame(DweikoEnUnit, new TGLayoutHints(kLHintsLeft | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
				DweikoEnUnit->AddEntry("MeV",0);
				DweikoEnUnit->AddEntry("MeV/u",1);
				DweikoEnUnit->Resize(UIS(65),UIS(22));
				DweikoEnUnit->Select(1);
 				
				
 			TGHorizontalFrame *oSafeCoulexClxFrame = new TGHorizontalFrame(pCLXVFrame,UIS(142),UIS(26),kHorizontalFrame);
			pCLXVFrame->AddFrame(oSafeCoulexClxFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop,0,0,UIS(2),UIS(2)));	
				
				oSafeCoulexClx = new TGCheckButton(oSafeCoulexClxFrame,"Use safe coulex condition with CLX. (Limit scattering angle)");
				oSafeCoulexClx->SetTextJustify(36);
				oSafeCoulexClx->SetMargins(0,0,0,0);
				oSafeCoulexClx->SetWrapLength(-1);
				oSafeCoulexClxFrame->AddFrame(oSafeCoulexClx, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(5),UIS(2)));
				
				
				
			TGHorizontalFrame *oSafeCoulexDweikoFrame = new TGHorizontalFrame(pCLXVFrame,UIS(142),UIS(26),kHorizontalFrame);
			pCLXVFrame->AddFrame(oSafeCoulexDweikoFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop,0,0,UIS(2),UIS(2)));	
				
				oSafeCoulexDweiko = new TGCheckButton(oSafeCoulexDweikoFrame,"Use safe coulex condition with DWEIKO. (Limit scattering angle)");
				oSafeCoulexDweiko->SetTextJustify(36);
				oSafeCoulexDweiko->SetMargins(0,0,0,0);
				oSafeCoulexDweiko->SetWrapLength(-1);
				oSafeCoulexDweikoFrame->AddFrame(oSafeCoulexDweiko, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(5),UIS(2)));
				
				
				
			// horizontal frame
			TGHorizontalFrame *pCLXmaxThetaCOMHFrame = new TGHorizontalFrame(pCLXVFrame,UIS(142),UIS(26),kHorizontalFrame);
			pCLXVFrame->AddFrame(pCLXmaxThetaCOMHFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop,0,0,UIS(2),UIS(2)));
				
				TGLabel *pCLXmaxThetaCOMLabel = new TGLabel(pCLXmaxThetaCOMHFrame,"Max. scattering angle used by DWEIKO (deg and COM):");
				pCLXmaxThetaCOMHFrame->AddFrame(pCLXmaxThetaCOMLabel, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
				
				pCLXmaxThetaCOMNumber= new TGNumberEntryField(pCLXmaxThetaCOMHFrame, -1, 20.0, TGNumberFormat::kNESReal,TGNumberFormat::kNEAPositive);
				pCLXmaxThetaCOMNumber->Resize(UIS(40),pCLXmaxThetaCOMNumber->GetDefaultHeight());
				pCLXmaxThetaCOMHFrame->AddFrame(pCLXmaxThetaCOMNumber, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
			
			// horizontal frame
			TGHorizontalFrame *pCLXangleBinningHFrame = new TGHorizontalFrame(pCLXVFrame,UIS(142),UIS(26),kHorizontalFrame);
			pCLXVFrame->AddFrame(pCLXangleBinningHFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop,0,0,UIS(2),UIS(2)));
				
				TGLabel *pCLXangleBinningLabel = new TGLabel(pCLXangleBinningHFrame,"Angle binning (step size of simulations):\nOnly 210 bins are possible for DWEIKO");
				pCLXangleBinningHFrame->AddFrame(pCLXangleBinningLabel, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
				
				pCLXangleBinningNumber= new TGNumberEntryField(pCLXangleBinningHFrame, -1, 1.0, TGNumberFormat::kNESReal,TGNumberFormat::kNEAPositive);
				pCLXangleBinningNumber->Resize(UIS(40),pCLXangleBinningNumber->GetDefaultHeight());
				pCLXangleBinningHFrame->AddFrame(pCLXangleBinningNumber, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
				
				
				// vertical frame
		pTransferVFrame = new TGVerticalFrame(PhysOptVFrame,UIS(59),UIS(20),kVerticalFrame);
		PhysOptVFrame->AddFrame(pTransferVFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(20),UIS(2),UIS(10),UIS(2)));
			
			pTransferLabel = new TGLabel(pTransferVFrame,"Transfer Reaction Settings:");
			pTransferLabel->SetTextFont(fClient->GetFont(UIFont("-*-helvetica-bold-*-*-*-14-*-*-*-*-*-*-*"))->GetFontStruct());
			pTransferVFrame->AddFrame(pTransferLabel, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),0,UIS(2)));
			pTransferLabel->SetTextJustify(36);
			pTransferLabel->SetMargins(0,0,0,0);
			pTransferLabel->SetWrapLength(-1);
			
			TGLabel *pTransferExcLabel = new TGLabel(pTransferVFrame,"Beam or Target - excitation will be chosen\naccording to the setting in 'Output'");
			pTransferExcLabel->SetTextFont(fClient->GetFont(UIFont("-*-*-bold-*-*-*-*-*-*-*-*-*-*-*"))->GetFontStruct());
			pTransferVFrame->AddFrame(pTransferExcLabel, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
			
			TGLabel *TransferXSecFileLabel = new TGLabel(pTransferVFrame,"File containing the Cross Section table:");
			pTransferVFrame->AddFrame(TransferXSecFileLabel, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
			    
			// vertical frame
			TGHorizontalFrame *pTransferXSecHFrame = new TGHorizontalFrame(pTransferVFrame,UIS(76),UIS(46),kHorizontalFrame);
			pTransferVFrame->AddFrame(pTransferXSecHFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
			
				
				TransferXSecFileName = new TGTextEntry(pTransferXSecHFrame, new TGTextBuffer(15),-1);
				TransferXSecFileName->SetMaxLength(4096);
				TransferXSecFileName->SetAlignment(kTextLeft);
				TransferXSecFileName->SetText("");
				TransferXSecFileName->Resize(UIS(300),TransferXSecFileName->GetDefaultHeight());
				pTransferXSecHFrame->AddFrame(TransferXSecFileName, new TGLayoutHints(kLHintsExpandX | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
				
				TGTextButton *TransferXSecFileButton = new TGTextButton(pTransferXSecHFrame,"Set..");
				TransferXSecFileButton->Resize(UIS(90),UIS(22));
				TransferXSecFileButton->Connect("Clicked()","StopSim",this,"SetTransferXSecFile()");			
				pTransferXSecHFrame->AddFrame(TransferXSecFileButton, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
				
				TGTextButton *TransferXSecInfoButton = new TGTextButton(pTransferXSecHFrame,"?");
				TransferXSecInfoButton->Resize(UIS(20),UIS(22));
				TransferXSecInfoButton->Connect("Clicked()","StopSim",this,"TransferXSecInfo()");			
				pTransferXSecHFrame->AddFrame(TransferXSecInfoButton, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
				
			// excited state
			TGHorizontalFrame *pTransferexHFrame = new TGHorizontalFrame(pTransferVFrame,UIS(277),UIS(26),kHorizontalFrame);
			pTransferVFrame->AddFrame(pTransferexHFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(10),UIS(2)));
				
				TGLabel *pTransferexELabel = new TGLabel(pTransferexHFrame,"Excited State Energy");
				pTransferexHFrame->AddFrame(pTransferexELabel, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
				
				pTransferexENumber= new TGNumberEntryField(pTransferexHFrame, -1, 1000.0, TGNumberFormat::kNESReal,TGNumberFormat::kNEAPositive);
				pTransferexENumber->Resize(UIS(50),pTransferexENumber->GetDefaultHeight());
				pTransferexHFrame->AddFrame(pTransferexENumber, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
				
				TGLabel *pTransferexEUnitLabel = new TGLabel(pTransferexHFrame,"keV");
				pTransferexHFrame->AddFrame(pTransferexEUnitLabel, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
			
			//reaction partner definitions
			
			TGLabel *pTransfer_reaction_label = new TGLabel(pTransferVFrame,"Reaction partner definition for Reaction A(B,C)D");
			pTransfer_reaction_label->SetTextFont(fClient->GetFont(UIFont("-*-helvetica-bold-*-*-*-12-*-*-*-*-*-*-*"))->GetFontStruct());
			pTransferVFrame->AddFrame(pTransfer_reaction_label, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(10),UIS(2)));
			
			TGLabel *pTransfer_reaction_label2 = new TGLabel(pTransferVFrame,"(B=Beam, A=Target Ion, C=target-like recoil, D=beam-like recoil)");
			pTransfer_reaction_label2->SetTextFont(fClient->GetFont(UIFont("-*-helvetica-bold-*-*-*-10-*-*-*-*-*-*-*"))->GetFontStruct());
			pTransferVFrame->AddFrame(pTransfer_reaction_label2, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
			
			// target nucleus
			TGHorizontalFrame *pTransferT_HFrame = new TGHorizontalFrame(pTransferVFrame,UIS(334),UIS(26),kHorizontalFrame);
			pTransferVFrame->AddFrame(pTransferT_HFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(5),UIS(2)));
				
				TGLabel *pTransferT_Z_head_label = new TGLabel(pTransferT_HFrame,"Target Ion ('A'): ");
				pTransferT_HFrame->AddFrame(pTransferT_Z_head_label, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(47),UIS(2),UIS(2)));
				
				TGLabel *pTransferT_Z_label = new TGLabel(pTransferT_HFrame,"Z=");
				pTransferT_Z_label->SetTextJustify(36);
				pTransferT_Z_label->SetMargins(0,0,0,0);
				pTransferT_Z_label->SetWrapLength(-1);
				pTransferT_HFrame->AddFrame(pTransferT_Z_label, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),0,UIS(2),UIS(2)));
				
				pTransferT_Z_number = new TGNumberEntry(pTransferT_HFrame, (Double_t) 1,5,-1, TGNumberFormat::kNESInteger, TGNumberFormat::kNEAPositive);
				pTransferT_HFrame->AddFrame(pTransferT_Z_number, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
				
				TGLabel *pTransferT_A_label = new TGLabel(pTransferT_HFrame,"A=");
				pTransferT_A_label->SetTextJustify(36);
				pTransferT_A_label->SetMargins(0,0,0,0);
				pTransferT_A_label->SetWrapLength(-1);
				pTransferT_HFrame->AddFrame(pTransferT_A_label, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),0,UIS(2),UIS(2)));
				
				pTransferT_A_number = new TGNumberEntry(pTransferT_HFrame, (Double_t) 1,5,-1, TGNumberFormat::kNESInteger, TGNumberFormat::kNEAPositive);
				pTransferT_HFrame->AddFrame(pTransferT_A_number, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
				
			// target-like recoil
			TGHorizontalFrame *pTransferTrecoil_HFrame = new TGHorizontalFrame(pTransferVFrame,UIS(334),UIS(26),kHorizontalFrame);
			pTransferVFrame->AddFrame(pTransferTrecoil_HFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(5),UIS(2)));
				
				TGLabel *pTransferTrecoil_Z_head_label = new TGLabel(pTransferTrecoil_HFrame,"Target-like Recoil ('C'): ");
				pTransferTrecoil_HFrame->AddFrame(pTransferTrecoil_Z_head_label, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
				
				TGLabel *pTransferTrecoil_Z_label = new TGLabel(pTransferTrecoil_HFrame,"Z=");
				pTransferTrecoil_Z_label->SetTextJustify(36);
				pTransferTrecoil_Z_label->SetMargins(0,0,0,0);
				pTransferTrecoil_Z_label->SetWrapLength(-1);
				pTransferTrecoil_HFrame->AddFrame(pTransferTrecoil_Z_label, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),0,UIS(2),UIS(2)));
				
				pTransferTrecoil_Z_number = new TGNumberEntry(pTransferTrecoil_HFrame, (Double_t) 1,5,-1, TGNumberFormat::kNESInteger, TGNumberFormat::kNEAPositive);
				pTransferTrecoil_HFrame->AddFrame(pTransferTrecoil_Z_number, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
				
				TGLabel *pTransferTrecoil_A_label = new TGLabel(pTransferTrecoil_HFrame,"A=");
				pTransferTrecoil_A_label->SetTextJustify(36);
				pTransferTrecoil_A_label->SetMargins(0,0,0,0);
				pTransferTrecoil_A_label->SetWrapLength(-1);
				pTransferTrecoil_HFrame->AddFrame(pTransferTrecoil_A_label, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),0,UIS(2),UIS(2)));
				
				pTransferTrecoil_A_number = new TGNumberEntry(pTransferTrecoil_HFrame, (Double_t) 1,5,-1, TGNumberFormat::kNESInteger, TGNumberFormat::kNEAPositive);
				pTransferTrecoil_HFrame->AddFrame(pTransferTrecoil_A_number, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
				
			// horizontal frame
			TGHorizontalFrame *pTransferEnhanceHFrame = new TGHorizontalFrame(pTransferVFrame,UIS(142),UIS(26),kHorizontalFrame);
			pTransferVFrame->AddFrame(pTransferEnhanceHFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(10),UIS(2)));
				
				TGLabel *pTransferEnhanceLabel = new TGLabel(pTransferEnhanceHFrame,"Cross Section Enhancement Factor");
				pTransferEnhanceHFrame->AddFrame(pTransferEnhanceLabel, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
				
				pTransferEnhanceNumber= new TGNumberEntryField(pTransferEnhanceHFrame, -1, 1.0, TGNumberFormat::kNESReal,TGNumberFormat::kNEAPositive);
				pTransferEnhanceNumber->Resize(UIS(40),pTransferEnhanceNumber->GetDefaultHeight());
				pTransferEnhanceHFrame->AddFrame(pTransferEnhanceNumber, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
			
			// whose CM angle the table gives (/StopSim/Transfer/tableAngle)
			TGHorizontalFrame *pTransferTableAngleHFrame = new TGHorizontalFrame(pTransferVFrame,UIS(142),UIS(26),kHorizontalFrame);
			pTransferVFrame->AddFrame(pTransferTableAngleHFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(4),UIS(2)));
				TGLabel *pTransferTableAngleLabel = new TGLabel(pTransferTableAngleHFrame,"Table angle is the CM angle of the:");
				pTransferTableAngleHFrame->AddFrame(pTransferTableAngleLabel, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
				pTransferTableAngleCombo = new TGComboBox(pTransferTableAngleHFrame,-1,kHorizontalFrame | kSunkenFrame | kDoubleBorder | kOwnBackground);
				pTransferTableAngleCombo->AddEntry("ejectile (beam-like)",0);
				pTransferTableAngleCombo->AddEntry("recoil (target-like)",1);
				pTransferTableAngleCombo->Resize(UIS(170),UIS(22));
				pTransferTableAngleCombo->Select(0);
				pTransferTableAngleHFrame->AddFrame(pTransferTableAngleCombo, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));

			// cross-section above the table's last angle (/StopSim/Transfer/aboveMaxAngle)
			TGHorizontalFrame *pTransferAboveMaxHFrame = new TGHorizontalFrame(pTransferVFrame,UIS(142),UIS(26),kHorizontalFrame);
			pTransferVFrame->AddFrame(pTransferAboveMaxHFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(4),UIS(2)));
				TGLabel *pTransferAboveMaxLabel = new TGLabel(pTransferAboveMaxHFrame,"Above the table's last angle:");
				pTransferAboveMaxHFrame->AddFrame(pTransferAboveMaxLabel, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
				pTransferAboveMaxCombo = new TGComboBox(pTransferAboveMaxHFrame,-1,kHorizontalFrame | kSunkenFrame | kDoubleBorder | kOwnBackground);
				pTransferAboveMaxCombo->AddEntry("not set",0);
				pTransferAboveMaxCombo->AddEntry("cross-section 0",1);
				pTransferAboveMaxCombo->AddEntry("last value",2);
				pTransferAboveMaxCombo->Resize(UIS(130),UIS(22));
				pTransferAboveMaxCombo->Select(0);
				pTransferAboveMaxHFrame->AddFrame(pTransferAboveMaxCombo, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
			
/// Stopping Powers: External and Scaling
	TGCompositeFrame *sSetupFrame;
	sSetupFrame = TabFrame->AddTab("Stopping-Powers");
	sSetupFrame->SetLayoutManager(new TGVerticalLayout(sSetupFrame));
		
		TGGroupFrame *StopExternalGFrame = new TGGroupFrame(sSetupFrame,"External stopping-powers");
		sSetupFrame->AddFrame(StopExternalGFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsExpandX,UIS(2),UIS(2),UIS(8),0));
		
			// vertical frame
			TGVerticalFrame *sExternalVFrame = new TGVerticalFrame(StopExternalGFrame,UIS(325),UIS(26),kVerticalFrame);
			StopExternalGFrame->AddFrame(sExternalVFrame, new TGLayoutHints(kLHintsCenterX | kLHintsExpandX | kLHintsFillX | kLHintsTop,UIS(-5),UIS(-5),0,0));
	
				// horizontal frame
				TGHorizontalFrame *sExternalHFrame = new TGHorizontalFrame(sExternalVFrame,UIS(142),UIS(26),kHorizontalFrame);
				sExternalVFrame->AddFrame(sExternalHFrame, new TGLayoutHints(kLHintsCenterX | kLHintsExpandX | kLHintsFillX | kLHintsTop,0,0,0,0));
					
					// vertical frame
					TGVerticalFrame *sExternalElVFrame = new TGVerticalFrame(sExternalHFrame,UIS(325),UIS(26),kVerticalFrame);
					sExternalHFrame->AddFrame(sExternalElVFrame, new TGLayoutHints(kLHintsCenterX | kLHintsExpandX | kLHintsFillX | kLHintsTop,0,0,0,0));
					
						TGTextButton *sReadElFileButton = new TGTextButton(sExternalElVFrame,"Read electronic dE/dx");
						sReadElFileButton->Connect("Clicked()", "StopSim", this, "ExtStopPower(=1)");	
						sReadElFileButton->Resize(UIS(63),UIS(22));
						sExternalElVFrame->AddFrame(sReadElFileButton, new TGLayoutHints(kLHintsCenterX | kLHintsExpandX | kLHintsFillX | kLHintsCenterY,0,0,UIS(6),UIS(5)));
						
						// horizontal frame
						TGHorizontalFrame *sExtElRemHFrame = new TGHorizontalFrame(sExternalElVFrame,UIS(142),UIS(26),kHorizontalFrame);
						sExternalElVFrame->AddFrame(sExtElRemHFrame, new TGLayoutHints(kLHintsCenterX | kLHintsExpandX | kLHintsFillX | kLHintsTop,0,0,0,0));
						
							// combo box
							extElCombo = new TGComboBox(sExtElRemHFrame,-1,kHorizontalFrame | kSunkenFrame | kDoubleBorder | kOwnBackground);				
							extElCombo->Resize(UIS(134),UIS(22));
							extElCombo->Select(-1);
// 							extElCombo->AddEntry("140Ba in Gadolinium", 0);
// 							extElCombo->AddEntry("120Sn in Aluminium", 1);
							sExtElRemHFrame->AddFrame(extElCombo, new TGLayoutHints(kLHintsLeft | kLHintsCenterY,UIS(1),0,0,0));
							
							TGTextButton *remExtElButton = new TGTextButton(sExtElRemHFrame,"Remove");
							remExtElButton->SetTextJustify(36);
							remExtElButton->SetMargins(0,0,0,0);
							remExtElButton->SetWrapLength(-1);
							remExtElButton->Resize(UIS(85),UIS(22));
							remExtElButton->Connect("Clicked()", "StopSim", this, "ExtStopPower(=-1)");     
							sExtElRemHFrame->AddFrame(remExtElButton, new TGLayoutHints(kLHintsRight | kLHintsCenterY,UIS(3),0,0,0));
						
						
						
					// vertical frame
					TGVerticalFrame *sExternalNucVFrame = new TGVerticalFrame(sExternalHFrame,UIS(325),UIS(26),kVerticalFrame);
					sExternalHFrame->AddFrame(sExternalNucVFrame, new TGLayoutHints(kLHintsCenterX | kLHintsExpandX | kLHintsFillX | kLHintsTop,UIS(5),0,0,0));
					
						TGTextButton *sReadNucFileButton = new TGTextButton(sExternalNucVFrame,"Read nuclear dE/dx");
						sReadNucFileButton->Connect("Clicked()", "StopSim", this, "ExtStopPower(=2)");	
						sReadNucFileButton->Resize(UIS(63),UIS(22));
						sExternalNucVFrame->AddFrame(sReadNucFileButton, new TGLayoutHints(kLHintsCenterX | kLHintsExpandX | kLHintsFillX | kLHintsCenterY,0,UIS(1),UIS(6),UIS(5)));
						
						// horizontal frame
						TGHorizontalFrame *sExtNucRemHFrame = new TGHorizontalFrame(sExternalNucVFrame,UIS(142),UIS(26),kHorizontalFrame);
						sExternalNucVFrame->AddFrame(sExtNucRemHFrame, new TGLayoutHints(kLHintsCenterX | kLHintsExpandX | kLHintsFillX | kLHintsTop,0,0,0,0));
						
							// combo box
							extNucCombo = new TGComboBox(sExtNucRemHFrame,-1,kHorizontalFrame | kSunkenFrame | kDoubleBorder | kOwnBackground);				
							extNucCombo->Resize(UIS(130),UIS(22));
							extNucCombo->Select(-1);/*
							extNucCombo->AddEntry("140Ba in Gadolinium", 0);
							extNucCombo->AddEntry("120Sn in Aluminium", 1);*/
							sExtNucRemHFrame->AddFrame(extNucCombo, new TGLayoutHints(kLHintsLeft | kLHintsCenterY,UIS(1),0,0,0));
							
							TGTextButton *remExtNucButton = new TGTextButton(sExtNucRemHFrame,"Remove");
							remExtNucButton->SetTextJustify(36);
							remExtNucButton->SetMargins(0,0,0,0);
							remExtNucButton->SetWrapLength(-1);
							remExtNucButton->Resize(UIS(85),UIS(22));
							remExtNucButton->Connect("Clicked()", "StopSim", this, "ExtStopPower(=-2)");     
							sExtNucRemHFrame->AddFrame(remExtNucButton, new TGLayoutHints(kLHintsRight | kLHintsCenterY,UIS(3),UIS(1),0,0));
							
					TGTextButton *extStoppingHelpButton = new TGTextButton(sExternalHFrame,"?");
					extStoppingHelpButton->Connect("Clicked()", "StopSim", this, "ShowHelpExtStopping()");	
					extStoppingHelpButton->Resize(UIS(63),UIS(22));
					sExternalHFrame->AddFrame(extStoppingHelpButton, new TGLayoutHints(kLHintsRight | kLHintsExpandY | kLHintsFillY | kLHintsCenterY,UIS(5),0,UIS(6),0));
						
					
			
			TGHorizontal3DLine *fHorizontal3DLine1460 = new TGHorizontal3DLine(sExternalVFrame);
			sExternalVFrame->AddFrame(fHorizontal3DLine1460, new TGLayoutHints(kLHintsExpandX | kLHintsTop,UIS(10),UIS(10),UIS(8),UIS(8)));
			
			// horizontal frame
			TGHorizontalFrame *sExtParseHFrame = new TGHorizontalFrame(sExternalVFrame,UIS(142),UIS(26),kHorizontalFrame);
			sExternalVFrame->AddFrame(sExtParseHFrame, new TGLayoutHints(kLHintsCenterX | kLHintsExpandX | kLHintsFillX | kLHintsTop,0,0,0,0));
		
				TGTextButton *ParseSrimButton = new TGTextButton(sExtParseHFrame,"Parse SRIM output");
				ParseSrimButton->Connect("Clicked()", "StopSim", this, "ParseSRIM()");	
				ParseSrimButton->Resize(UIS(63),UIS(22));
				sExtParseHFrame->AddFrame(ParseSrimButton, new TGLayoutHints(kLHintsCenterX | kLHintsExpandX | kLHintsFillX | kLHintsCenterY,0,0,0,UIS(2)));
		
				TGTextButton *ParseSrimHelpButton = new TGTextButton(sExtParseHFrame,"?");
				ParseSrimHelpButton->Connect("Clicked()", "StopSim", this, "ShowHelpParseSRIM()");	
				ParseSrimHelpButton->Resize(UIS(63),UIS(22));
				sExtParseHFrame->AddFrame(ParseSrimHelpButton, new TGLayoutHints(kLHintsRight | kLHintsCenterY,UIS(5),0,0,UIS(2)));
				
				
		TGGroupFrame *StopScalingGFrame = new TGGroupFrame(sSetupFrame,"Scaling");
		sSetupFrame->AddFrame(StopScalingGFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsExpandX,UIS(2),UIS(2),UIS(6),UIS(2)));
			
			TGVerticalFrame *stoppingVFrame = new TGVerticalFrame(StopScalingGFrame,UIS(325),UIS(26),kVerticalFrame);
			StopScalingGFrame->AddFrame(stoppingVFrame, new TGLayoutHints(kLHintsExpandX | kLHintsTop,UIS(-5),UIS(-5),0,0));
			
				//  Add Point (Electronic Stopping)
				TGHorizontalFrame *uPointElHFrame = new TGHorizontalFrame(stoppingVFrame,UIS(330),UIS(26),kHorizontalFrame);
				stoppingVFrame->AddFrame(uPointElHFrame, new TGLayoutHints(kLHintsCenterX | kLHintsTop,0,0,0,0));
				
					TGLabel *betaElLabel = new TGLabel(uPointElHFrame,"Electronic:  v/c");
					betaElLabel->SetTextJustify(36);
					betaElLabel->SetMargins(0,0,0,0);
					betaElLabel->SetWrapLength(-1);
					uPointElHFrame->AddFrame(betaElLabel, new TGLayoutHints(kLHintsCenterX | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
					
					betaElNumber = new TGNumberEntry(uPointElHFrame, (Double_t) 0,5,-1,
					      TGNumberFormat::kNESReal,
					      TGNumberFormat::kNEANonNegative,
					      TGNumberFormat::kNELLimitMinMax, 0,1);
					uPointElHFrame->AddFrame(betaElNumber, new TGLayoutHints(kLHintsCenterX | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
					
					TGLabel *dDEDXEllabel = new TGLabel(uPointElHFrame,"dE/dx in %");
					dDEDXEllabel->SetTextJustify(36);
					dDEDXEllabel->SetMargins(0,0,0,0);
					dDEDXEllabel->SetWrapLength(-1);
					uPointElHFrame->AddFrame(dDEDXEllabel, new TGLayoutHints(kLHintsCenterX | kLHintsCenterY,UIS(11),UIS(2),UIS(2),UIS(2)));
					
					dDEDXElnumber = new TGNumberEntry(uPointElHFrame, (Double_t) 100.,7,-1,
					      TGNumberFormat::kNESReal,
					      TGNumberFormat::kNEANonNegative);
					uPointElHFrame->AddFrame(dDEDXElnumber, new TGLayoutHints(kLHintsCenterX | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
					
					TGTextButton *AddPtElButton = new TGTextButton(uPointElHFrame,"Add Point");
					AddPtElButton->Connect("Clicked()", "StopSim", this, "AddErrPt(=1)");	
					AddPtElButton->Resize(UIS(63),UIS(22));
					uPointElHFrame->AddFrame(AddPtElButton, new TGLayoutHints(kLHintsCenterX | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
					
				//  Add Point (Nuclear Stopping)
				TGHorizontalFrame *uPointNucHFrame = new TGHorizontalFrame(stoppingVFrame,UIS(330),UIS(26),kHorizontalFrame);
				stoppingVFrame->AddFrame(uPointNucHFrame, new TGLayoutHints(kLHintsCenterX | kLHintsTop,0,0,0,0));
				
					TGLabel *betaNucLabel = new TGLabel(uPointNucHFrame,"Nuclear:     v/c");
					betaNucLabel->SetTextJustify(36);
					betaNucLabel->SetMargins(0,0,0,0);
					betaNucLabel->SetWrapLength(-1);
					uPointNucHFrame->AddFrame(betaNucLabel, new TGLayoutHints(kLHintsCenterX | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
					
					betaNucNumber = new TGNumberEntry(uPointNucHFrame, (Double_t) 0,5,-1,
					      TGNumberFormat::kNESReal,
					      TGNumberFormat::kNEANonNegative,
					      TGNumberFormat::kNELLimitMinMax, 0,1);
					uPointNucHFrame->AddFrame(betaNucNumber, new TGLayoutHints(kLHintsCenterX | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
					
					TGLabel *dDEDXNuclabel = new TGLabel(uPointNucHFrame,"dE/dx in %");
					dDEDXNuclabel->SetTextJustify(36);
					dDEDXNuclabel->SetMargins(0,0,0,0);
					dDEDXNuclabel->SetWrapLength(-1);
					uPointNucHFrame->AddFrame(dDEDXNuclabel, new TGLayoutHints(kLHintsCenterX | kLHintsCenterY,UIS(11),UIS(2),UIS(2),UIS(2)));
					
					dDEDXNucnumber = new TGNumberEntry(uPointNucHFrame, (Double_t) 100.,7,-1,
					      TGNumberFormat::kNESReal,
					      TGNumberFormat::kNEANonNegative);
					uPointNucHFrame->AddFrame(dDEDXNucnumber, new TGLayoutHints(kLHintsCenterX | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
					
					TGTextButton *AddPtNucButton = new TGTextButton(uPointNucHFrame,"Add Point");
					AddPtNucButton->Connect("Clicked()", "StopSim", this, "AddErrPt(=2)");     
					AddPtNucButton->Resize(UIS(63),UIS(22));
					uPointNucHFrame->AddFrame(AddPtNucButton, new TGLayoutHints(kLHintsCenterX | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));


				// embedded canvas
				TRootEmbeddedCanvas *stoppingEmbCanvas = new TRootEmbeddedCanvas(0,stoppingVFrame,UIS(420),UIS(180));
				stoppingVFrame->AddFrame(stoppingEmbCanvas, new TGLayoutHints(kLHintsCenterX | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
				stoppingCanvas = stoppingEmbCanvas->GetCanvas();
				stoppingCanvas->SetBorderMode(0);
				stoppingCanvas->cd();
				
				Double_t *x_El;
				Double_t *y_El;
				
				x_El = new Double_t[2];
				y_El = new Double_t[2];
				
				x_El[0]=0.;
				x_El[1]=1.;
				
				y_El[0]=100.;
				y_El[1]=100.;
				
				ErrorGraphEl = new TGraph(2,x_El,y_El);			
				stoppingCanvas->cd();
				ErrorGraphEl->SetMinimum(50.);
				ErrorGraphEl->SetMaximum(150.);
				ErrorGraphEl->SetLineColor(2);
				ErrorGraphEl->GetXaxis()->SetLimits(-0.05,1.05);
				ErrorGraphEl->Draw("AL*");
				ErrorGraphEl->SetTitle("Stopping-power scaling");
				ErrorGraphEl->GetHistogram()->SetXTitle("v/c");
				ErrorGraphEl->GetHistogram()->SetYTitle("dE/dx [%]");
				ErrorGraphEl->Draw("AL*");
				
				ErrorGraphNuc = new TGraph(2,x_El,y_El);    
				ErrorGraphNuc->SetMinimum(50.);
				ErrorGraphNuc->SetMaximum(150.);
				ErrorGraphNuc->SetLineColor(4);
				ErrorGraphNuc->GetXaxis()->SetLimits(-0.05,1.05);
				ErrorGraphNuc->Draw("L*");		     
	// 			->GetXaxis()->CenterTitle()
				stoppingCanvas->Modified();
				stoppingCanvas->Update();
				
				delete x_El;
				delete y_El;
				
				// horizontal frame
				TGHorizontalFrame *uRemPtElHFrame = new TGHorizontalFrame(stoppingVFrame,UIS(328),UIS(26),kHorizontalFrame);
				stoppingVFrame->AddFrame(uRemPtElHFrame, new TGLayoutHints(kLHintsCenterX | kLHintsTop,UIS(2),UIS(2),UIS(2),0));

					// combo box
					uPtElCombo = new TGComboBox(uRemPtElHFrame,-1,kHorizontalFrame | kSunkenFrame | kDoubleBorder | kOwnBackground);				
					uPtElCombo->Resize(UIS(232),UIS(22));
					uPtElCombo->Select(-1);
					uRemPtElHFrame->AddFrame(uPtElCombo, new TGLayoutHints(kLHintsCenterX | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
					
					TGTextButton *remPtElButton = new TGTextButton(uRemPtElHFrame," Remove Point (El)  ");
					remPtElButton->SetTextJustify(36);
					remPtElButton->SetMargins(0,0,0,0);
					remPtElButton->SetWrapLength(-1);
					remPtElButton->Resize(UIS(85),UIS(22));
					remPtElButton->Connect("Clicked()", "StopSim", this, "RemErrPt(=1)");	
					uRemPtElHFrame->AddFrame(remPtElButton, new TGLayoutHints(kLHintsCenterX | kLHintsCenterY,UIS(5),UIS(2),UIS(2),UIS(2)));
					
				// horizontal frame
				TGHorizontalFrame *uRemPtNucHFrame = new TGHorizontalFrame(stoppingVFrame,UIS(328),UIS(26),kHorizontalFrame);
				stoppingVFrame->AddFrame(uRemPtNucHFrame, new TGLayoutHints(kLHintsCenterX | kLHintsTop,UIS(2),UIS(2),0,UIS(2)));

					// combo box
					uPtNucCombo = new TGComboBox(uRemPtNucHFrame,-1,kHorizontalFrame | kSunkenFrame | kDoubleBorder | kOwnBackground);				
					uPtNucCombo->Resize(UIS(232),UIS(22));
					uPtNucCombo->Select(-1);
					uRemPtNucHFrame->AddFrame(uPtNucCombo, new TGLayoutHints(kLHintsCenterX | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
					
					TGTextButton *remPtNucButton = new TGTextButton(uRemPtNucHFrame,"Remove Point (Nuc)");
					remPtNucButton->SetTextJustify(36);
					remPtNucButton->SetMargins(0,0,0,0);
					remPtNucButton->SetWrapLength(-1);
					remPtNucButton->Resize(UIS(85),UIS(22));
					remPtNucButton->Connect("Clicked()", "StopSim", this, "RemErrPt(=2)");     
					uRemPtNucHFrame->AddFrame(remPtNucButton, new TGLayoutHints(kLHintsCenterX | kLHintsCenterY,UIS(5),UIS(2),UIS(2),UIS(2)));
					
				
/// Output Setup
	oSetupFrame = TabFrame->AddTab("Output");
	oSetupFrame->SetLayoutManager(new TGVerticalLayout(oSetupFrame));
		
		TGHorizontalFrame *oFileHFrame = new TGHorizontalFrame(oSetupFrame,UIS(325),UIS(26),kHorizontalFrame);
		oSetupFrame->AddFrame(oFileHFrame, new TGLayoutHints(kLHintsExpandX | kLHintsTop,UIS(5),UIS(5),UIS(20),UIS(2)));
		
			TGLabel *oFileLabel = new TGLabel(oFileHFrame,"Output File");
			oFileLabel->SetTextJustify(36);
			oFileLabel->SetMargins(0,0,0,0);
			oFileLabel->SetWrapLength(-1);
			oFileHFrame->AddFrame(oFileLabel, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
			
			oFileName = new TGTextEntry(oFileHFrame, new TGTextBuffer(15),-1);
			oFileName->SetMaxLength(4096);
			oFileName->SetAlignment(kTextLeft);
			oFileName->SetText("Stopmat.root");
			oFileName->Resize(UIS(300),oFileName->GetDefaultHeight());
			oFileHFrame->AddFrame(oFileName, new TGLayoutHints(kLHintsExpandX | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
			
			TGTextButton *oFileButton = new TGTextButton(oFileHFrame,"Set..");
			oFileButton->Resize(UIS(90),UIS(22));
			oFileButton->Connect("Clicked()","StopSim",this,"SetOutFile()");			
			oFileHFrame->AddFrame(oFileButton, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));

		

		// "fGroupFrame793" group frame
		TGGroupFrame *oTimeGFrame = new TGGroupFrame(oSetupFrame,"Stopping Matrix Settings");
		oSetupFrame->AddFrame(oTimeGFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsExpandX,UIS(5),UIS(5),UIS(20),UIS(2)));
			
			// horizontal frame
			TGHorizontalFrame *oTResHFrame = new TGHorizontalFrame(oTimeGFrame,UIS(210),UIS(26),kHorizontalFrame);
			oTimeGFrame->AddFrame(oTResHFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
			oTimeGFrame->SetLayoutManager(new TGVerticalLayout(oTimeGFrame));
			
				TGLabel *oTResLabel = new TGLabel(oTResHFrame,"Time Resolution");
				oTResLabel->SetTextJustify(36);
				oTResLabel->SetMargins(0,0,0,0);
				oTResLabel->SetWrapLength(-1);
				oTResHFrame->AddFrame(oTResLabel, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
				
				oTResNumber= new TGNumberEntryField(oTResHFrame, -1, 0.005, TGNumberFormat::kNESReal,TGNumberFormat::kNEAPositive);
				oTResNumber->Resize(UIS(50),oTResNumber->GetDefaultHeight());
				oTResHFrame->AddFrame(oTResNumber, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
			
				TGLabel *oTResUnit = new TGLabel(oTResHFrame,"ps");
				oTResUnit->SetTextJustify(36);
				oTResUnit->SetMargins(0,0,0,0);
				oTResUnit->SetWrapLength(-1);
				oTResHFrame->AddFrame(oTResUnit, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
				
		// "fGroupFrame855" group frame
		oEffGFrame = new TGGroupFrame(oSetupFrame,"Track Selection");
		oSetupFrame->AddFrame(oEffGFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsExpandX,UIS(5),UIS(5),UIS(10),UIS(2)));
		oEffGFrame->SetLayoutManager(new TGVerticalLayout(oEffGFrame));
					
			// track beam- or target like ion
			TGVButtonGroup *trackBGroup = new TGVButtonGroup(oEffGFrame);
			oEffGFrame->AddFrame(trackBGroup, new TGLayoutHints(kLHintsLeft | kLHintsTop,0,0,0,0));
			
				oUseProjectile = new TGRadioButton(trackBGroup,"Track beam-like ion");
				oUseProjectile->SetMargins(0,0,0,0);
				oUseProjectile->SetWrapLength(-1);
				oUseProjectile->SetState(kButtonDown);
				trackBGroup->AddFrame(oUseProjectile, new TGLayoutHints(kLHintsLeft,0,0,0,0));
				
				oUseTarget = new TGRadioButton(trackBGroup,"Track target-like ion");
				oUseTarget->SetMargins(0,0,0,0);
				oUseTarget->SetWrapLength(-1);
				trackBGroup->AddFrame(oUseTarget, new TGLayoutHints(kLHintsLeft,0,0,0,0));
			  
			oForceExc = new TGCheckButton(oEffGFrame,"Write out only Trajectories of excited Ions");
			oForceExc->SetTextJustify(36);
			oForceExc->SetMargins(0,0,0,0);
			oForceExc->SetWrapLength(-1);
			oEffGFrame->AddFrame(oForceExc, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(5),UIS(2)));

			// horizontal frame
			TGHorizontalFrame *oKillTrackHFrame = new TGHorizontalFrame(oEffGFrame,UIS(191),UIS(26),kHorizontalFrame);
			oEffGFrame->AddFrame(oKillTrackHFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(5),UIS(2)));
			
			TGLabel *oKillTrackLabel = new TGLabel(oKillTrackHFrame,"Kill Tracking of unexcited Ions");
			oKillTrackLabel->SetTextJustify(36);
			oKillTrackLabel->SetMargins(0,0,0,0);
			oKillTrackLabel->SetWrapLength(-1);
			oKillTrackHFrame->AddFrame(oKillTrackLabel, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));

			// combo box
			oKillTrackCombo = new TGComboBox(oKillTrackHFrame,-1,kHorizontalFrame | kSunkenFrame | kDoubleBorder | kOwnBackground);
			oKillTrackCombo->AddEntry("never",0);
			oKillTrackCombo->AddEntry("in layer 2",1);
			oKillTrackCombo->AddEntry("in layer 3 ",2);
			oKillTrackCombo->Resize(UIS(90),UIS(22));
			oKillTrackCombo->Select(0);
			oKillTrackHFrame->AddFrame(oKillTrackCombo, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
			
			oForceTargetLikeExit = new TGCheckButton(oEffGFrame,"Write out only Trajectories of Ions with escaping\ntarget-like ion");
			oForceTargetLikeExit->SetTextJustify(36);
			oForceTargetLikeExit->SetMargins(0,0,0,0);
			oForceTargetLikeExit->SetWrapLength(-1);
			oEffGFrame->AddFrame(oForceTargetLikeExit, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(5),UIS(2)));
			oForceTargetLikeExit->Connect("Clicked()","StopSim",this,"ToggleForceTExit()");
			
			// horizontal frame
			TGHorizontalFrame *oTExitAngleHFrame = new TGHorizontalFrame(oEffGFrame,UIS(191),UIS(26),kHorizontalFrame);
			oEffGFrame->AddFrame(oTExitAngleHFrame, new TGLayoutHints(kLHintsExpandX | kLHintsFillX | kLHintsTop,UIS(2),UIS(2),UIS(5),UIS(2)));			
			
			oTExitAngle = new TGCheckButton(oTExitAngleHFrame,"Limit target-like exit angle: ");
			oTExitAngle->SetTextJustify(36);
			oTExitAngle->SetMargins(0,0,0,0);
			oTExitAngle->SetWrapLength(-1);
			oTExitAngleHFrame->AddFrame(oTExitAngle, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(5),UIS(2)));
			oTExitAngle->SetEnabled(kFALSE);
			
			oTExitAngleMinNumber= new TGNumberEntryField(oTExitAngleHFrame, -1, 0, TGNumberFormat::kNESReal,TGNumberFormat::kNEAPositive);
			oTExitAngleMinNumber->Resize(UIS(30),oTExitAngleMinNumber->GetDefaultHeight());
			oTExitAngleHFrame->AddFrame(oTExitAngleMinNumber, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(8),UIS(2),UIS(2),UIS(2)));	
			oTExitAngleMinNumber->SetEnabled(kFALSE);
			
			TGLabel *oTExitAngleLabel1 = new TGLabel(oTExitAngleHFrame,"deg < theta < ");
			oTExitAngleLabel1->SetTextJustify(36);
			oTExitAngleLabel1->SetMargins(0,0,0,0);
			oTExitAngleLabel1->SetWrapLength(-1);
			oTExitAngleHFrame->AddFrame(oTExitAngleLabel1, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(5),UIS(2)));
			
			oTExitAngleMaxNumber= new TGNumberEntryField(oTExitAngleHFrame, -1, 180, TGNumberFormat::kNESReal,TGNumberFormat::kNEAPositive);
			oTExitAngleMaxNumber->Resize(UIS(30),oTExitAngleMaxNumber->GetDefaultHeight());
			oTExitAngleHFrame->AddFrame(oTExitAngleMaxNumber, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));	
			oTExitAngleMaxNumber->SetEnabled(kFALSE);
			
			TGLabel *oTExitAngleLabel2 = new TGLabel(oTExitAngleHFrame,"deg");
			oTExitAngleLabel2->SetTextJustify(36);
			oTExitAngleLabel2->SetMargins(0,0,0,0);
			oTExitAngleLabel2->SetWrapLength(-1);
			oTExitAngleHFrame->AddFrame(oTExitAngleLabel2, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(5),UIS(2)));
			
			oForceBeamLikeExit = new TGCheckButton(oEffGFrame,"Write out only Trajectories of Ions with escaping\nbeam-like ion");
			oForceBeamLikeExit->SetTextJustify(36);
			oForceBeamLikeExit->SetMargins(0,0,0,0);
			oForceBeamLikeExit->SetWrapLength(-1);
			oEffGFrame->AddFrame(oForceBeamLikeExit, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(5),UIS(2)));
			oForceBeamLikeExit->Connect("Clicked()","StopSim",this,"ToggleForceBExit()");
			
			// horizontal frame
			TGHorizontalFrame *oBExitAngleHFrame = new TGHorizontalFrame(oEffGFrame,UIS(191),UIS(26),kHorizontalFrame);
			oEffGFrame->AddFrame(oBExitAngleHFrame, new TGLayoutHints(kLHintsExpandX | kLHintsFillX | kLHintsTop,UIS(2),UIS(2),UIS(5),UIS(2)));			
			
			oBExitAngle = new TGCheckButton(oBExitAngleHFrame,"Limit beam-like exit angle: ");
			oBExitAngle->SetTextJustify(36);
			oBExitAngle->SetMargins(0,0,0,0);
			oBExitAngle->SetWrapLength(-1);
			oBExitAngleHFrame->AddFrame(oBExitAngle, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(5),UIS(2)));
			oBExitAngle->SetEnabled(kFALSE);
			
			oBExitAngleMinNumber= new TGNumberEntryField(oBExitAngleHFrame, -1, 0, TGNumberFormat::kNESReal,TGNumberFormat::kNEAPositive);
			oBExitAngleMinNumber->Resize(UIS(30),oBExitAngleMinNumber->GetDefaultHeight());
			oBExitAngleHFrame->AddFrame(oBExitAngleMinNumber, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(8),UIS(2),UIS(2),UIS(2)));	
			oBExitAngleMinNumber->SetEnabled(kFALSE);
			
			TGLabel *oBExitAngleLabel1 = new TGLabel(oBExitAngleHFrame,"deg < theta < ");
			oBExitAngleLabel1->SetTextJustify(36);
			oBExitAngleLabel1->SetMargins(0,0,0,0);
			oBExitAngleLabel1->SetWrapLength(-1);
			oBExitAngleHFrame->AddFrame(oBExitAngleLabel1, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(5),UIS(2)));
			
			oBExitAngleMaxNumber= new TGNumberEntryField(oBExitAngleHFrame, -1, 180, TGNumberFormat::kNESReal,TGNumberFormat::kNEAPositive);
			oBExitAngleMaxNumber->Resize(UIS(30),oBExitAngleMaxNumber->GetDefaultHeight());
			oBExitAngleHFrame->AddFrame(oBExitAngleMaxNumber, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));	
			oBExitAngleMaxNumber->SetEnabled(kFALSE);
			
			TGLabel *oBExitAngleLabel2 = new TGLabel(oBExitAngleHFrame,"deg");
			oBExitAngleLabel2->SetTextJustify(36);
			oBExitAngleLabel2->SetMargins(0,0,0,0);
			oBExitAngleLabel2->SetWrapLength(-1);
			oBExitAngleHFrame->AddFrame(oBExitAngleLabel2, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(5),UIS(2)));
			
			
			
	TabFrame->SetTab(0);
	TabFrame->Resize(TabFrame->GetDefaultSize());
	
	ActionHFrame = new TGHorizontalFrame(MainVFrame, UIS(300),UIS(30), kFixedSize);
	MainVFrame->AddFrame(ActionHFrame, new TGLayoutHints(kLHintsCenterX|kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(15)));
	
	SaveButton = new TGTextButton(ActionHFrame, "Import Macro");
	ActionHFrame->AddFrame(SaveButton, new TGLayoutHints(kLHintsLeft|kLHintsExpandX|kLHintsExpandY|kLHintsFillX|kLHintsFillY,UIS(3),UIS(3),UIS(5),0));
	SaveButton->Connect("Clicked()","StopSim",this,"LoadMacro()");
	
	SaveButton = new TGTextButton(ActionHFrame, "Export Macro");
	ActionHFrame->AddFrame(SaveButton, new TGLayoutHints(kLHintsLeft|kLHintsExpandX|kLHintsExpandY|kLHintsFillX|kLHintsFillY,UIS(3),UIS(3),UIS(5),0));
	SaveButton->Connect("Clicked()","StopSim",this,"SaveMacro()");
	
	// CPU threads (/run/numberOfThreads); the results do not depend on it
	TGHorizontalFrame *ThreadsHFrame = new TGHorizontalFrame(MainVFrame, UIS(300), UIS(26), kHorizontalFrame);
	MainVFrame->AddFrame(ThreadsHFrame, new TGLayoutHints(kLHintsCenterX|kLHintsTop,UIS(2),UIS(2),0,UIS(4)));
	{
	  const char *tip = "Number of threads StopSim simulates on (/run/numberOfThreads).\n"
	                    "0 = all hardware threads of this computer. The results do not depend on it;\n"
	                    "fewer threads leave the computer free for other work.\n"
	                    "Ignored by a single-threaded StopSim build (Geant4 10.4).\n"
	                    "Coulomb excitation: use 1 (CLX/DWEIKO are not tested with several threads).";
	  TGLabel *ThreadsLabel = new TGLabel(ThreadsHFrame, "CPU threads:");
	  ThreadsHFrame->AddFrame(ThreadsLabel, new TGLayoutHints(kLHintsLeft|kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
	  RunThreadsNumber = new TGNumberEntry(ThreadsHFrame, (Double_t) 0, 4, -1, TGNumberFormat::kNESInteger,
	                                       TGNumberFormat::kNEANonNegative, TGNumberFormat::kNELLimitMinMax, 0, 1024);
	  RunThreadsNumber->GetNumberEntry()->SetToolTipText(tip);
	  ThreadsHFrame->AddFrame(RunThreadsNumber, new TGLayoutHints(kLHintsLeft|kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
	  char hint[64];
	  snprintf(hint, sizeof hint, "(0 = all %u)", std::thread::hardware_concurrency());
	  TGLabel *ThreadsHint = new TGLabel(ThreadsHFrame, hint);
	  ThreadsHFrame->AddFrame(ThreadsHint, new TGLayoutHints(kLHintsLeft|kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
	}
	
	// big Run button + progress
	RunButton = new TGTextButton(MainVFrame, "Run StopSim");
	{
	  const TGFont *bigFont = gClient->GetFontPool()->GetFont("helvetica", UIS(-22), kFontWeightBold, kFontSlantRoman);
	  if(bigFont) RunButton->SetFont(bigFont->GetFontStruct());
	}
	RunButton->SetToolTipText("Write the macro next to the output file (<name>_run.mac) and run stopsim in the background.\nLog: <name>_run.log. Click again to stop early (output is still written).");
	RunButton->Connect("Clicked()","StopSim",this,"RunStopSim()");
	MainVFrame->AddFrame(RunButton, new TGLayoutHints(kLHintsExpandX|kLHintsTop,UIS(20),UIS(20),0,UIS(4)));
	RunButton->Resize(RunButton->GetDefaultWidth(), UIS(52));
	RunButton->ChangeOptions(RunButton->GetOptions() | kFixedHeight);
	
	RunProgress = new TGHProgressBar(MainVFrame, TGProgressBar::kFancy, UIS(300));
	RunProgress->SetRange(0, 100);
	RunProgress->ShowPosition(kTRUE, kFALSE, "%.0f%%");
	RunProgress->SetBarColor("green");
	MainVFrame->AddFrame(RunProgress, new TGLayoutHints(kLHintsExpandX|kLHintsTop,UIS(20),UIS(20),UIS(2),UIS(2)));
	
	RunStatus = new TGLabel(MainVFrame, "Not running.");
	RunStatus->SetTextJustify(kTextLeft);
	MainVFrame->AddFrame(RunStatus, new TGLayoutHints(kLHintsExpandX|kLHintsTop,UIS(20),UIS(20),UIS(2),UIS(8)));
	SetRunButtonIdle(true);

   MainVFrame->MapSubwindows();

   MainVFrame->Resize(MainVFrame->GetDefaultSize());
   MainVFrame->MapWindow();				
  
  SetWindowName("Simulation of Ion Stopping in Matter - Setup");

  Layout();
  MapSubwindows();
  MapWindow();

  //don't show the transfer and CLX setup unless the checkbox is marked
  ToggleCLX();
  ToggleTransfer();
  ToggleGauss();
  ToggleBSize();
  ToggleReactionTarget();
  
  TargetDrawReady = true;   // every widget the drawing reads exists now
  DrawTarget();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

StopSim::~StopSim(){
  // a running StopSim keeps going (its log and output are still written)
  if(RunTimer){ RunTimer->TurnOff(); delete RunTimer; RunTimer=0; }
  DeleteWindow();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....
// Run StopSim from the form

void StopSim::SetRunButtonIdle(bool idle){
  if(idle){
    RunButton->SetText("Run StopSim");
    RunButton->ChangeBackground(TColor::RGB2Pixel(60,170,60));
  }else{
    RunButton->SetText(RunStopClicks==0 ? "Stop (keep results so far)" : "Kill StopSim");
    RunButton->ChangeBackground(TColor::RGB2Pixel(210,60,50));
  }
  RunButton->SetTextColor(TColor::RGB2Pixel(255,255,255));
  gClient->NeedRedraw(RunButton);
}

void StopSim::RunStopSim(){
  // running: first click = graceful stop (SIGINT), second click = kill
  if(RunPid>0){
    kill(RunPid, SIGINT);
    RunStopClicks++;
    RunStatus->SetText(RunStopClicks==1 ? "Stopping after the current event, writing output..." : "Killing StopSim...");
    SetRunButtonIdle(false);
    return;
  }
  
  if(!SetupMacro()) return;
  
  // Coulex runs the external programs CLX and DWEIKO through fixed file names
  // in the working directory; not tested with several threads (manual addendum)
  if(pUseCLX->IsDown() && int(RunThreadsNumber->GetNumber()) != 1){
    bool dec=false;
    string q = "WARNING: Coulomb excitation may interfere with multithreading.\n\n"
               "CLX and DWEIKO exchange their input and output through fixed file\n"
               "names in the working directory (clx.dat, clxout, dweiko.in,\n"
               "dweiko.out, ...). This has not been tested with several threads.\n"
               "To be safe, set \"CPU threads\" to 1.\n\n"
               "Run on several threads anyway?";
    new ShowYesNo(gClient->GetRoot(), MainWin, const_cast<char*>(q.c_str()), dec);
    if(!dec) return;
  }
  
  // output file, absolute
  string out = oFileName->GetText();
  if(out.empty()){ new ShowMessage(gClient->GetRoot(), MainWin, (char*) "Set an output file first (Output tab)."); return; }
  string cwd = gSystem->WorkingDirectory();
  string absOut = (out[0]=='/') ? out : cwd + "/" + out;
  if(!gSystem->AccessPathName(absOut.c_str())){
    bool dec=false;
    string q = "The output file\n" + absOut + "\nexists. Overwrite it?";
    new ShowYesNo(gClient->GetRoot(), MainWin, const_cast<char*>(q.c_str()), dec);
    if(!dec) return;
  }
  string base = absOut;
  if(base.size()>5 && base.substr(base.size()-5)==".root") base.erase(base.size()-5);
  string macroFile = base + "_run.mac";
  RunLogFile = base + "_run.log";
  RunOutFile = absOut;
  
  // the macro as exported, plus frequent progress lines for the GUI
  string runMacro = macro;
  size_t pos = runMacro.rfind("/run/beamOn");
  if(pos!=string::npos) runMacro.insert(pos, "/StopSim/run/progressInterval 1 s\n");
  ofstream mf(macroFile.c_str());
  if(!mf.good()){
    string m = "Cannot write the macro file\n" + macroFile;
    new ShowMessage(gClient->GetRoot(), MainWin, const_cast<char*>(m.c_str()));
    return;
  }
  mf << runMacro << endl;
  mf.close();
  
  // find the stopsim command: <apcad dir>/../bin/stopsim, else PATH
  string exe;
  char self[4096]; ssize_t n = readlink("/proc/self/exe", self, sizeof(self)-1);
  if(n>0){
    self[n]=0;
    string cand = string(gSystem->GetDirName(self).Data()) + "/../bin/stopsim";
    if(access(cand.c_str(), X_OK)==0) exe = cand;
  }
  if(exe.empty()){
    char *w = gSystem->Which(gSystem->Getenv("PATH"), "stopsim", kExecutePermission);
    if(w){ exe = w; delete[] w; }
  }
  if(exe.empty()){
    new ShowMessage(gClient->GetRoot(), MainWin, (char*) "Cannot find the 'stopsim' command\n(neither ../bin/stopsim next to apcad, nor on PATH).");
    return;
  }
  
  // start it in the background; working directory = APCAD's, as for relative paths in the macro
  pid_t pid = fork();
  if(pid<0){ new ShowMessage(gClient->GetRoot(), MainWin, (char*) "fork() failed, cannot start StopSim."); return; }
  if(pid==0){
    int fd = open(RunLogFile.c_str(), O_WRONLY|O_CREAT|O_TRUNC, 0644);
    if(fd>=0){ dup2(fd,1); dup2(fd,2); close(fd); }
    int nul = open("/dev/null", O_RDONLY);
    if(nul>=0){ dup2(nul,0); close(nul); }
    execl(exe.c_str(), exe.c_str(), macroFile.c_str(), (char*)0);
    const char msg[] = "APCAD: could not execute stopsim\n";
    if(write(2, msg, sizeof(msg)-1)<0){}
    _exit(127);
  }
  RunPid = pid;
  RunStopClicks = 0;
  RunLogPos = 0;
  RunPartialLine.clear();
  RunLogTail.clear();
  RunProgress->Reset();
  RunStatus->SetText(("Starting... log: " + RunLogFile).c_str());
  SetRunButtonIdle(false);
  
  if(!RunTimer){
    RunTimer = new TTimer(500);
    RunTimer->Connect("Timeout()","StopSim",this,"CheckRun()");
  }
  RunTimer->TurnOn();
}

void StopSim::CheckRun(){
  if(RunPid<=0) return;
  
  // new complete lines of the log
  ifstream lf(RunLogFile.c_str());
  if(lf.good()){
    lf.seekg(RunLogPos);
    string chunk((std::istreambuf_iterator<char>(lf)), std::istreambuf_iterator<char>());
    RunLogPos += chunk.size();
    chunk = RunPartialLine + chunk;
    size_t start=0, nl;
    while((nl = chunk.find('\n', start)) != string::npos){
      string line = chunk.substr(start, nl-start);
      start = nl+1;
      RunLogTail.push_back(line);
      if(RunLogTail.size()>25) RunLogTail.pop_front();
      size_t tag = line.find("[StopSim] ");
      if(tag==string::npos) continue;
      string text = line.substr(tag+10);
      size_t b = text.find("beam ions ");
      if(b!=string::npos){
        double done=0, req=0, rec=0, tgt=0;
        sscanf(text.c_str()+b, "beam ions %lf/%lf", &done, &req);
        double frac = req>0 ? done/req : 0;
        size_t r = text.find("recorded ");
        if(r!=string::npos && sscanf(text.c_str()+r, "recorded %lf/%lf", &rec, &tgt)==2 && tgt>0)
          frac = std::max(frac, rec/tgt);
        // with a time limit the line starts "elapsed/limit" (h:mm:ss or m:ss)
        size_t sl = text.find('/');
        if(sl!=string::npos && sl < b){
          auto secs = [](const string &t){
            double v = 0; size_t p = 0;
            while(p < t.size()){
              size_t q = t.find(':', p);
              v = 60*v + atof(t.substr(p, q==string::npos ? string::npos : q-p).c_str());
              if(q==string::npos) break;
              p = q+1;
            }
            return v;
          };
          size_t e = text.find(' ', sl);
          double lim = secs(text.substr(sl+1, e==string::npos ? string::npos : e-sl-1));
          if(lim > 0) frac = std::max(frac, secs(text.substr(0, sl))/lim);
        }
        RunProgress->SetPosition(100.*std::min(frac,1.));
      }
      RunStatus->SetText(text.c_str());
    }
    RunPartialLine = chunk.substr(start);
  }
  
  // finished?
  int st=0;
  if(waitpid(RunPid, &st, WNOHANG) != RunPid) return;
  RunPid = 0;
  RunTimer->TurnOff();
  bool ok = WIFEXITED(st) && WEXITSTATUS(st)==0;
  bool stopped = RunStopClicks>0;
  SetRunButtonIdle(true);
  
  string msg;
  if(ok){
    RunProgress->SetPosition(100);
    RunStatus->SetText(stopped ? "Stopped early - output written." : "Finished.");
    msg = string(stopped ? "StopSim was stopped early; the traces so far were written to\n"
                         : "StopSim finished. Output:\n") + RunOutFile + "\n\n";
    string last;
    for(auto &l : RunLogTail) if(l.find("[StopSim] ")!=string::npos && l.find("beam ions")!=string::npos) last = l.substr(l.find("[StopSim] ")+10);
    msg += last + "\n";
    msg += "\nLog: " + RunLogFile;
  }else{
    char tmp[200];
    if(WIFSIGNALED(st)) sprintf(tmp, "StopSim was terminated (signal %d).", WTERMSIG(st));
    else sprintf(tmp, "StopSim FAILED (exit status %d).", WEXITSTATUS(st));
    RunStatus->SetText(tmp);
    msg = string(tmp) + "\n\nLast lines of the log:\n";
    size_t from = RunLogTail.size()>15 ? RunLogTail.size()-15 : 0;
    for(size_t i=from; i<RunLogTail.size(); i++) msg += RunLogTail[i].substr(0,110) + "\n";
    msg += "\nFull log: " + RunLogFile;
  }
  new ShowMessage(gClient->GetRoot(), MainWin, const_cast<char*>(msg.c_str()));
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSim::SaveLayerState(){
  for(int i=0; i<nLayers && i<kMaxLayers; i++){
    int sel = TmatCombo[i]->GetSelected();
    if(sel>=0 && sel<(int)Materials.size()) LayerMatName[i] = Materials[sel].name;
    LayerThick[i] = TthickNumber[i]->GetNumber();
    LayerUnit[i] = TthickUnitCombo[i]->GetSelected()==1 ? 1 : 0;
  }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

Double_t StopSim::LayerDensity(int i) const{
  if(i<0 || i>=nLayers) return 0;
  int m = TmatCombo[i]->GetSelected();
  return (m>=0 && m<(int)Materials.size()) ? Materials[m].dens : 0;
}

Double_t StopSim::LayerMgcm2(int i) const{
  // the number shown is in the row's unit; mg/cm2 = um * (g/cm3) / 10
  if(i<0 || i>=nLayers) return 0;
  Double_t v = TthickNumber[i]->GetNumber();
  return TthickUnitCombo[i]->GetSelected()==1 ? v*LayerDensity(i)/10. : v;
}

Double_t StopSim::LayerUm(int i) const{
  if(i<0 || i>=nLayers) return 0;
  Double_t v = TthickNumber[i]->GetNumber();
  if(TthickUnitCombo[i]->GetSelected()==1) return v;
  Double_t dens = LayerDensity(i);
  return dens>0 ? 10.*v/dens : 0;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSim::ApplyLayerState(){
  for(int i=0; i<nLayers; i++){
    int sel = MaterialIndex(LayerMatName[i]);
    if(sel<0) sel = max(0, MaterialIndex("Aluminium"));
    TmatCombo[i]->Select(sel, kFALSE);
    TthickUnitCombo[i]->Select(LayerUnit[i], kFALSE);
    TthickNumber[i]->SetNumber(LayerThick[i]);
  }
  DrawTarget();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSim::SetThickUnit(Int_t row, Int_t unit){
  // keep the physical thickness: convert the number shown to the new unit
  if(row<0 || row>=nLayers) return;
  if(unit != LayerUnit[row]){
    Double_t dens = LayerDensity(row);
    Double_t v = TthickNumber[row]->GetNumber();
    if(dens>0){
      Double_t nv = (unit==1) ? 10.*v/dens : v*dens/10.;
      // 6 significant digits are plenty for a target thickness
      char buf[64]; sprintf(buf, "%.6g", nv);
      TthickNumber[row]->SetNumber(atof(buf));
    }
    LayerUnit[row] = unit;
  }
  DrawTarget();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSim::MoveLayer(){
  // widget id = 2*row (up) or 2*row+1 (down). Swap in place: rebuilding the
  // rows here would delete the button whose signal is being handled.
  TGButton *b = (TGButton*)gTQSender;   // TGButton::GetSender() gives the button itself; only the move buttons call this
  if(!b) return;
  int id = b->WidgetId(), row = id/2, other = (id%2) ? row+1 : row-1;
  if(row<0 || row>=nLayers || other<0 || other>=nLayers) return;
  SaveLayerState();
  swap(LayerMatName[row], LayerMatName[other]);
  swap(LayerThick[row], LayerThick[other]);
  swap(LayerUnit[row], LayerUnit[other]);
  ApplyLayerState();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSim::ReverseLayers(){
  if(nLayers<2) return;
  SaveLayerState();
  reverse(LayerMatName, LayerMatName+nLayers);
  reverse(LayerThick, LayerThick+nLayers);
  reverse(LayerUnit, LayerUnit+nLayers);
  ApplyLayerState();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSim::SaveTargetDrawing(){
  if(!TdrawECanvas || !TdrawECanvas->GetCanvas()) return;
  const char *filetypes[] = { "PNG image", "*.png",
			      "PDF",       "*.pdf",
			      "SVG",       "*.svg",
			      "EPS",       "*.eps",
			      0,           0 };
  static const char *ext[] = {".png", ".pdf", ".svg", ".eps"};
  static TString dir(".");
  TGFileInfo fi;
  fi.fFileTypes = filetypes;
  fi.fIniDir    = StrDup(dir);
  // default name next to the output file: Stopmat.root -> Stopmat_target.png
  string out = oFileName->GetText();
  size_t slash = out.find_last_of('/');
  if(slash != string::npos) out = out.substr(slash+1);
  if(out.size()>5 && out.substr(out.size()-5) == ".root") out = out.substr(0, out.size()-5);
  if(out.empty()) out = "target";
  out += "_target.png";
  fi.SetFilename(out.c_str());
  new TGFileDialog(fClient->GetRoot(), this, kFDSave, &fi);
  if(!fi.fFilename) return;
  dir = fi.fIniDir;
  string fname(fi.fFilename);
  int t = (fi.fFileTypeIdx>=0 && fi.fFileTypeIdx/2<4) ? fi.fFileTypeIdx/2 : 0;
  size_t dot = fname.find_last_of('.'), sl = fname.find_last_of('/');
  string e = (dot==string::npos || (sl!=string::npos && dot<sl)) ? "" : fname.substr(dot);
  for(char &ch : e) ch = tolower(ch);
  if(e!=".png" && e!=".pdf" && e!=".svg" && e!=".eps") fname += ext[t];
  DrawTarget();   // make sure it shows the current settings
  TVirtualPad *oldPad = gPad;
  TCanvas *c = TdrawECanvas->GetCanvas();
  // PDF/SVG/EPS: a page the size of the drawing (ROOT's default is A4)
  Float_t pw, ph;
  gStyle->GetPaperSize(pw, ph);
  gStyle->SetPaperSize(c->GetWw()*0.025, c->GetWh()*0.025);   // cm, 40 px per cm
  c->SaveAs(fname.c_str());
  gStyle->SetPaperSize(pw, ph);
  if(oldPad) oldPad->cd();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

int StopSim::MaterialIndex(const string& name) const{
  for(unsigned int i=0; i<Materials.size(); i++) if(Materials[i].name == name) return i;
  return -1;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSim::SetLayerNum(Int_t num){ 
  SaveLayerState();   // keep what the existing rows show
  BuildLayerRows(num+1);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSim::BuildLayerRows(int n){
  if(n<1) n=1;
  if(n>kMaxLayers) n=kMaxLayers;
  // Remove the old layer rows. Deleting a parent frame first (as this code
  // used to) destroys the children's X windows behind their backs, and doing
  // it synchronously inside the combo box's own Selected() signal leaves
  // queued redraws pointing at freed widgets -> BadWindow / segfault.
  // Instead: the row owns its widgets (deep cleanup) and is deleted deferred.
  for(int i=0; i<nLayers; i++){
    THFrame[i]->SetCleanup(kDeepCleanup);
    THFrame[i]->UnmapWindow();
    TListFrame->RemoveFrame(THFrame[i]);
    THFrame[i]->DeleteWindow();   // deletes the row and its widgets once the event is done
  }
  if(nLayers>0){
    delete[] THFrame; delete[] TmatCombo; delete[] TmatLabel;
    delete[] TthickLabel; delete[] TthickNumber; delete[] TthickUnitCombo;
  }

  nLayers=n;
  
  THFrame = new TGHorizontalFrame *[nLayers];
  TmatCombo = new TGComboBox *[nLayers];
  TmatLabel = new TGLabel *[nLayers];
  TthickLabel = new TGLabel *[nLayers];
  TthickNumber = new TGNumberEntryField *[nLayers];
  TthickUnitCombo = new TGComboBox *[nLayers];
  
  
  char tmpchar[100];
  
  for(int i=0; i<nLayers; i++){
	// horizontal frame
	THFrame[i] = new TGHorizontalFrame(TListFrame,UIS(469),UIS(26),kHorizontalFrame);
	TListFrame->AddFrame(THFrame[i], new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
	
	sprintf(tmpchar, "Layer %i:", i+1);
	
	TmatLabel[i] = new TGLabel(THFrame[i],tmpchar);
	TmatLabel[i]->SetTextJustify(36);
	TmatLabel[i]->SetMargins(0,0,0,0);
	TmatLabel[i]->SetWrapLength(-1);
	THFrame[i]->AddFrame(TmatLabel[i], new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
		
	// combo box
	TmatCombo[i] = new TGComboBox(THFrame[i],-1,kHorizontalFrame | kSunkenFrame | kDoubleBorder | kOwnBackground);
	THFrame[i]->AddFrame(TmatCombo[i], new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
	
	for(unsigned int k=0; k<Materials.size(); k++){
	  TmatCombo[i]->AddEntry(const_cast<char*>(Materials[k].name.c_str()),k);
	}	
	TmatCombo[i]->Resize(UIS(110),UIS(22));
	TmatCombo[i]->GetListBox()->Resize(TmatCombo[i]->GetListBox()->GetWidth(), UIS(230));   // ~20 rows instead of 7
	int sel = MaterialIndex(LayerMatName[i]);
	if(sel<0) sel = max(0, MaterialIndex("Aluminium"));
	TmatCombo[i]->Select(sel, kFALSE);
	TmatCombo[i]->Connect("Selected(Int_t)", "StopSim", this, "DrawTarget()");
	TmatCombo[i]->GetListBox()->GetContainer()->Connect("KeyPressed(TGFrame*,UInt_t,UInt_t)", "StopSim", this, "MaterialListKey(TGFrame*,UInt_t,UInt_t)");
	
	TthickLabel[i] = new TGLabel(THFrame[i],"Thickness:");
	TthickLabel[i]->SetTextJustify(36);
	TthickLabel[i]->SetMargins(0,0,0,0);
	TthickLabel[i]->SetWrapLength(-1);
	THFrame[i]->AddFrame(TthickLabel[i], new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(15),UIS(2),UIS(2),UIS(2)));
	
	TthickNumber[i] = new TGNumberEntryField(THFrame[i], -1, LayerThick[i], TGNumberFormat::kNESReal,TGNumberFormat::kNEANonNegative);
	TthickNumber[i]->Resize(UIS(56),UIS(22));
	TthickNumber[i]->Connect("TextChanged(char*)", "StopSim", this, "DrawTarget()");
	THFrame[i]->AddFrame(TthickNumber[i], new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
	
	// unit of the number on the left; the macro always gets um
	TthickUnitCombo[i] = new TGComboBox(THFrame[i], i, kHorizontalFrame | kSunkenFrame | kDoubleBorder | kOwnBackground);
	TthickUnitCombo[i]->AddEntry("mg/cm2", 0);
	TthickUnitCombo[i]->AddEntry("um", 1);
	TthickUnitCombo[i]->Resize(UIS(70),UIS(22));
	TthickUnitCombo[i]->Select(LayerUnit[i]==1 ? 1 : 0, kFALSE);
	TthickUnitCombo[i]->Connect("Selected(Int_t,Int_t)", "StopSim", this, "SetThickUnit(Int_t,Int_t)");
	THFrame[i]->AddFrame(TthickUnitCombo[i], new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(4),UIS(2),UIS(2),UIS(2)));
	
	// move the layer one place towards / away from the beam
	for(int dn=0; dn<2; dn++){
	  TGPictureButton *mv = new TGPictureButton(THFrame[i], gClient->GetPicture(dn ? "arrow_down.xpm" : "arrow_up.xpm"), 2*i+dn);
	  mv->SetToolTipText(dn ? "Move this layer one place down (away from the beam)" : "Move this layer one place up (towards the beam)");
	  mv->Connect("Clicked()", "StopSim", this, "MoveLayer()");
	  if((dn==0 && i==0) || (dn==1 && i==n-1)) mv->SetEnabled(kFALSE);
	  THFrame[i]->AddFrame(mv, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY, UIS(dn ? 1 : 8),UIS(1),UIS(2),UIS(2)));
	}
    }
    
    Layout();
    tSetupFrame->MapSubwindows();
    MapWindow();
    DrawTarget();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSim::RefreshMaterialCombos(){
  // Entry ids are indices into Materials, so rebuild the lists and reselect by
  // name. Callers must SaveLayerState() BEFORE changing Materials.
  for(int i=0; i<nLayers; i++){
    TmatCombo[i]->RemoveAll();
    for(unsigned int k=0; k<Materials.size(); k++)
      TmatCombo[i]->AddEntry(const_cast<char*>(Materials[k].name.c_str()),k);
    int sel = MaterialIndex(LayerMatName[i]);
    if(sel<0) sel = max(0, MaterialIndex("Aluminium"));
    TmatCombo[i]->Select(sel, kFALSE);
  }
  if(UserMatCombo){
    UserMatCombo->RemoveAll();
    for(unsigned int k=NoPreDefMat; k<Materials.size(); k++)
      UserMatCombo->AddEntry(const_cast<char*>(Materials[k].name.c_str()),k);
    if(Materials.size()>NoPreDefMat) UserMatCombo->Select(Materials.size()-1, kFALSE);
    RemMatButton->SetEnabled(Materials.size()>NoPreDefMat);
  }
  DrawTarget();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

bool StopSim::CheckMaterial(const DefinedMaterial& m, string& why) const{
  // the same checks StopSim makes (StopSimMaterial::AddMaterial/CheckFormula)
  if(m.name.empty()){ why = "The material needs a name."; return false; }
  if(m.name.find_first_of(" \t") != string::npos){ why = "The material name must not contain spaces."; return false; }
  if(m.name == "Vacuum"){ why = "'Vacuum' is StopSim's world material; choose another name."; return false; }
  if(m.form.empty()){ why = "The material needs a formula, e.g. H2-O for water."; return false; }
  if(m.form.find_first_of(" \t") != string::npos){ why = "The formula must not contain spaces; separate the elements with '-', e.g. H2-O."; return false; }
  if(!(m.dens > 0)){ why = "The density must be larger than 0."; return false; }
  if(m.IsGas && !(m.temp > 0 && m.pres > 0)){ why = "A gas needs a positive temperature and pressure."; return false; }
  
  int nCounts=0, nFractions=0;
  double fractionSum=0;
  size_t start=0;
  while(start <= m.form.size()){
    size_t end = m.form.find('-', start);
    if(end == string::npos) end = m.form.size();
    if(end > start){
      string tok = m.form.substr(start, end-start);
      size_t ll = tok.find('(');
      string el;
      if(ll == string::npos && tok.find(')') == string::npos){
        size_t id = tok.find_first_of("0123456789");
        el = tok.substr(0, id);
        if(id == string::npos || atoi(tok.substr(id).c_str()) >= 1) nCounts++;
        else{
          double f = atof(tok.substr(id).c_str());
          if(!(f > 0)){ why = "Bad amount in '" + tok + "'."; return false; }
          nFractions++; fractionSum += f;
        }
      }else{ el = tok.substr(0, ll); nCounts++; }
      bool found=false;
      for(int i=1; i<=109; i++){   // ELU[0] is blank, ELU[110] is not an element
        TString sym = ELU[i].c_str(); sym = sym.Strip(TString::kBoth);   // ELU has " W"
        if(ll == string::npos ? (TString(el.c_str()) == sym) : (TString(el.c_str()).EqualTo(sym, TString::kIgnoreCase))){ found=true; break; }
      }
      if(!found){ why = "Unknown element in '" + tok + "' (symbols are case sensitive, e.g. Cu)."; return false; }
    }
    start = end+1;
  }
  if(nCounts==0 && nFractions==0){ why = "The formula has no elements."; return false; }
  if(nCounts>0 && nFractions>0){ why = "The formula mixes atom counts (H2-O) and mass fractions (N0.78-O0.22)."; return false; }
  if(nFractions>0 && fabs(fractionSum-1.) > 0.001){
    char msg[200];
    sprintf(msg, "The mass fractions add up to %g, not 1.", fractionSum);
    why = msg; return false;
  }
  return true;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSim::DefineMaterial(){
  DefinedMaterial aMat;
  aMat.name = stringify(DefMatNameEntry->GetText());
  aMat.form = stringify(DefMatFormEntry->GetText());
  aMat.dens=  DefMatDensEntry->GetNumber();
  if(DefMatGasRadio->IsDown()){
    aMat.temp = DefMatTempEntry->GetNumber();
    aMat.pres = DefMatPresEntry->GetNumber();
    aMat.IsGas = true;
  }else aMat.IsGas = false;
  
  if(MaterialIndex(aMat.name) >= 0){
    new ShowMessage(gClient->GetRoot(), MainWin, (char*) "A Material with this name already exists!");
    return;
  }
  string why;
  if(!CheckMaterial(aMat, why)){
    new ShowMessage(gClient->GetRoot(), MainWin, const_cast<char*>(why.c_str()));
    return;
  }
  
  SaveLayerState();
  Materials.push_back(aMat);
  RefreshMaterialCombos();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSim::SelectUserMaterial(Int_t id){
  if(id < (int)NoPreDefMat || id >= (int)Materials.size()) return;
  const DefinedMaterial &m = Materials[id];
  DefMatNameEntry->SetText(m.name.c_str());
  DefMatFormEntry->SetText(m.form.c_str());
  DefMatDensEntry->SetNumber(m.dens);
  if(m.IsGas){
    DefMatTempEntry->SetNumber(m.temp);
    DefMatPresEntry->SetNumber(m.pres);
  }
  if(m.IsGas != DefMatGasRadio->IsDown()){
    DefMatGasRadio->SetState(m.IsGas ? kButtonDown : kButtonUp);
    DefMatSolidRadio->SetState(m.IsGas ? kButtonUp : kButtonDown);
    ToggleGasState();
  }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSim::RemoveMaterial(){
  int id = UserMatCombo->GetSelected();
  if(id < (int)NoPreDefMat || id >= (int)Materials.size()) return;
  for(int i=0; i<nLayers; i++){
    if(TmatCombo[i]->GetSelected() == id){
      char msg[300];
      sprintf(msg, "Material %s is used by layer %i.\nChoose another material for that layer first.", Materials[id].name.c_str(), i+1);
      new ShowMessage(gClient->GetRoot(), MainWin, msg);
      return;
    }
  }
  SaveLayerState();
  Materials.erase(Materials.begin()+id);
  RefreshMaterialCombos();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSim::ResetTarget(){
  // StopSim's defaults for everything a macro may leave out
  Materials.resize(NoPreDefMat);
  for(int i=0; i<kMaxLayers; i++){
    LayerMatName[i]="Aluminium";
    LayerThick[i]=1.;
    LayerUnit[i]=0;   // the import shows mg/cm2
    ImportMatSet[i]=ImportThickSet[i]=false;
    ImportThickUm[i]=0.;
    ImportThickTolUm[i]=0.;
  }
  ImportWarnings.clear();
  TnumCombo->Select(0, kFALSE);
  BuildLayerRows(1);
  RefreshMaterialCombos();
  TrotLabelNumber->SetNumber(0);
  TcenterCheck->SetState(kButtonDown);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSim::ToggleGasState(){
  if(DefMatSolidRadio->IsDown()){
    DefMatGasHFrame->RemoveFrame(DefMatTempLabel);
    DefMatGasHFrame->RemoveFrame(DefMatTempEntry);
    DefMatGasHFrame->RemoveFrame(DefMatPresLabel);
    DefMatGasHFrame->RemoveFrame(DefMatPresEntry);
    DefMatGasHFrame->RemoveFrame(DefMatPresUnitLabel);
  }else if(DefMatGasRadio->IsDown()){
    DefMatGasHFrame->AddFrame(DefMatTempLabel, new TGLayoutHints(kLHintsLeft | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
    DefMatGasHFrame->AddFrame(DefMatTempEntry, new TGLayoutHints(kLHintsLeft | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
    DefMatGasHFrame->AddFrame(DefMatPresLabel, new TGLayoutHints(kLHintsLeft | kLHintsCenterY,UIS(5),UIS(2),UIS(2),UIS(2)));
    DefMatGasHFrame->AddFrame(DefMatPresEntry, new TGLayoutHints(kLHintsLeft | kLHintsCenterY,UIS(5),UIS(2),UIS(2),UIS(2)));
    DefMatGasHFrame->AddFrame(DefMatPresUnitLabel, new TGLayoutHints(kLHintsLeft |kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
  }
  Layout();
  tSetupFrame->MapSubwindows();
  MapWindow();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSim::UpdateBeamIsotope(){
  int Z = int(BZnumber->GetNumber()), A = int(BAnumber->GetNumber());
  string txt;
  if(Z<1 || Z>109) txt = "(no element with Z = " + to_string(Z) + ")";
  else{
    string sym = ELU[Z];
    sym.erase(0, sym.find_first_not_of(' '));   // ELU pads " W"
    txt = to_string(A) + sym;
    if(A<Z) txt += "  (A < Z?)";
  }
  BIsotopeLabel->SetText(txt.c_str());
  bSetupFrame->Layout();   // the row itself is sized by the tab: re-lay that out
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSim::ToggleGauss(){
  // the width row is built once; only shown or hidden here (adding and
  // removing its widgets left them in two rows and drawn where they were)
  TGCompositeFrame *rows = (TGCompositeFrame*)BEnGaussHFrame->GetParent();
  if(BEnGaussCheck->IsDown()){
    rows->ShowFrame(BEnGaussHFrame);
    BEnOuterHFrame->ShowFrame(BEnDrawECanvas);
  }else{
    rows->HideFrame(BEnGaussHFrame);
    BEnOuterHFrame->HideFrame(BEnDrawECanvas);
  }
  Layout();
  DrawBeamEnergy();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSim::DrawBeamEnergy(){
  // the Gaussian the form writes (/gps/ene/type Gauss): mean E, sigma, +-4 sigma
  // shown, +-1 sigma shaded
  if(!TargetDrawReady || !BEnDrawECanvas || !BEnGaussCheck->IsDown()) return;
  TCanvas *c = BEnDrawECanvas->GetCanvas();
  if(!c) return;
  TVirtualPad *oldPad = gPad;
  c->cd();
  c->Clear();
  c->SetFillColor(kWhite);
  c->SetBorderMode(0);
  c->SetMargin(0.05, 0.05, 0.30, 0.18);
  
  const Double_t E = BeamEnergyMeV(), s = BeamSigmaMeV();
  if(!(E > 0) || !(s > 0)){
    TLatex *l = new TLatex(0.5, 0.5, "Energy and sigma must be > 0"); l->SetBit(kCanDelete);
    l->SetNDC(); l->SetTextFont(43); l->SetTextSize(UIS(9)); l->SetTextAlign(22); l->SetTextColor(kRed+1);
    l->Draw();
  }else{
    const Double_t x0 = E - 4*s, x1 = E + 4*s;
    TH1F *fr = c->DrawFrame(x0, 0, x1, 1.08);
    fr->GetYaxis()->SetLabelSize(0); fr->GetYaxis()->SetTickLength(0);
    fr->GetXaxis()->SetNdivisions(504);
    fr->GetXaxis()->SetLabelFont(43); fr->GetXaxis()->SetLabelSize(UIS(9));
    fr->GetXaxis()->SetLabelOffset(0.02);
    fr->GetXaxis()->SetTickLength(0.06);
    
    const int n = 161;
    TGraph *band = new TGraph(), *curve = new TGraph(n);
    band->SetBit(kCanDelete); curve->SetBit(kCanDelete);
    for(int i=0; i<n; i++){
      Double_t u = -4. + 8.*i/(n-1);
      curve->SetPoint(i, E + u*s, exp(-0.5*u*u));
      if(fabs(u) <= 1. + 1e-9) band->SetPoint(band->GetN(), E + u*s, exp(-0.5*u*u));
    }
    band->SetPoint(band->GetN(), E + s, 0);
    band->SetPoint(band->GetN(), E - s, 0);
    band->SetFillColor(TColor::GetColor("#cfe0f3"));
    band->Draw("F");
    curve->SetLineColor(TColor::GetColor("#1f5fa8")); curve->SetLineWidth(2);
    curve->Draw("L");
    
    char tb[120];
    sprintf(tb, "FWHM %.3g MeV (%.2g%%)", 2.35482*s, 235.482*s/E);
    TLatex *l = new TLatex(0.5, 0.97, tb); l->SetBit(kCanDelete);
    l->SetNDC(); l->SetTextFont(43); l->SetTextSize(UIS(9)); l->SetTextAlign(23);
    l->Draw();
  }
  c->Modified(); c->Update();
  if(oldPad) oldPad->cd();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSim::ToggleReactionTarget(){
  // with a reaction target, the beam-ion number is replaced by the optional caps below it
  const bool on = BreacCheck->IsDown();
  BreacNumber->SetState(on);
  Bprimnumber->SetState(!on);
  if(on) BprimLabel->Disable(); else BprimLabel->Enable();
  if(on) bSetupFrame->ShowFrame(BcapVFrame);
  else bSetupFrame->HideFrame(BcapVFrame);
  ToggleCaps();
  Layout();
}

void StopSim::ToggleCaps(){
  BcapEvNumber->SetState(BcapEvCheck->IsDown());
  BcapTimeNumber->SetState(BcapTimeCheck->IsDown());
  BcapTimeUnit->SetEnabled(BcapTimeCheck->IsDown());
}

Double_t StopSim::MaxTimeSeconds(){
  const Double_t f[3] = {1., 60., 3600.};
  int u = BcapTimeUnit->GetSelected();
  return BcapTimeNumber->GetNumber()*f[(u>=0 && u<3) ? u : 0];
}

void StopSim::ToggleBSize(){
  if(BSizeCheck->IsDown()) bSetupFrame->ShowFrame(BSpotOuterHFrame);
  else bSetupFrame->HideFrame(BSpotOuterHFrame);
  SetSpotShape();   // lays out, draws the spot and the target
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSim::SetSpotShape(){
  // circle: one radius (the x row), no y half width
  TGCompositeFrame *rows = (TGCompositeFrame*)BWidthYFrame->GetParent();
  if(SpotIsCircle()){
    BWidthXLabel->SetText("Radius");
    rows->HideFrame(BWidthYFrame);
  }else{
    BWidthXLabel->SetText("Half width X");
    rows->ShowFrame(BWidthYFrame);
  }
  Layout();
  DrawBeamSpot();
  DrawTarget();   // the target size follows the beam spot
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSim::DrawBeamSpot(){
  // Beam's-eye view of the spot (beam coming towards the viewer: x right,
  // y up), to scale, with its projections on x (above) and y (right). The
  // density is computed on a grid: the uniform disc or rectangle (cells
  // partly inside count their fraction), smeared by the Gaussians.
  if(!TargetDrawReady || !BSpotDrawECanvas || !BSizeCheck->IsDown()) return;
  TCanvas *c = BSpotDrawECanvas->GetCanvas();
  if(!c) return;
  TVirtualPad *oldPad = gPad;
  c->cd();
  c->Clear();
  c->SetFillColor(kWhite);
  c->SetBorderMode(0);
  const Double_t W = c->GetWw(), H = c->GetWh();
  c->Range(0, 0, W, H);
  auto keep = [](TObject *o){ o->SetBit(kCanDelete); };
  auto text = [&](Double_t x, Double_t y, const char *t, Int_t align, Int_t col=kBlack){
    TLatex *l = new TLatex(x, y, t); keep(l);
    l->SetTextFont(43); l->SetTextSize(UIS(9)); l->SetTextAlign(align); l->SetTextColor(col);
    l->Draw();
  };
  
  Double_t hx, sx, hy, sy;
  BeamSpotMm(hx, sx, hy, sy);
  const bool circle = SpotIsCircle();
  if(!(hx >= 0 && hy >= 0 && sx >= 0 && sy >= 0) || (hx==0 && hy==0 && sx==0 && sy==0)){
    text(W/2, H/2, hx==0 && hy==0 && sx==0 && sy==0 ? "All zero: pencil beam" : "Negative size", 22, kRed+1);
    c->Modified(); c->Update(); if(oldPad) oldPad->cd();
    return;
  }
  // half range shown, the same on both axes (to scale)
  const Double_t L = 1.05*max(hx + 3.5*sx, hy + 3.5*sy);
  
  // layout in pixels: main square, x projection above, y projection right
  const Double_t lm = UIS(4), bm = UIS(16), band = UIS(24), gap = UIS(3);
  const Double_t m = min(W - lm - band - gap - UIS(2), H - bm - band - gap - UIS(2));
  const Double_t x0 = lm, y0 = bm;                 // main square, lower left
  auto px = [&](Double_t v){ return x0 + (v + L)/(2*L)*m; };
  auto py = [&](Double_t v){ return y0 + (v + L)/(2*L)*m; };
  
  // density grid
  const int n = 64;
  const Double_t d = 2*L/n;
  vector<Double_t> g(n*n, 0.);
  const int sub = 4;
  for(int i=0; i<n; i++) for(int j=0; j<n; j++){
    int in = 0;
    for(int a=0; a<sub; a++) for(int b=0; b<sub; b++){
      Double_t x = -L + (i + (a+0.5)/sub)*d, y = -L + (j + (b+0.5)/sub)*d;
      if(circle) in += (x*x + y*y <= hx*hx) ? 1 : 0;
      else       in += (fabs(x) <= hx && fabs(y) <= hy) ? 1 : 0;
    }
    g[i*n+j] = in;
  }
  // a zero radius / half width is a point (or a line): put it in the centre cells
  bool any = false;
  for(Double_t v : g) if(v > 0){ any = true; break; }
  if(!any){
    auto idx = [&](Double_t h){ int k = int(floor((h + L)/d)); return max(0, min(n-1, k)); };
    int i0 = idx(-hx), i1 = idx(hx), j0 = idx(-hy), j1 = idx(hy);
    if(circle){ i0 = i1 = idx(0); j0 = j1 = idx(0); }
    for(int i=i0; i<=i1; i++) for(int j=j0; j<=j1; j++) g[i*n+j] = 1;
  }
  // Gaussian smearing, separable
  auto smear = [&](Double_t sig, bool alongX){
    if(!(sig > 0.25*d)) return;
    int K = int(ceil(4*sig/d));
    vector<Double_t> k(2*K+1);
    for(int t=-K; t<=K; t++) k[t+K] = exp(-0.5*(t*d/sig)*(t*d/sig));
    vector<Double_t> out(n*n, 0.);
    for(int i=0; i<n; i++) for(int j=0; j<n; j++){
      Double_t v = g[i*n+j];
      if(v == 0) continue;
      for(int t=-K; t<=K; t++){
        int ii = alongX ? i+t : i, jj = alongX ? j : j+t;
        if(ii<0 || ii>=n || jj<0 || jj>=n) continue;
        out[ii*n+jj] += v*k[t+K];
      }
    }
    g.swap(out);
  };
  smear(sx, true);
  smear(sy, false);
  Double_t gmax = 0;
  for(Double_t v : g) gmax = max(gmax, v);
  
  // head-on map: 12 shades white -> blue, runs of equal shade drawn as one box
  const int nLev = 12;
  static int shade[nLev+1] = {0};
  if(!shade[1]){
    for(int l=1; l<=nLev; l++){
      Double_t f = Double_t(l)/nLev;
      shade[l] = TColor::GetColor(Int_t(255 - f*(255-31)), Int_t(255 - f*(255-95)), Int_t(255 - f*(255-168)));
    }
  }
  for(int j=0; j<n; j++){
    int i = 0;
    while(i < n){
      // rounded: the faint far tails (below half a shade) stay white
      int lev = int(g[i*n+j]/gmax*nLev + 0.5);
      int i2 = i+1;
      while(i2 < n && int(g[i2*n+j]/gmax*nLev + 0.5) == lev) i2++;
      if(lev > 0){
        TBox *bx = new TBox(px(-L + i*d), py(-L + j*d), px(-L + i2*d), py(-L + (j+1)*d)); keep(bx);
        bx->SetFillColor(shade[min(lev, nLev)]); bx->SetLineWidth(0);
        bx->Draw();
      }
      i = i2;
    }
  }
  // nominal edge of the disc / rectangle
  if(hx > 0 && (circle || hy > 0)){
    if(circle){
      TEllipse *e = new TEllipse(px(0), py(0), hx/(2*L)*m, hx/(2*L)*m); keep(e);
      e->SetFillStyle(0); e->SetLineStyle(2); e->SetLineColor(kGray+2);
      e->Draw();
    }else{
      TBox *e = new TBox(px(-hx), py(-hy), px(hx), py(hy)); keep(e);
      e->SetFillStyle(0); e->SetLineStyle(2); e->SetLineColor(kGray+2);
      e->Draw("l");
    }
  }
  TBox *fr = new TBox(x0, y0, x0+m, y0+m); keep(fr);
  fr->SetFillStyle(0); fr->SetLineColor(kGray+1);
  fr->Draw("l");
  
  // projections, from the grid, peak scaled to the band
  vector<Double_t> pxv(n, 0.), pyv(n, 0.);
  for(int i=0; i<n; i++) for(int j=0; j<n; j++){ pxv[i] += g[i*n+j]; pyv[j] += g[i*n+j]; }
  const Double_t mx = *max_element(pxv.begin(), pxv.end()), my = *max_element(pyv.begin(), pyv.end());
  const Int_t fillC = TColor::GetColor("#cfe0f3"), lineC = TColor::GetColor("#1f5fa8");
  auto profile = [&](const vector<Double_t> &p, Double_t pmax, bool top){
    // closed polygon along the band's baseline, through the cell centres
    vector<Double_t> X, Y;
    const Double_t base = top ? y0 + m + gap : x0 + m + gap;
    auto put = [&](Double_t along, Double_t h){
      if(top){ X.push_back(along); Y.push_back(base + h); }
      else   { X.push_back(base + h); Y.push_back(along); }
    };
    const Double_t s0 = top ? x0 : y0;
    put(s0, 0);
    for(int i=0; i<n; i++) put(s0 + (i+0.5)*m/n, p[i]/pmax*(band - UIS(2)));
    put(s0 + m, 0);
    TPolyLine *f = new TPolyLine(X.size(), X.data(), Y.data()); keep(f);
    f->SetFillColor(fillC); f->Draw("f");
    TPolyLine *l = new TPolyLine(X.size(), X.data(), Y.data()); keep(l);
    l->SetLineColor(lineC); l->SetLineWidth(2); l->Draw();
  };
  profile(pxv, mx, true);
  profile(pyv, my, false);
  
  // x axis in mm under the map; the y axis has the same scale
  TGaxis *ax = new TGaxis(x0, y0, x0+m, y0, -L, L, 504, ""); keep(ax);
  ax->SetLabelFont(43); ax->SetLabelSize(UIS(9)); ax->SetLabelOffset(0.03);
  ax->SetTickSize(0.03); ax->SetLineColor(kGray+1);
  ax->Draw();
  text(x0 + m + gap + band/2, y0 + m + gap + band*0.70, "x, y", 22, kGray+2);
  text(x0 + m + gap + band/2, y0 + m + gap + band*0.25, "mm", 22, kGray+2);
  
  c->Modified(); c->Update();
  if(oldPad) oldPad->cd();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSim::ToggleCLX(){ 
  if(pUseCLX->IsDown()){
    PhysOptVFrame->ShowFrame(pCLXVFrame);
    PhysOptVFrame->HideFrame(pTransferVFrame);
    oSetupFrame->ShowFrame(oEffGFrame);
    pUseTransfer->SetState(kButtonUp);
  }else{
    PhysOptVFrame->HideFrame(pCLXVFrame);
    PhysOptVFrame->HideFrame(pTransferVFrame);
    if(!(pUseTransfer->IsDown())) oSetupFrame->HideFrame(oEffGFrame);  
  }
  PhysOptVFrame->Layout();
  PhysOpt_Can->Layout();
  pSetupFrame->Layout();
  
  oSetupFrame->Layout();
  oSetupFrame->MapWindow();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSim::ToggleTransfer(){  
  if(pUseTransfer->IsDown()){
    PhysOptVFrame->ShowFrame(pTransferVFrame);
    PhysOptVFrame->HideFrame(pCLXVFrame);
    oSetupFrame->ShowFrame(oEffGFrame);
    pUseCLX->SetState(kButtonUp);  
  }else{
    PhysOptVFrame->HideFrame(pTransferVFrame);
    PhysOptVFrame->HideFrame(pCLXVFrame);
    if(!(pUseCLX->IsDown()))oSetupFrame->HideFrame(oEffGFrame);
  }
  PhysOptVFrame->Layout();
  PhysOpt_Can->Layout();
  pSetupFrame->Layout();
  
  oSetupFrame->Layout();
  oSetupFrame->MapWindow();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSim::ToggleForceTExit(){
  if(oForceTargetLikeExit->IsDown()){
    oTExitAngle->SetEnabled(kTRUE);
    oTExitAngleMaxNumber->SetEnabled(kTRUE);
    oTExitAngleMinNumber->SetEnabled(kTRUE);
  }else{
    oTExitAngle->SetEnabled(kFALSE);
    oTExitAngleMaxNumber->SetEnabled(kFALSE);
    oTExitAngleMinNumber->SetEnabled(kFALSE);
  }
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSim::ToggleForceBExit(){
  if(oForceBeamLikeExit->IsDown()){
    oBExitAngle->SetEnabled(kTRUE);
    oBExitAngleMaxNumber->SetEnabled(kTRUE);
    oBExitAngleMinNumber->SetEnabled(kTRUE);
  }else{
    oBExitAngle->SetEnabled(kFALSE);
    oBExitAngleMaxNumber->SetEnabled(kFALSE);
    oBExitAngleMinNumber->SetEnabled(kFALSE);
  }  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSim::PlotDEDXscale(){
  
	Double_t *xEl, *xNuc;
	Double_t *yEl, *yNuc;
      
	Double_t yMax=0.;
	Double_t yMin=200.;
	
	Int_t nPtsEl;
	Int_t nPtsNuc;
	
	if(ErrPtElVec.size()==0) nPtsEl=2;
	else{
	  nPtsEl=ErrPtElVec.size();
	  if(ErrPtElVec[0][0] != 0.) nPtsEl++;
	  if(ErrPtElVec[ErrPtElVec.size()-1][0] != 1.) nPtsEl++;
	}
	
	if(ErrPtNucVec.size()==0) nPtsNuc=2;
	else{
	  nPtsNuc=ErrPtNucVec.size();
	  if(ErrPtNucVec[0][0] != 0.) nPtsNuc++;
	  if(ErrPtNucVec[ErrPtNucVec.size()-1][0] != 1.) nPtsNuc++;
	}
	
	xEl = new Double_t[nPtsEl];
	yEl = new Double_t[nPtsEl];
	
	xNuc = new Double_t[nPtsNuc];
	yNuc = new Double_t[nPtsNuc];
      
	//points for El stopping
	if(ErrPtElVec.size()==0){
	  xEl[0] = 0.;
	  yEl[0] = 100.;
	  xEl[1] = 1.;
	  yEl[1] = 100.;
	  
	  yMin=100;
	  yMax=100;
	}else{
	  unsigned int start=0;
	  if(ErrPtElVec[0][0] != 0.){
	    xEl[0] = 0.;
	    yEl[0] = ErrPtElVec[0][1];
	    start++;
	  }
	  if(ErrPtElVec[ErrPtElVec.size()-1][0] != 1.){
	    xEl[nPtsEl-1] = 1.;
	    yEl[nPtsEl-1] = ErrPtElVec[ErrPtElVec.size()-1][1];
	  }
	  
	  for(unsigned int i=0; i<ErrPtElVec.size(); i++){
	    xEl[i+start] = ErrPtElVec[i][0];
	    yEl[i+start] = ErrPtElVec[i][1];
	    if(ErrPtElVec[i][1] > yMax) yMax=ErrPtElVec[i][1];
	    if(ErrPtElVec[i][1] < yMin) yMin=ErrPtElVec[i][1];
	  }
	}
	
	
	//points for Nuc stopping
	if(ErrPtNucVec.size()==0){
	  xNuc[0] = 0.;
	  yNuc[0] = 100.;
	  xNuc[1] = 1.;
	  yNuc[1] = 100.;
	  
	  if(yNuc[0] > yMax) yMax=yNuc[0];
	  if(yNuc[0] < yMin) yMin=yNuc[0];
	}else{
	  unsigned int start=0;
	  if(ErrPtNucVec[0][0] != 0.){
	    xNuc[0] = 0.;
	    yNuc[0] = ErrPtNucVec[0][1];
	    start++;
	  }
	  if(ErrPtNucVec[ErrPtNucVec.size()-1][0] != 1.){
	    xNuc[nPtsNuc-1] = 1.;
	    yNuc[nPtsNuc-1] = ErrPtNucVec[ErrPtNucVec.size()-1][1];
	  }
	  
	  for(unsigned int i=0; i<ErrPtNucVec.size(); i++){
	    xNuc[i+start] = ErrPtNucVec[i][0];
	    yNuc[i+start] = ErrPtNucVec[i][1];
	    if(ErrPtNucVec[i][1] > yMax) yMax=ErrPtNucVec[i][1];
	    if(ErrPtNucVec[i][1] < yMin) yMin=ErrPtNucVec[i][1];
	  }
	}
      			
	stoppingCanvas->cd();
	
	delete ErrorGraphEl;
	ErrorGraphEl = new TGraph(nPtsEl,xEl,yEl);
	ErrorGraphEl->SetTitle("relative Error of the Stopping Power");
	ErrorGraphEl->GetHistogram()->SetXTitle("v/c");
	ErrorGraphEl->GetHistogram()->SetYTitle("dE/dx [%]");
	ErrorGraphEl->SetLineColor(2);
	ErrorGraphEl->SetMinimum(yMin-5);
	ErrorGraphEl->SetMaximum(yMax+5);
	ErrorGraphEl->GetXaxis()->SetLimits(-0.05,1.05);
	ErrorGraphEl->Draw("AL*");
	
	
	delete ErrorGraphNuc;
	ErrorGraphNuc = new TGraph(nPtsNuc,xNuc,yNuc);
	ErrorGraphNuc->SetLineColor(4);
	ErrorGraphNuc->SetMinimum(yMin-5);
	ErrorGraphNuc->SetMaximum(yMax+5);
	ErrorGraphNuc->GetXaxis()->SetLimits(-0.05,1.05);
	ErrorGraphNuc->Draw("L*");	
	
	stoppingCanvas->Modified();
	stoppingCanvas->Update();
      
	delete xEl;
	delete yEl;
	delete xNuc;
	delete yNuc;
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSim::AddErrPt(int ElNuc){
  vector<Double_t> aVec;

  if(ElNuc==1){
	aVec.push_back(betaElNumber->GetNumber());
	aVec.push_back(dDEDXElnumber->GetNumber());
      
	for(unsigned int i=0; i<ErrPtElVec.size(); i++){
	  if(ErrPtElVec[i][0]==aVec[0]){
	    char mess[100];
	    sprintf(mess, "Replacing point at v/c=%.2f (El)", aVec[0]);
	    new ShowMessage(gClient->GetRoot(), MainWin,mess);    
	    ErrPtElVec.erase (ErrPtElVec.begin()+i); 
	  }
	}
      
	ErrPtElVec.push_back(aVec);
      
	sort (ErrPtElVec.begin(), ErrPtElVec.end());
      
	uPtElCombo->RemoveAll();
      
	char tmp_char[100];
	for(unsigned int i=0; i<ErrPtElVec.size(); i++){
	  sprintf(tmp_char, "v/c=%.2f, dE/dx=%.2f%%", ErrPtElVec[i][0], ErrPtElVec[i][1]);
	  uPtElCombo->AddEntry(tmp_char, i);
	}
  }else if(ElNuc==2){
	aVec.push_back(betaNucNumber->GetNumber());
	aVec.push_back(dDEDXNucnumber->GetNumber()); 
    
	for(unsigned int i=0; i<ErrPtNucVec.size(); i++){
	  if(ErrPtNucVec[i][0]==aVec[0]){
	    char mess[100];
	    sprintf(mess, "Replacing point at v/c=%.2f (Nuc)", aVec[0]);
	    new ShowMessage(gClient->GetRoot(), MainWin,mess);    
	    ErrPtNucVec.erase (ErrPtNucVec.begin()+i); 
	  }
	}
      
	ErrPtNucVec.push_back(aVec);
      
	sort (ErrPtNucVec.begin(), ErrPtNucVec.end());
      
	uPtNucCombo->RemoveAll();
      
	char tmp_char[100];
	for(unsigned int i=0; i<ErrPtNucVec.size(); i++){
	  sprintf(tmp_char, "v/c=%.2f,dE/dx=%.2f%%", ErrPtNucVec[i][0], ErrPtNucVec[i][1]);
	  uPtNucCombo->AddEntry(tmp_char, i);
	}
  }
  PlotDEDXscale();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSim::RemErrPt(int ElNuc){
  if(ElNuc==1){ //Electronic
    
	Int_t sel=uPtElCombo->GetSelected(); 
    
	if((sel<0) || (ErrPtElVec.size() ==0)) return;  
	
	ErrPtElVec.erase (ErrPtElVec.begin()+sel); 
	
	uPtElCombo->RemoveAll();
      
	char tmp_char[100];
	for(unsigned int i=0; i<ErrPtElVec.size(); i++){
	  sprintf(tmp_char, "v/c=%.2f, dE/dx=%.2f%%", ErrPtElVec[i][0], ErrPtElVec[i][1]);
	  uPtElCombo->AddEntry(tmp_char, i);
	}
  }else if(ElNuc==2){ //Nuclear
	Int_t sel=uPtNucCombo->GetSelected(); 
	
	if((sel<0) || (ErrPtNucVec.size() ==0)) return;  
	
	ErrPtNucVec.erase (ErrPtNucVec.begin()+sel); 
	
	uPtNucCombo->RemoveAll();
      
	char tmp_char[100];
	for(unsigned int i=0; i<ErrPtNucVec.size(); i++){
	  sprintf(tmp_char, "v/c=%.2f, dE/dx=%.2f%%", ErrPtNucVec[i][0], ErrPtNucVec[i][1]);
	  uPtNucCombo->AddEntry(tmp_char, i);
	}
  }
  PlotDEDXscale();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSim::SetOutFile(){
	const char *filetypes[] = {  "ROOT files",    "*.root",
					"All files",     "*",
					0,	       0 };
	 static TString dir(".");
	 TGFileInfo fi;
	 fi.fFileTypes = filetypes;
	 fi.fIniDir    = StrDup(dir);
	 fi.fOverwrite = kFALSE;		//overwrite without asking - I check that myself
	 new TGFileDialog(fClient->GetRoot(), this, kFDSave, &fi);
	 dir = fi.fIniDir;
	 
	 string fname(fi.fFilename);
	 string ending = fname.substr(fname.length() -5,5);
	 if(ending != ".root"){
	   fname.append(".root");
	 }
	 
	 oFileName->SetText(const_cast<char*>(fname.c_str()));
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSim::SetTransferXSecFile(){
  const char *filetypes[] = { 	"All files",     "*",
				0,	       0 };
	 static TString dir(".");
	 TGFileInfo fi;
	 fi.fFileTypes = filetypes;
	 fi.fIniDir    = StrDup(dir);
	 new TGFileDialog(fClient->GetRoot(), this, kFDOpen, &fi);
// 	 cout << fi.fFilename << " is the filename, "<< fi.fFileNamesList->GetSize() << " files selected"<< endl;
	 if(fi.fFilename){
	    string fname(fi.fFilename);
	    TransferXSecFileName->SetText(const_cast<char*>(fname.c_str()));
	 }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSim::TransferXSecInfo(){
  
 new ShowMessage(0, this, (char*) "Provide a file with a table containing the cross section values for the desired reaction. Syntax:\n\n Beam Energy [MeV] <TAB> COM scattering angle [deg] <TAB> Cross-section [mbarn]\n\n The angle is the centre-of-mass angle of the beam-like ejectile, or of the target-like\n recoil if 'Table angle is the CM angle of the: recoil' is chosen (theta_ejectile = 180 - theta_recoil).\n Make sure that in every angular bin in the cross section table the diffrential cross section is\n INTEGRATED over the angular bin.\n\n Lines starting with # and blank lines are ignored. Every energy needs the same angles.\n If the angles end below 180 deg, choose what the cross-section is above the last angle.");

}

// largest angle in a transfer cross-section table (2nd column), -1 if unreadable
double StopSim::TransferTableMaxAngle(const char* file){
  ifstream fi(file);
  if(!fi.good()) return -1;
  string line;
  double maxAngle = -1;
  while(getline(fi, line)){
    line = line.substr(0, line.find('#'));
    istringstream is(line);
    double en, th, xs;
    if(is >> en >> th >> xs) maxAngle = std::max(maxAngle, th);
  }
  return maxAngle;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSim::ShowHelpExtStopping(){
  
 new ShowMessage(0, this, (char*) "Provide a file with a table containing the electronic OR nuclear stopping power for a specific ion-material couple. Syntax:\n\nheader line:\tZ, A of ion, name of Material (as set in the Tab ''Target'')\nexample:\t\tStopping of 12C in Aluminum:\n\t\t6 12 Aluminum\n\ndata:\t\tbeam energy in MeV <Tab> stopping-power in MeV/(mg/cm2)\nexample:\t\tStopping-power at 1 MeV is 0.75 MeV/(mg/cm2)\n\t\t1\t 0.75");

}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSim::ExtStopPower(int i, string fName){
    
  if(i>0){ //Read
    
	 bool buttonPushed=(fName=="");
	 string fileName="";
	
	 if(buttonPushed){ 
	      const char *filetypes[] = {"All files",     "*",
					      0,               0 };
	      static TString dir(".");
	      TGFileInfo fi;
	      fi.fFileTypes = filetypes;
	      fi.fIniDir    = StrDup(dir);
	      new TGFileDialog(fClient->GetRoot(), this, kFDOpen, &fi);
	      if(fi.fFilename) fileName = string(fi.fFilename);
	 }else{
	    //check for file sanity
	    ifstream fi; 
	    fi.open(const_cast<char*>(fName.c_str())); // open file
	    
	    if(!fi.good()){
	      char msg[1024];
	      sprintf(msg, "Couldn't open the following stopping-power file:\n\n%s", const_cast<char*>(fName.c_str()));
	      new ShowMessage(gClient->GetRoot(), MainWin, msg);
	      fi.close();
	      return;
	    }
	   
	    fi.close();
	    fileName=fName;
	 }
	 
	 if(fileName!=""){	    
	    ifstream fs; 
	    
	    fs.open(const_cast<char*>(fileName.c_str())); // data file
	    
	    string OneLine;
	    
	    //read first line
	    getline(fs, OneLine);
	    while(!fs.eof() && OneLine.substr(0,1) == "#"){ //drop comment lines
	      getline(fs, OneLine);
	    }
	    istringstream isst;
	    isst.clear();
	    isst.str(OneLine);
	    
	    //Read the first line as two integers and a string
	    Int_t pZ, pA;
	    string mat;
	    isst >> pZ >> pA >> mat;
	    isst.clear();
	    
	    string entry;
	    entry=stringify(pA) + ELU[pZ] + " in " + mat;
	        
	    
	    if(i==1){	      
	      int pos= extElCombo->GetNumberOfEntries();	    
	      extElCombo->AddEntry(const_cast<char*>(entry.c_str()), pos);
	      extElCombo->Select(pos);
	      ExtElStopPowerText.push_back(entry);
	      ExtElStopPowerFiles.push_back(fileName);
	    }else{
	      int pos= extNucCombo->GetNumberOfEntries();	    
	      extNucCombo->AddEntry(const_cast<char*>(entry.c_str()), pos);
	      extNucCombo->Select(pos);
	      ExtNucStopPowerText.push_back(entry);
	      ExtNucStopPowerFiles.push_back(fileName);
	    }
	 }
  }else{  //remove
    if(i==-1){ //from electronic stopping power file list
      
      int sel=extElCombo->GetSelected();
      if((sel==-1) | (sel>=int(ExtElStopPowerText.size()))) return;
      ExtElStopPowerText.erase(ExtElStopPowerText.begin() + sel);
      ExtElStopPowerFiles.erase(ExtElStopPowerFiles.begin() + sel);
      extElCombo->RemoveAll();
      for(unsigned int j=0; j<ExtElStopPowerText.size(); j++) extElCombo->AddEntry(const_cast<char*>(ExtElStopPowerText[j].c_str()), j);
      if(ExtElStopPowerText.size()) extElCombo->Select(ExtElStopPowerText.size()-1);
      
    }else{ //from nuclear stopping power file list
            
      int sel=extNucCombo->GetSelected();
      if((sel==-1) | (sel>=int(ExtNucStopPowerText.size()))) return;
      ExtNucStopPowerText.erase(ExtNucStopPowerText.begin() + sel);
      ExtNucStopPowerFiles.erase(ExtNucStopPowerFiles.begin() + sel);
      extNucCombo->RemoveAll();
      for(unsigned int j=0; j<ExtNucStopPowerText.size(); j++) extNucCombo->AddEntry(const_cast<char*>(ExtNucStopPowerText[j].c_str()), j);
      if(ExtNucStopPowerText.size()) extNucCombo->Select(ExtNucStopPowerText.size()-1);
      
    }
  }
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSim::SaveMacro(){
    if (!SetupMacro()) return;
    
    
    const char *filetypes[] = { "Macro Files",     "*.mac",
					0,	       0 };
    static TString dir(".");
	 TGFileInfo fi;
	 fi.fFileTypes = filetypes;
	 fi.fIniDir    = StrDup(dir);
	 fi.fOverwrite = kFALSE;		//overwrite without asking - I check that myself
	 new TGFileDialog(fClient->GetRoot(), this, kFDSave, &fi);
	 dir = fi.fIniDir;
	 
	 if(!fi.fFilename) return;
	 string fname(fi.fFilename);
	 string ending = fname.substr(fname.length() -4,4);
	 if(ending != ".mac"){
	   fname.append(".mac");
	 }
	     
    ofstream of(const_cast<char*>(fname.c_str()), ios::out); // output file

 of << macro << endl;
 of.close();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSim::MaterialListKey(TGFrame*, UInt_t keysym, UInt_t){
  // Open material list + a letter: highlight the next material starting with
  // it (either case; again = the next one), Return or a click takes it.
  // ROOT's own search is case sensitive and does not move the selection.
  if(keysym > 255 || !isalpha((int)keysym)) return;
  TGFrame *sender = (TGFrame*) gTQSender;
  TGListBox *lb = 0;
  for(int i=0; i<nLayers && !lb; i++)
    if(TmatCombo[i]->GetListBox()->GetContainer()==sender) lb = TmatCombo[i]->GetListBox();
  if(!lb && UserMatCombo && UserMatCombo->GetListBox()->GetContainer()==sender) lb = UserMatCombo->GetListBox();
  if(!lb) return;
  
  // entries in display order
  vector<pair<int,string> > entries;
  TIter next(((TGCompositeFrame*)lb->GetContainer())->GetList());
  while(TGFrameElement *el = (TGFrameElement*) next()){
    TGTextLBEntry *e = dynamic_cast<TGTextLBEntry*>(el->fFrame);
    if(e) entries.push_back(make_pair(e->EntryId(), string(e->GetText()->GetString())));
  }
  int n = entries.size(), cur = -1, sel = lb->GetSelected();
  for(int k=0; k<n; k++) if(entries[k].first == sel) cur = k;
  const char c = toupper((int)keysym);
  for(int step=1; step<=n; step++){
    const pair<int,string> &e = entries[(cur+step+n)%n];
    if(!e.second.empty() && toupper((unsigned char)e.second[0]) == c){
      lb->Select(e.first);
      lb->SetTopEntry(e.first);
      return;
    }
  }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSim::DrawTarget(){
  // Top view of the target as StopSim builds it (StopSimDetectorConstruction):
  // beam along +z (to the right), x upwards, y out of the screen. The layers
  // are a stack of square slabs whose normal is (x,z) = (-sin rot, cos rot);
  // layer 1 is hit first. Thin layers are drawn thicker than they are
  // (marked in the drawing); the legend gives the real thicknesses.
  if(!TargetDrawReady || nLayers<1) return;
  const Double_t rot = TrotLabelNumber->GetNumber();
  
  // total thickness, under the layer rows
  if(TtotalLabel){
    Double_t mg=0, um=0;
    for(int i=0; i<nLayers; i++){ mg += LayerMgcm2(i); um += LayerUm(i); }
    char tb[300];
    int n = sprintf(tb, "Total: %.4g mg/cm2 = %.4g um", mg, um);
    if(fabs(rot) < 90. && fabs(rot) > 1e-9){
      Double_t cr = cos(rot*TMath::Pi()/180.);
      sprintf(tb+n, "\nAlong beam: %.4g mg/cm2 = %.4g um", mg/cr, um/cr);   // 2nd line: one line overflows
    }
    TtotalLabel->SetText(tb);
    tSetupFrame->Layout();   // the row's height changes with the 2nd line
  }
  
  TCanvas *c = TdrawECanvas->GetCanvas();
  if(!c) return;
  TVirtualPad *oldPad = gPad;
  c->cd();
  c->Clear();
  c->SetFillColor(kWhite);
  c->SetBorderMode(0);
  const Double_t W = c->GetWw(), H = c->GetWh();
  c->Range(0, 0, W, H);          // drawing in pixels: angles look right
  
  auto keep = [](TObject *o){ o->SetBit(kCanDelete); };
  auto text = [&](Double_t x, Double_t y, const char *t, Int_t align=12, Int_t col=kBlack){
    TLatex *l = new TLatex(x, y, t); keep(l);
    l->SetTextFont(43); l->SetTextSize(UIS(10)); l->SetTextAlign(align); l->SetTextColor(col);
    l->Draw();
  };
  
  if(!(fabs(rot) < 90.)){
    text(W/2, H/2, "Rotation must be between -90 and 90 deg", 22, kRed+1);
    c->Modified(); c->Update(); if(oldPad) oldPad->cd();
    return;
  }
  
  // layers: thickness in um from mg/cm2 and density
  vector<Double_t> tUm(nLayers);
  Double_t totalUm = 0;
  for(int i=0; i<nLayers; i++){
    tUm[i] = LayerUm(i);
    totalUm += tUm[i];
  }
  
  // Output tab: unexcited ions are not tracked from layer killFrom on
  // (only written with Coulex or transfer on); those layers are hatched
  int killFrom = 0;
  if(oKillTrackCombo && (pUseCLX->IsDown() || pUseTransfer->IsDown())){
    if(oKillTrackCombo->GetSelected()==1) killFrom = 2;
    else if(oKillTrackCombo->GetSelected()==2) killFrom = 3;
  }
  if(killFrom > nLayers) killFrom = 0;
  
  // model coordinates in mm: (z, x), target centre at the origin
  const Double_t S = TargetSizeMm(rot), h = S/2.;
  const Double_t r = rot*TMath::Pi()/180.;
  const Double_t nz = cos(r), nx = -sin(r);      // layer normal
  const Double_t uz = sin(r), ux = cos(r);       // along the face
  // drawn thicknesses: to scale if the stack is at least 12% of the width,
  // otherwise scaled up to that, with a minimum per layer
  const Double_t minDrawn = 0.015*S, wanted = 0.12*S;
  vector<Double_t> d(nLayers);
  Double_t k = (totalUm/1000. >= wanted || totalUm <= 0) ? 1. : wanted/(totalUm/1000.);
  bool enlarged = false;
  Double_t T = 0;
  for(int i=0; i<nLayers; i++){
    d[i] = tUm[i]/1000.*k;
    if(d[i] < minDrawn){ d[i] = minDrawn; enlarged = true; }
    T += d[i];
  }
  
  // bounding box of target and beam spot, plus room for the incoming beam
  Double_t halfX, sigX, halfY, sigY;
  BeamSpotMm(halfX, sigX, halfY, sigY);
  const Double_t beamOuter = halfX + 3*sigX;     // beam band drawn to +-(half + 3 sigma)
  Double_t zmin=1e30, zmax=-1e30, xmin=1e30, xmax=-1e30;
  for(Double_t a : {-T/2, T/2}) for(Double_t b : {-h, h}){
    Double_t z = a*nz + b*uz, x = a*nx + b*ux;
    zmin=min(zmin,z); zmax=max(zmax,z); xmin=min(xmin,x); xmax=max(xmax,x);
  }
  xmin = min(xmin, -beamOuter); xmax = max(xmax, beamOuter);
  const Double_t span = max(zmax-zmin, xmax-xmin);
  const Double_t zlo = zmin - 0.55*span, zhi = zmax + 0.2*span;
  
  // drawing area: left part of the canvas; legend on the right
  // (a text line at the top and one at the bottom)
  const Double_t pad = UIS(5), band = UIS(14), areaW = 0.5*W - 2*pad, areaH = H - 2*pad - 2*band;
  const Double_t sc = min(areaW/(zhi-zlo), areaH/(xmax-xmin));
  const Double_t cx = pad + (0 - zlo)*sc;        // pixel position of the target centre
  const Double_t cy = H/2. - (xmax+xmin)/2.*sc;
  auto px = [&](Double_t z){ return cx + z*sc; };
  auto py = [&](Double_t x){ return cy + x*sc; };
  
  // beam spot band (behind the target) and beam axis
  if(beamOuter > 0){
    Double_t bx[4] = {px(zlo), px(zhi), px(zhi), px(zlo)};
    Double_t by[4] = {py(-beamOuter), py(-beamOuter), py(beamOuter), py(beamOuter)};
    TPolyLine *band = new TPolyLine(4, bx, by); keep(band);
    band->SetFillColor(TColor::GetColor("#dbe9f6")); band->Draw("f");
    if(halfX > 0){
      Double_t ix[4] = {px(zlo), px(zhi), px(zhi), px(zlo)};
      Double_t iy[4] = {py(-halfX), py(-halfX), py(halfX), py(halfX)};
      TPolyLine *core = new TPolyLine(4, ix, iy); keep(core);
      core->SetFillColor(TColor::GetColor("#b4d2ee")); core->Draw("f");
    }
  }
  TLine *axis = new TLine(px(zlo), py(0), px(zhi), py(0)); keep(axis);
  axis->SetLineStyle(2); axis->SetLineColor(kGray+1); axis->Draw();
  
  // layers
  static const char *colours[5] = {"#4477aa", "#ee6677", "#228833", "#ccbb44", "#aa3377"};
  Double_t a0 = -T/2;
  for(int i=0; i<nLayers; i++){
    Double_t a1 = a0 + d[i];
    Double_t lz[5], lx[5];
    Double_t aa[4] = {a0, a1, a1, a0}, bb[4] = {-h, -h, h, h};
    for(int j=0; j<4; j++){ lz[j] = px(aa[j]*nz + bb[j]*uz); lx[j] = py(aa[j]*nx + bb[j]*ux); }
    lz[4] = lz[0]; lx[4] = lx[0];
    TPolyLine *fill = new TPolyLine(5, lz, lx); keep(fill);
    fill->SetFillColor(TColor::GetColor(colours[i%5])); fill->Draw("f");
    if(killFrom && i+1 >= killFrom){
      TPolyLine *hatch = new TPolyLine(5, lz, lx); keep(hatch);
      hatch->SetFillColor(kGray+3); hatch->SetFillStyle(3354); hatch->Draw("f");
    }
    TPolyLine *edge = new TPolyLine(5, lz, lx); keep(edge);
    edge->SetLineColor(kGray+3); edge->SetLineWidth(1); edge->Draw();
    a0 = a1;
  }
  
  // incoming beam arrow, up to where the beam axis meets the front face
  const Double_t zFront = (-T/2)/nz;            // a = z*nz along x=0
  TArrow *arrow = new TArrow(px(zlo)+UIS(4), py(0), px(zFront)-UIS(3), py(0), 0.012, "|>"); keep(arrow);
  arrow->SetLineColor(kRed+1); arrow->SetFillColor(kRed+1); arrow->SetLineWidth(2); arrow->Draw();
  text(px(zlo)+UIS(4), py(0)+UIS(4), "beam", 11, kRed+1);
  
  // header and notes
  char buf[300];
  sprintf(buf, "Top view, rotation %g#circ", rot);
  text(pad, H-pad, buf, 13);
  if(k > 1.0001 || enlarged) text(pad, pad, "layer thickness not to scale", 11, kGray+2);
  else text(pad, pad, "to scale", 11, kGray+2);
  // axes: z (beam) to the right, x up
  {
    const Double_t ax = 0.5*W - UIS(22), ay = pad + UIS(3), al = UIS(14);
    TArrow *az = new TArrow(ax, ay, ax+al, ay, 0.008, "|>"); keep(az);
    TArrow *axx = new TArrow(ax, ay, ax, ay+al, 0.008, "|>"); keep(axx);
    for(TArrow *a : {az, axx}){ a->SetLineColor(kGray+2); a->SetFillColor(kGray+2); a->Draw(); }
    text(ax+al+UIS(2), ay, "z", 12, kGray+2);
    text(ax+UIS(3), ay+al, "x", 13, kGray+2);
  }
  
  // legend
  const Double_t lx0 = 0.52*W, line = UIS(13);
  Double_t ly = H - pad;
  sprintf(buf, "Target %.3g #times %.3g mm", S, S);
  text(lx0, ly, buf, 13); ly -= line;
  if(beamOuter > 0){
    sprintf(buf, "Beam spot x: #pm%.3g mm, #sigma %.3g mm", halfX, sigX);
    text(lx0, ly, buf, 13, kAzure+2); ly -= line;
  }
  for(int i=0; i<nLayers; i++){
    TBox *sw = new TBox(lx0, ly-UIS(9), lx0+UIS(9), ly); keep(sw);
    sw->SetFillColor(TColor::GetColor(colours[i%5])); sw->SetLineColor(kGray+3); sw->Draw("l");
    if(killFrom && i+1 >= killFrom){
      TBox *hb = new TBox(lx0, ly-UIS(9), lx0+UIS(9), ly); keep(hb);
      hb->SetFillColor(kGray+3); hb->SetFillStyle(3354); hb->SetLineColor(kGray+3); hb->Draw();
    }
    int m = TmatCombo[i]->GetSelected();
    const char *name = (m>=0 && m<(int)Materials.size()) ? Materials[m].name.c_str() : "?";
    Double_t um = tUm[i];
    if(um >= 1000) sprintf(buf, "%i  %s  %g mg/cm^{2} = %.4g mm", i+1, name, LayerMgcm2(i), um/1000.);
    else sprintf(buf, "%i  %s  %g mg/cm^{2} = %.4g #mum", i+1, name, LayerMgcm2(i), um);
    text(lx0+UIS(13), ly, buf, 13);
    ly -= line;
  }
  if(killFrom){
    sprintf(buf, "hatched: unexcited ions not tracked (Output tab)");
    text(lx0, ly, buf, 13, kGray+2);
  }
  
  c->Modified();
  c->Update();
  if(oldPad) oldPad->cd();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSim::BeamSpotMm(Double_t &halfX, Double_t &sigX, Double_t &halfY, Double_t &sigY){
  // beam spot of the "spatially extended beam" in mm (0 for a pencil beam):
  // GPS spreads it uniformly over +-half (circle: over the disc of radius
  // half, returned in both) and adds a Gaussian of width sigma
  auto toMm = [](TGComboBox *unit){
    if(unit->GetSelected()==0) return 0.001;	//unit=um
    else if(unit->GetSelected()==2) return 10.;	//unit=cm
    return 1.;					//unit=mm
  };
  halfX=sigX=halfY=sigY=0;
  if(!BSizeCheck->IsDown()) return;
  halfX = BWidthXNumber->GetNumber()*toMm(BWidthXUnit);
  sigX  = BSigmaXNumber->GetNumber()*toMm(BSigmaXUnit);
  halfY = SpotIsCircle() ? halfX : BWidthYNumber->GetNumber()*toMm(BWidthYUnit);   // circle: the radius
  sigY  = BSigmaYNumber->GetNumber()*toMm(BSigmaYUnit);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

Double_t StopSim::TargetSizeMm(Double_t rotY){
  // side length of the (square) target that StopSim is given
  if(!BSizeCheck->IsDown()) return 10.;
  Double_t halfX, sigX, halfY, sigY;
  BeamSpotMm(halfX, sigX, halfY, sigY);
  Double_t WX=2*(halfX + 7*sigX);
  Double_t WY=2*(halfY + 7*sigY);
  // the rotation around Y shortens the target's extent in x by cos(rotY)
  return max(10., 1.5*max(WX, WY)/fabs(cos(rotY*TMath::Pi()/180.)));
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

Double_t StopSim::BeamEnergyMeV(){
  // MeV/u: times the mass number
  Double_t E = BEnNumber->GetNumber();
  if(BEnUnit->GetSelected()==1) E *= int(BAnumber->GetNumber());
  return E;
}

Double_t StopSim::BeamSigmaMeV(){
  // width of the Gaussian energy distribution; % of the beam energy
  Double_t v = BEnSigmaNumber->GetNumber();
  if(BEnSigmaUnit->GetSelected()==1) return v*int(BAnumber->GetNumber());
  if(BEnSigmaUnit->GetSelected()==2) return v*BeamEnergyMeV()/100.;
  return v;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

bool StopSim::SetupMacro(){
  // beam checks (the number limits only act on the arrow buttons, not on typing)
  {
    string bad;
    int Z = int(BZnumber->GetNumber()), A = int(BAnumber->GetNumber());
    if(Z < 1 || A < 1) bad = "The beam needs Z and A of at least 1.";
    else if(Z > A) bad = "The beam has Z larger than A.";
    else if(!(BEnNumber->GetNumber() > 0)) bad = "The beam energy must be larger than 0.";
    else if(BEnGaussCheck->IsDown() && !(BEnSigmaNumber->GetNumber() >= 0)) bad = "The width of the beam energy must not be negative.";
    else if(BSizeCheck->IsDown() && !(BWidthXNumber->GetNumber() >= 0 && BSigmaXNumber->GetNumber() >= 0 &&
                                      (SpotIsCircle() || BWidthYNumber->GetNumber() >= 0) && BSigmaYNumber->GetNumber() >= 0))
      bad = "The beam spot radius / half widths and sigmas must not be negative.";
    else if(!BreacCheck->IsDown() && Bprimnumber->GetNumber() < 1) bad = "The number of primary ions must be at least 1.";
    else if(BreacCheck->IsDown() && BcapEvCheck->IsDown() && BcapEvNumber->GetNumber() < 1) bad = "The cap on beam ions must be at least 1.";
    else if(BreacCheck->IsDown() && BcapTimeCheck->IsDown() && !(MaxTimeSeconds() > 0)) bad = "The time cap must be larger than 0.";
    else if(BreacCheck->IsDown() && BreacNumber->GetNumber() < 1) bad = "The number of recorded reactions to stop after must be at least 1.";
    if(!bad.empty()){
      bad = "Beam tab: " + bad;
      new ShowMessage(gClient->GetRoot(), MainWin, const_cast<char*>(bad.c_str()));
      return false;
    }
  }
  
  
  macro.clear();
  char tmp[500];
  

  macro.append("##################################\n");
  macro.append("####       Target Setup	###\n");
  macro.append("##################################\n");

  if(Materials.size()>NoPreDefMat)  macro.append("\n### User-defined Materials:\n");
  
  for(unsigned int i=NoPreDefMat; i<Materials.size(); i++){
    // %.10g: a gas density like 1.66e-7 g/cm3 must not be rounded to 0.000000
    if(Materials[i].IsGas) sprintf(tmp, "/geometry/material/add %s %s %.10g gas %.10g %.10g\n", const_cast<char*>(Materials[i].name.c_str()), const_cast<char*>(Materials[i].form.c_str()), Materials[i].dens, Materials[i].temp, Materials[i].pres);
    else sprintf(tmp, "/geometry/material/add %s %s %.10g\n", const_cast<char*>(Materials[i].name.c_str()), const_cast<char*>(Materials[i].form.c_str()), Materials[i].dens);    
    macro.append(tmp);
  }
  macro.append("\n");
  
  //check the target before writing it
  Double_t rotY = TrotLabelNumber->GetNumber();
  if(!(fabs(rotY) < 90.)){
    new ShowMessage(gClient->GetRoot(), MainWin, (char*) "The target rotation must be between -90 and 90 deg.\nFor the beam to enter through the last layer, reverse the layer order instead.");
    return false;
  }
  for(int i=0; i<nLayers; i++){
    if(!(TthickNumber[i]->GetNumber() > 0)){
      char msg[200];
      sprintf(msg, "Layer %i has no thickness. Give it a thickness above 0,\nor reduce the number of layers.", i+1);
      new ShowMessage(gClient->GetRoot(), MainWin, msg);
      return false;
    }
  }
  
  //proper transversal size of the target:
  if(BSizeCheck->IsDown()){
	sprintf(tmp, "/StopSim/target/setTargetSize %f mm\n", TargetSizeMm(rotY));
	macro.append(tmp);
  }else  macro.append("/StopSim/target/setTargetSize 10. mm\n");
  
  sprintf(tmp, "/StopSim/target/setLayerNumber %i\n", nLayers);
  macro.append(tmp);
  
  for(int i=0; i<nLayers; i++){
	sprintf(tmp, "/StopSim/target/setMat%i %s\n", i+1, const_cast<char*>(Materials[TmatCombo[i]->GetSelected()].name.c_str()));
	macro.append(tmp);
	sprintf(tmp, "/StopSim/target/setThickness%i %.10g %s\n", i+1, LayerUm(i), "micrometer");
	macro.append(tmp);
  }
  
  sprintf(tmp, "/StopSim/target/setTargetRotY %f deg\n", rotY);
  macro.append(tmp);
  
  macro.append(TcenterCheck->IsDown() ? "/StopSim/target/CenterAtOrigin true\n" : "/StopSim/target/CenterAtOrigin false\n");
  
  macro.append("\n\n");
  macro.append("##################################\n");
  macro.append("####       Physics Setup       ###\n");
  macro.append("##################################\n");
  
  if(pUseCLX->IsDown())macro.append("/StopSim/phys/SelectPhysics coulex\n");
	
  if(pUseTransfer->IsDown())macro.append("/StopSim/phys/SelectPhysics transfer\n");
	
  if((!pUseCLX->IsDown()) && (!pUseTransfer->IsDown())) macro.append("/StopSim/phys/SelectPhysics noExc\n");
  
  sprintf(tmp, "\n\n");
  
  if(int(RunThreadsNumber->GetNumber()) > 0){	// before /run/initialize; 0 = all threads (StopSim's default)
    sprintf(tmp, "/run/numberOfThreads %i\n", int(RunThreadsNumber->GetNumber()));
    macro.append(tmp);
  }
  macro.append("/run/initialize\n");
  
  
  if(pUseCLX->IsDown()){	//CLX active
	macro.append("\n\n");
	macro.append("##################################\n");
	macro.append("####       Coulex Setup       ###\n");
	macro.append("##################################\n");
	
	sprintf(tmp, "/StopSim/coulex/setEBinWidth %f MeV\n", pCLXBinningNumber->GetNumber());
	macro.append(tmp);
	
	// highest beam energy: beam energy + 2 bins (+ 7 sigma for a Gaussian)
	Double_t Emax = BeamEnergyMeV() + 2*pCLXBinningNumber->GetNumber();
	if(BEnGaussCheck->IsDown()) Emax += 7*BeamSigmaMeV();
    
	if(oUseTarget->IsDown()){
	  //target excitation
	  sprintf(tmp, "/StopSim/coulex/TargetExcitation 1 \n");
	  macro.append(tmp);
	}else{
	  //projectile excitation
	  sprintf(tmp, "/StopSim/coulex/TargetExcitation 0 \n");
	  macro.append(tmp);
	}
    
	sprintf(tmp, "/StopSim/coulex/MaxE %f MeV\n", Emax);
	macro.append(tmp);
	macro.append("/StopSim/coulex/setGsEn 0 MeV\n");
	sprintf(tmp, "/StopSim/coulex/setExEn %f keV\n", pCLXexENumber->GetNumber());
	macro.append(tmp);
	sprintf(tmp, "/StopSim/coulex/setJ0 %i\n", int(pCLXgsJNumber->GetNumber()));
	macro.append(tmp);
	sprintf(tmp, "/StopSim/coulex/setJ1 %i\n", int(pCLXexJNumber->GetNumber()));
	macro.append(tmp);
	if(pCLXgsPNumber->GetSelected()==0) macro.append("/StopSim/coulex/setP0 -\n");
	else if(pCLXgsPNumber->GetSelected()==1) macro.append("/StopSim/coulex/setP0 +\n");		
	if(pCLXexPNumber->GetSelected()==0) macro.append("/StopSim/coulex/setP1 -\n");
	else if(pCLXexPNumber->GetSelected()==1) macro.append("/StopSim/coulex/setP1 +\n");
	
	sprintf(tmp, "/StopSim/coulex/setLambda %i\n", int(pCLXtransLNumber->GetNumber()));
	macro.append(tmp);
	
	sprintf(tmp, "/StopSim/coulex/setM12 %f\n", pCLXtransM12Number->GetNumber());
	macro.append(tmp);
	
	sprintf(tmp, "/StopSim/coulex/setM22 %f\n", pCLXtransM22Number->GetNumber());
	macro.append(tmp);
	
	sprintf(tmp, "/StopSim/coulex/setEnhance %f\n", pCLXenhanceNumber->GetNumber());
	macro.append(tmp);	
	sprintf(tmp, "/StopSim/coulex/maxThetaCOM %f\n", pCLXmaxThetaCOMNumber->GetNumber());
	macro.append(tmp);	
	sprintf(tmp, "/StopSim/coulex/angleBinning %f\n", pCLXangleBinningNumber->GetNumber());
	macro.append(tmp);
	
	double EnCLX=pCLXmaxEnergyClxNumber->GetNumber();
	if(ClxEnUnit->GetSelected()==1) EnCLX*=int(BAnumber->GetNumber()); //Unit MeV/u, if entry '0' is selected->Unit MeV
	sprintf(tmp, "/StopSim/coulex/maxEnergyClx %f\n", EnCLX);
	macro.append(tmp);
	double EnDWEIKO=pCLXminEnergyDweikoNumber->GetNumber();
	if(EnDWEIKO>EnCLX){
	  new ShowMessage(gClient->GetRoot(), MainWin, (char*) "Minimum energy for DWEIKO cross sections must be SMALLER\n than the maximum energy for CLX cross sections");
	  return false;
	}
	if(DweikoEnUnit->GetSelected()==1) EnDWEIKO*=int(BAnumber->GetNumber()); //Unit MeV/u, if entry '0' is selected->Unit MeV
	sprintf(tmp, "/StopSim/coulex/minEnergyDweiko %f\n", EnDWEIKO);
	macro.append(tmp);
	if(oSafeCoulexClx->IsDown()) macro.append("/StopSim/coulex/SafeCoulexClx true\n");
	else  macro.append("/StopSim/coulex/SafeCoulexClx false\n");
	if(oSafeCoulexDweiko->IsDown()) macro.append("/StopSim/coulex/SafeCoulexDweiko true\n");
	else  macro.append("/StopSim/coulex/SafeCoulexDweiko false\n");
  }
  
  if(pUseTransfer->IsDown()){	//Transfer active
	macro.append("\n\n");
	macro.append("##################################\n");
	macro.append("####       Transfer Setup      ###\n");
	macro.append("##################################\n");
	
	sprintf(tmp, "/StopSim/Transfer/setExEn %f keV\n", pTransferexENumber->GetNumber());
	macro.append(tmp);
	
	macro.append("/StopSim/Transfer/setGsEn 0 MeV\n");
	
	sprintf(tmp, "/StopSim/Transfer/targetZ %i\n", int(pTransferT_Z_number->GetNumber()));
	macro.append(tmp);
	
	sprintf(tmp, "/StopSim/Transfer/targetA %i\n", int(pTransferT_A_number->GetNumber()));
	macro.append(tmp);
	
	sprintf(tmp, "/StopSim/Transfer/recoilZ %i\n", int(pTransferTrecoil_Z_number->GetNumber()));
	macro.append(tmp);
	
	sprintf(tmp, "/StopSim/Transfer/recoilA %i\n", int(pTransferTrecoil_A_number->GetNumber()));
	macro.append(tmp);
	
	sprintf(tmp, "/StopSim/Transfer/beamZ %i\n", int(BZnumber->GetNumber()));
	macro.append(tmp);
	
	sprintf(tmp, "/StopSim/Transfer/beamA %i\n", int(BAnumber->GetNumber()));
	macro.append(tmp);	
	
	sprintf(tmp, "/StopSim/Transfer/setEnhance %f\n", pTransferEnhanceNumber->GetNumber());
	macro.append(tmp);
	
	sprintf(tmp, "/StopSim/Transfer/setTableFile %s\n", TransferXSecFileName->GetText());
	macro.append(tmp);
	macro.append(pTransferTableAngleCombo->GetSelected() == 1 ? "/StopSim/Transfer/tableAngle recoil\n"
	                                                         : "/StopSim/Transfer/tableAngle ejectile\n");
	
	// a table whose angles end below 180 deg needs an explicit choice for the angles above
	{
	  double maxAngle = TransferTableMaxAngle(TransferXSecFileName->GetText());
	  int above = pTransferAboveMaxCombo->GetSelected();
	  if(maxAngle >= 0 && maxAngle < 180 && above != 1 && above != 2){
	    char msg[700];
	    sprintf(msg, "The transfer cross-section table ends at theta_cm = %g deg,\n"
	                 "but theta_cm is sampled over 0-180 deg.\n\n"
	                 "Choose what the cross-section is above %g deg\n"
	                 "(Physics tab, transfer section, 'Above the table's last angle'):\n\n"
	                 "  cross-section 0 : no reactions above %g deg\n"
	                 "  last value : the %g deg value continues up to 180 deg", maxAngle, maxAngle, maxAngle, maxAngle);
	    new ShowMessage(gClient->GetRoot(), MainWin, msg);
	    return false;
	  }
	  if(above == 1) macro.append("/StopSim/Transfer/aboveMaxAngle zero\n");
	  else if(above == 2) macro.append("/StopSim/Transfer/aboveMaxAngle last\n");
	}
  }
  
  macro.append("\n\n");
  macro.append("##################################\n");
  macro.append("####     File Output Setup     ###\n");
  macro.append("##################################\n");
  
  sprintf(tmp, "/StopSim/histo/fileName %s\n", oFileName->GetText());
  macro.append(tmp);
  
  sprintf(tmp, "/StopSim/histo/setTRes %f picosecond\n", oTResNumber->GetNumber());
  macro.append(tmp);
  
  if(oUseTarget->IsDown()){
	  //track target-like ion
	  sprintf(tmp, "/StopSim/histo/TrackBeamLike false\n");
	  macro.append(tmp);
  }else{
	  //track beam-like ion
	  sprintf(tmp, "/StopSim/histo/TrackBeamLike true\n");
	  macro.append(tmp);
  }
	
  
  if(pUseCLX->IsDown() || pUseTransfer->IsDown()){	//CLX or tranfer active
	if(oForceExc->IsDown()) macro.append("/StopSim/histo/ForceExcitation true\n");
	else  macro.append("/StopSim/histo/ForceExcitation false\n");
	
	if(oKillTrackCombo->GetSelected()==0){
	  macro.append("/StopSim/histo/KillInLayer2 false\n");
	  macro.append("/StopSim/histo/KillInLayer3 false\n");
	}else if(oKillTrackCombo->GetSelected()==1){
	  macro.append("/StopSim/histo/KillInLayer2 true\n");
	  macro.append("/StopSim/histo/KillInLayer3 true\n");
	}else if(oKillTrackCombo->GetSelected()==2){
	  macro.append("/StopSim/histo/KillInLayer2 false\n");
	  macro.append("/StopSim/histo/KillInLayer3 true\n");
	}
	if(oForceTargetLikeExit->IsDown()){
	  macro.append("/StopSim/histo/ForceTargetLikeExit true\n");
	  if(oTExitAngle->IsDown()){
	    sprintf(tmp, "/StopSim/histo/TLikeMinTheta %f degree\n", oTExitAngleMinNumber->GetNumber());
	    macro.append(tmp);
	    sprintf(tmp, "/StopSim/histo/TLikeMaxTheta %f degree\n", oTExitAngleMaxNumber->GetNumber());
	    macro.append(tmp);
	  }
	}
	else  macro.append("/StopSim/histo/ForceTargetLikeExit false\n");
	
	if(oForceBeamLikeExit->IsDown()){
	  macro.append("/StopSim/histo/ForceBeamLikeExit true\n");
	  if(oBExitAngle->IsDown()){
	    sprintf(tmp, "/StopSim/histo/BLikeMinTheta %f degree\n", oBExitAngleMinNumber->GetNumber());
	    macro.append(tmp);
	    sprintf(tmp, "/StopSim/histo/BLikeMaxTheta %f degree\n", oBExitAngleMaxNumber->GetNumber());
	    macro.append(tmp);
	  }
	}
	else  macro.append("/StopSim/histo/ForceBeamLikeExit false\n");
	
  }
  
  if(ExtElStopPowerFiles.size()){
    
    macro.append("\n\n");
    macro.append("##################################\n");
    macro.append("####    external El. dE/dx     ###\n");
    macro.append("##################################\n");  
    
    for(unsigned int i=0; i<ExtElStopPowerFiles.size(); i++){
      sprintf(tmp, "# %s\n", const_cast<char*>(ExtElStopPowerText[i].c_str()));
      macro.append(tmp);	
      sprintf(tmp, "/StopSim/ScaleElDEDX/ReadTable %s\n", const_cast<char*>(ExtElStopPowerFiles[i].c_str()));
      macro.append(tmp);	
    }    
  }
  
  if(ExtNucStopPowerFiles.size()){
    
    macro.append("\n\n");
    macro.append("##################################\n");
    macro.append("####   external Nucl. dE/dx    ###\n");
    macro.append("##################################\n");  
    
    for(unsigned int i=0; i<ExtNucStopPowerFiles.size(); i++){
      sprintf(tmp, "# %s\n", const_cast<char*>(ExtNucStopPowerText[i].c_str()));
      macro.append(tmp);	
      sprintf(tmp, "/StopSim/ScaleNucDEDX/ReadTable %s\n", const_cast<char*>(ExtNucStopPowerFiles[i].c_str()));
      macro.append(tmp);	
    }    
  }  
  
  if(ErrPtElVec.size()){
    macro.append("\n\n");
    macro.append("##################################\n");
    macro.append("#### dE/dx Scaling: El. stop.  ###\n");
    macro.append("##################################\n");  

    for(unsigned int i=0; i<ErrPtElVec.size(); i++){
      sprintf(tmp, "/StopSim/ScaleElDEDX/AddPoint %f %f\n", ErrPtElVec[i][0], ErrPtElVec[i][1]);
      macro.append(tmp);	
    }
    macro.append("/StopSim/ScaleElDEDX/Scale true\n");
  }
  
  
  if(ErrPtNucVec.size()){
    macro.append("\n\n");
    macro.append("##################################\n");
    macro.append("#### dE/dx Scaling: Nuc. stop. ###\n");
    macro.append("##################################\n");  

    for(unsigned int i=0; i<ErrPtNucVec.size(); i++){
      sprintf(tmp, "/StopSim/ScaleNucDEDX/AddPoint %f %f\n", ErrPtNucVec[i][0], ErrPtNucVec[i][1]);
      macro.append(tmp);	
    }
    macro.append("/StopSim/ScaleNucDEDX/Scale true\n");
  }
  
  macro.append("\n\n");
  macro.append("##################################\n");
  macro.append("####    Screen Output Setup    ###\n");
  macro.append("##################################\n");
  
  macro.append("/run/verbose 0\n");
  macro.append("/event/verbose 0\n");
  macro.append("/tracking/verbose 0\n");
  macro.append("/control/verbose 0\n");
  macro.append("/process/verbose 0\n");
  macro.append("/StopSim/coulex/verbose 0\n");
  macro.append("/StopSim/stepping/verbose 1\n");
  
  macro.append("\n\n");
  macro.append("##################################\n");
  macro.append("####	 Beam Setup	###\n");
  macro.append("##################################\n");
  if(BSizeCheck->IsDown()){
    
      macro.append("/gps/pos/type Beam\n");
      macro.append("/gps/pos/centre 0. 0. 0. mm\n");
      
      char unit[50];
      if(BWidthXUnit->GetSelected()==0){	//unit=um
	sprintf(unit, "micrometer");
      }else if(BWidthXUnit->GetSelected()==1){	//unit=mm
	sprintf(unit, "mm");
      }else if(BWidthXUnit->GetSelected()==2){	//unit=cm
	sprintf(unit, "cm");
      }
      
      if(SpotIsCircle()){
	// uniform over the disc, then the Gaussians in x and y (no sigma_r: it sets both)
	macro.append("/gps/pos/shape Circle\n");
	sprintf(tmp, "/gps/pos/radius %f %s\n", BWidthXNumber->GetNumber(), unit);
	macro.append(tmp);
      }else{
      sprintf(tmp, "/gps/pos/halfx %f %s\n", BWidthXNumber->GetNumber(), unit);
      macro.append(tmp);
      
      if(BWidthYUnit->GetSelected()==0){	//unit=um
	sprintf(unit, "micrometer");
      }else if(BWidthYUnit->GetSelected()==1){	//unit=mm
	sprintf(unit, "mm");
      }else if(BWidthYUnit->GetSelected()==2){	//unit=cm
	sprintf(unit, "cm");
      }
      
      sprintf(tmp, "/gps/pos/halfy %f %s\n", BWidthYNumber->GetNumber(), unit);
      macro.append(tmp);
      }
      
      if(BSigmaXUnit->GetSelected()==0){	//unit=um
	sprintf(unit, "micrometer");
      }else if(BSigmaXUnit->GetSelected()==1){	//unit=mm
	sprintf(unit, "mm");
      }else if(BSigmaXUnit->GetSelected()==2){	//unit=cm
	sprintf(unit, "cm");
      }
      
      sprintf(tmp, "/gps/pos/sigma_x %f %s\n", BSigmaXNumber->GetNumber(), unit);
      macro.append(tmp);
      
      if(BSigmaYUnit->GetSelected()==0){	//unit=um
	sprintf(unit, "micrometer");
      }else if(BSigmaYUnit->GetSelected()==1){	//unit=mm
	sprintf(unit, "mm");
      }else if(BSigmaYUnit->GetSelected()==2){	//unit=cm
	sprintf(unit, "cm");
      }
      
      sprintf(tmp, "/gps/pos/sigma_y %f %s\n", BSigmaYNumber->GetNumber(), unit);
      macro.append(tmp);
    
  }else macro.append("/gps/position 0. 0. 0. mm\n");
  
  macro.append("/gps/direction 0. 0. 1.\n");
  
  double En=BeamEnergyMeV();
  if(BEnGaussCheck->IsDown()){
    macro.append("/gps/ene/type Gauss\n");
    sprintf(tmp, "/gps/ene/mono %f MeV\n", En);
    macro.append(tmp);
    
    sprintf(tmp, "/gps/ene/sigma %f MeV\n", BeamSigmaMeV());
    macro.append(tmp);    
  }
  else{
    sprintf(tmp, "/gps/energy %f MeV\n", En);
    macro.append(tmp);
  }
  
  macro.append("/gps/particle ion\n");
  
  // initial charge state Q = Z (fully stripped)
  sprintf(tmp, "/gps/ion %i %i %i 0\n", int(BZnumber->GetNumber()), int(BAnumber->GetNumber()), int(BZnumber->GetNumber()));
  macro.append(tmp);
  
  // with a reaction target: /run/beamOn is the optional beam-ion cap
  // (2147483647, the largest, = none) and /StopSim/run/maxTime the time cap
  long beamOn = long(Bprimnumber->GetNumber());
  if(BreacCheck->IsDown()){
    sprintf(tmp, "\n/StopSim/run/stopAfterReactions %i", int(BreacNumber->GetNumber()));
    macro.append(tmp);
    if(BcapTimeCheck->IsDown()){
      sprintf(tmp, "\n/StopSim/run/maxTime %g s", MaxTimeSeconds());
      macro.append(tmp);
    }
    beamOn = BcapEvCheck->IsDown() ? long(BcapEvNumber->GetNumber()) : 2147483647L;
  }
  sprintf(tmp, "\n/run/beamOn %ld\n", beamOn);
  macro.append(tmp);
  
  return true;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSim::LoadMacro(){
      const char *filetypes[] = {  "macro-files",    "*.mac",
                                        "All files",     "*",
                                        0,               0 };
      static TString dir(".");
      TGFileInfo fi;
      fi.fFileTypes = filetypes;
      fi.fIniDir    = StrDup(dir);
      new TGFileDialog(fClient->GetRoot(), this, kFDOpen, &fi);
      if(! fi.fFilename) return; //no file? cancel here.
      LoadMacroFile(fi.fFilename);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSim::LoadMacroFile(string tmp_string){
      ifstream fs; 


      fs.open(const_cast<char*>(tmp_string.c_str())); // data file
      if(!fs.is_open()){
	new ShowMessage(gClient->GetRoot(), MainWin, (char*) "Cannot open the macro file.");
	return;
      }
      
      string OneLine;
      
      //variables for settings to be done after the complete macro file was read
      killIn2 = false;
      killIn3 = false;
      tExitLimit=false;
      bExitLimit=false;
      
      //things to do before loading a macro
      oTExitAngle->SetState(kButtonUp);
      oBExitAngle->SetState(kButtonUp);
      oForceBeamLikeExit->SetState(kButtonUp); 
      ToggleForceBExit();
      oForceTargetLikeExit->SetState(kButtonUp); 
      ToggleForceTExit();
      BEnGaussCheck->SetState(kButtonUp); 
      ToggleGauss();
      BSizeCheck->SetState(kButtonUp); 
      BSpotShapeCombo->Select(0, kFALSE);   // circle, the form's default
      ToggleBSize();
      BreacCheck->SetState(kButtonUp);
      BcapEvCheck->SetState(kButtonUp);     // a macro with a reaction target sets it by its /run/beamOn
      BcapTimeCheck->SetState(kButtonUp);
      ToggleReactionTarget();
      RunThreadsNumber->SetNumber(0);   // all threads unless the macro sets /run/numberOfThreads
      ResetTarget();                    // StopSim's target defaults; drops user materials
      pTransferAboveMaxCombo->Select(0);
      pTransferTableAngleCombo->Select(0);
      
      while(ExtElStopPowerText.size()){
	extElCombo->Select(ExtElStopPowerText.size()-1);
	ExtStopPower(-1);
      }
      while(ExtNucStopPowerText.size()){
	extNucCombo->Select(ExtNucStopPowerText.size()-1);
	ExtStopPower(-2);
      }
      
      ErrPtElVec.clear(); 
      uPtElCombo->RemoveAll();
      
      ErrPtNucVec.clear(); 
      uPtNucCombo->RemoveAll();
      
      PlotDEDXscale();
      
      //read lines
      while(!fs.eof()){
	getline(fs, OneLine);
	while(!fs.eof() && OneLine.substr(0,1) != "/"){ //drop all lines not starting with '/', i.e. a command
	  getline(fs, OneLine);
	}
	istringstream isst;
	isst.clear();
	isst.str(OneLine);
	
	//Read the line as four strings
	string cmd, arg1, arg2, arg3, arg4, arg5, arg6;
	isst >> cmd >> arg1 >> arg2 >> arg3 >> arg4 >> arg5 >> arg6;
	isst.clear();
	
	ProcessCommand(cmd, const_cast<char*>(arg1.c_str()), const_cast<char*>(arg2.c_str()), const_cast<char*>(arg3.c_str()), const_cast<char*>(arg4.c_str()), const_cast<char*>(arg5.c_str()), const_cast<char*>(arg6.c_str()));
	
      }
  
      //settings after full macro was read
      
      // target layers: what StopSim would use for what the macro leaves out
      for(int i=0; i<nLayers; i++){
	char msg[300];
	if(!ImportMatSet[i]){
	  TmatCombo[i]->Select(MaterialIndex("Lead"), kFALSE);
	  sprintf(msg, "Layer %i: the macro sets no material; StopSim then uses Lead.\n", i+1);
	  ImportWarnings += msg;
	}
	if(!ImportThickSet[i]){
	  ImportThickUm[i] = 100.;
	  sprintf(msg, "Layer %i: the macro sets no thickness; StopSim then uses 0.1 mm.\n", i+1);
	  ImportWarnings += msg;
	}
	// mg/cm2 = um * (g/cm3) / 10, with the layer's final material. The um the
	// macro wrote are rounded, so show the shortest mg/cm2 that gives back
	// the same written number (e.g. 0.155280 um Au -> 0.3, not 0.300001),
	// but never move it by more than 1e-5 of itself.
	{
	  Double_t dens = Materials[TmatCombo[i]->GetSelected()].dens;
	  Double_t mg = ImportThickUm[i]*dens/10.;
	  Double_t tol = min(ImportThickTolUm[i], 1e-5*fabs(ImportThickUm[i]))*dens/10.*1.0001;
	  Double_t best = mg;
	  if(mg > 0){
	    for(int digits=1; digits<=15; digits++){
	      Double_t scale = pow(10., digits - 1 - (int)floor(log10(mg)));
	      Double_t r = round(mg*scale)/scale;
	      if(fabs(r - mg) <= tol){ best = r; break; }
	    }
	  }
	  TthickNumber[i]->SetNumber(best);
	}
      }
      SaveLayerState();
      if(killIn2==false && killIn3==false) oKillTrackCombo->Select(0);
      else if (killIn2==true) oKillTrackCombo->Select(1);
      else if(killIn2==false && killIn3==true) oKillTrackCombo->Select(2);
      
      if(tExitLimit) oTExitAngle->SetState(kButtonDown);
      if(bExitLimit) oBExitAngle->SetState(kButtonDown);
      
      if(!ImportWarnings.empty()){
	string msg = "The macro was loaded, with these remarks:\n\n" + ImportWarnings;
	new ShowMessage(gClient->GetRoot(), MainWin, const_cast<char*>(msg.c_str()));
      }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSim::ProcessCommand(string cmd, char* arg1, char* arg2, char* arg3, char* arg4, char* arg5, char* arg6){
 
//   cout << "processing command '" << cmd << "' with arg1=" << arg1 << ", arg2=" << arg2 << ", arg3=" << arg3 << "." << endl;   
     
 if(cmd == "/geometry/material/add"){
	DefinedMaterial aMat;
	aMat.name = string(arg1);
	aMat.form = string(arg2);
	aMat.dens=  atof(arg3);
	// StopSim reads a state only when a pressure follows it
	if(string(arg4)=="gas" && string(arg6)!=""){
	  aMat.IsGas = true;
	  aMat.temp = atof(arg5);
	  aMat.pres = atof(arg6);
	}else aMat.IsGas = false;
	
	char msg[600];
	int known = MaterialIndex(aMat.name);
	if(known >= 0){
	  // StopSim keeps the first definition of a name and ignores the new one
	  const DefinedMaterial &k = Materials[known];
	  if(k.form != aMat.form || k.dens != aMat.dens || k.IsGas != aMat.IsGas){
	    sprintf(msg, "Material %s is defined again; StopSim keeps the %s definition (%g g/cm3).\n", arg1, known < (int)NoPreDefMat ? "built-in" : "first", k.dens);
	    ImportWarnings += msg;
	  }
	  return;
	}
	string why;
	if(!CheckMaterial(aMat, why)){
	  snprintf(msg, sizeof(msg), "Material %s is not loaded, StopSim would refuse it: %s\n", arg1, why.c_str());
	  ImportWarnings += msg;
	  return;
	}
	SaveLayerState();
	Materials.push_back(aMat);
	RefreshMaterialCombos();
 }else if(cmd == "/StopSim/target/setLayerNumber"){
    int n = atoi(arg1);
    if(n < 1 || n > kMaxLayers){
      char msg[200];
      sprintf(msg, "setLayerNumber %s is out of range (1-5); StopSim would stop here.\n", arg1);
      ImportWarnings += msg;
      return;
    }
    TnumCombo->Select(n-1);   // rebuilds the rows (SetLayerNum)
 }else if(cmd.compare(0, 22, "/StopSim/target/setMat") == 0 && cmd.size() == 23 && cmd[22] >= '1' && cmd[22] <= '5'){
    int layer = cmd[22]-'1';
    char msg[300];
    int k = MaterialIndex(arg1);
    if(k < 0){
      sprintf(msg, "Layer %i: material '%s' is not defined; StopSim would stop here.\n", layer+1, arg1);
      ImportWarnings += msg;
    }else if(layer >= nLayers){
      sprintf(msg, "Layer %i: material %s comes before the layer number allows %i layers; StopSim ignores it.\n", layer+1, arg1, layer+1);
      ImportWarnings += msg;
    }else{
      TmatCombo[layer]->Select(k, kFALSE);
      ImportMatSet[layer] = true;
    }
 }else if(cmd.compare(0, 28, "/StopSim/target/setThickness") == 0 && cmd.size() == 29 && cmd[28] >= '1' && cmd[28] <= '5'){
    int layer = cmd[28]-'1';
    // Geant4 length units -> um
    static const map<string, double> toUm = {
      {"um",1.}, {"micrometer",1.}, {"nm",1e-3}, {"nanometer",1e-3}, {"Ang",1e-4}, {"angstrom",1e-4},
      {"fm",1e-9}, {"fermi",1e-9}, {"mm",1e3}, {"millimeter",1e3}, {"cm",1e4}, {"centimeter",1e4},
      {"m",1e6}, {"meter",1e6}, {"km",1e9}, {"kilometer",1e9}};
    auto u = toUm.find(string(arg2));
    if(u == toUm.end()){
      char msg[300];
      sprintf(msg, "Layer %i: thickness unit '%s' is not a length unit; the thickness is not loaded.\n", layer+1, arg2);
      ImportWarnings += msg;
    }else{
      ImportThickUm[layer] = atof(arg1)*u->second;
      ImportThickSet[layer] = true;
      // precision of the number as written: half a unit of its last digit
      // (older macros wrote um with %f, i.e. only 6 decimals)
      string num(arg1), mant = num;
      int expo = 0;
      size_t epos = num.find_first_of("eE");
      if(epos != string::npos){ mant = num.substr(0, epos); expo = atoi(num.c_str()+epos+1); }
      size_t dot = mant.find('.');
      int decimals = (dot == string::npos) ? 0 : int(mant.size() - dot - 1);
      ImportThickTolUm[layer] = 0.5*pow(10., expo - decimals)*u->second;
    }
 }else if(cmd == "/StopSim/target/setTargetRotY"){
      double rot=atof(arg1);
      string unit(arg2);
      if(unit=="rad" || unit=="radian") rot*=180./TMath::Pi();
      else if(unit=="mrad" || unit=="milliradian") rot*=180./TMath::Pi()/1000.;
      else if(unit!="deg" && unit!="degree"){
	ImportWarnings += "Target rotation: unit '" + unit + "' is not an angle unit; taken as deg.\n";
      }
      if(!(fabs(rot) < 90.)) ImportWarnings += "Target rotation is outside -90..90 deg; the form will not write it like this.\n";
      TrotLabelNumber->SetNumber(rot);
 }else if(cmd == "/StopSim/target/CenterAtOrigin"){
      string v(arg1);
      bool on = !(v=="false" || v=="0" || v=="False" || v=="FALSE");
      TcenterCheck->SetState(on ? kButtonDown : kButtonUp);
 }else if(cmd == "/StopSim/phys/SelectPhysics"){
   if(string(arg1) == "coulex"){
     pUseTransfer->SetState(kButtonUp);
     pUseCLX->SetState(kButtonDown);
     ToggleCLX();
   }else if(string(arg1) == "transfer"){
     pUseTransfer->SetState(kButtonDown);
     pUseCLX->SetState(kButtonUp);
     ToggleTransfer();
   }else{
     pUseTransfer->SetState(kButtonUp);
     pUseCLX->SetState(kButtonUp);
     ToggleTransfer();
   }
   
 }else if(cmd == "/StopSim/coulex/setEBinWidth"){
   pCLXBinningNumber->SetNumber(atof(arg1));
 }else if(cmd == "/StopSim/coulex/TargetExcitation"){
    //do nothing - it's set via the "TrackBeamLike" command
 }else if(cmd == "/StopSim/coulex/MaxE"){
   //do nothing (calculated from beam energy)
 }else if(cmd == "/StopSim/coulex/setGsEn"){
   //do nothing, it's always 0 keV
 }else if(cmd == "/StopSim/coulex/setExEn"){
   pCLXexENumber->SetNumber(atof(arg1));
 }else if(cmd == "/StopSim/coulex/setJ0"){
   pCLXgsJNumber->SetNumber(atoi(arg1));
 }else if(cmd == "/StopSim/coulex/setJ1"){
   pCLXexJNumber->SetNumber(atoi(arg1));
 }else if(cmd == "/StopSim/coulex/setP0"){
   if(string(arg1)=="-") pCLXgsPNumber->Select(0);
   else pCLXgsPNumber->Selected(1);   
 }else if(cmd == "/StopSim/coulex/setP1"){
   if(string(arg1)=="-") pCLXexPNumber->Selected(0);
   else pCLXexPNumber->Selected(1);   
 }else if(cmd == "/StopSim/coulex/setLambda"){
   pCLXtransLNumber->SetNumber(atoi(arg1));
 }else if(cmd == "/StopSim/coulex/setM12"){
   pCLXtransM12Number->SetNumber(atof(arg1));
 }else if(cmd == "/StopSim/coulex/setM22"){
   pCLXtransM22Number->SetNumber(atof(arg1));
 }else if(cmd == "/StopSim/coulex/setEnhance"){
   pCLXenhanceNumber->SetNumber(atof(arg1));
 }else if(cmd == "/StopSim/coulex/maxThetaCOM"){
   pCLXmaxThetaCOMNumber->SetNumber(atof(arg1));
 }else if(cmd == "/StopSim/coulex/angleBinning"){
   pCLXangleBinningNumber->SetNumber(atof(arg1));
 }else if(cmd == "/StopSim/coulex/maxEnergyClx"){
   pCLXmaxEnergyClxNumber->SetNumber(atof(arg1));
   ClxEnUnit->Select(0);
 }else if(cmd == "/StopSim/coulex/minEnergyDweiko"){
   pCLXminEnergyDweikoNumber->SetNumber(atof(arg1));
   DweikoEnUnit->Select(0);
 }else if(cmd == "/StopSim/coulex/SafeCoulexClx"){
   if(string(arg1)=="true") oSafeCoulexClx->SetState(kButtonDown);
   else oSafeCoulexClx->SetState(kButtonUp);
 }else if(cmd == "/StopSim/coulex/SafeCoulexDweiko"){
   if(string(arg1)=="true") oSafeCoulexDweiko->SetState(kButtonDown);
   else oSafeCoulexDweiko->SetState(kButtonUp);
 }else if(cmd == "/StopSim/histo/fileName"){
   oFileName->SetText(arg1);
 }else if(cmd == "/StopSim/histo/setTRes"){
    oTResNumber->SetNumber(atof(arg1));
 }else if(cmd == "/StopSim/histo/TrackBeamLike"){
   if(string(arg1)=="true"){ //track beam-like
      oUseProjectile->SetState(kButtonDown);
      oUseTarget->SetState(kButtonUp);  
    }else{ //target excitation     
      oUseProjectile->SetState(kButtonUp);
      oUseTarget->SetState(kButtonDown); 
    }
 }else if(cmd == "/StopSim/histo/ForceExcitation"){
   if(string(arg1)=="true"){ //beam excitation
      oForceExc->SetState(kButtonDown);
    }else{ //target excitation     
      oForceExc->SetState(kButtonUp); 
    }
 }else if(cmd == "/StopSim/histo/KillInLayer2"){
   if(string(arg1)=="true") killIn2=true;
 }else if(cmd == "/StopSim/histo/KillInLayer3"){
   if(string(arg1)=="true") killIn3=true;
 }else if(cmd == "/StopSim/histo/ForceTargetLikeExit"){
   if(string(arg1)=="true") oForceTargetLikeExit->SetState(kButtonDown); 
   else oForceTargetLikeExit->SetState(kButtonUp); 
   ToggleForceTExit();
 }else if(cmd == "/StopSim/histo/TLikeMinTheta"){
   oTExitAngleMinNumber->SetNumber(atof(arg1));
   tExitLimit=true;
 }else if(cmd == "/StopSim/histo/TLikeMaxTheta"){
   oTExitAngleMaxNumber->SetNumber(atof(arg1));
   tExitLimit=true;
 }else if(cmd == "/StopSim/histo/ForceBeamLikeExit"){
   if(string(arg1)=="true") oForceBeamLikeExit->SetState(kButtonDown); 
   else oForceBeamLikeExit->SetState(kButtonUp); 
   ToggleForceBExit();
 }else if(cmd == "/StopSim/histo/BLikeMinTheta"){
   oBExitAngleMinNumber->SetNumber(atof(arg1));
   bExitLimit=true;
 }else if(cmd == "/StopSim/histo/BLikeMaxTheta"){
   oBExitAngleMaxNumber->SetNumber(atof(arg1));
   bExitLimit=true;
 }else if(cmd == "/run/verbose"){
   //do nothing - standard value
 }else if(cmd == "/event/verbose"){
   //do nothing - standard value
 }else if(cmd == "/tracking/verbose"){
   //do nothing - standard value
 }else if(cmd == "/control/verbose"){
   //do nothing - standard value
 }else if(cmd == "/process/verbose"){
   //do nothing - standard value
 }else if(cmd == "/StopSim/coulex/verbose"){
   //do nothing - standard value
 }else if(cmd == "/StopSim/stepping/verbose"){
   //do nothing - standard value
 }else if(cmd == "/gps/position"){ //position is irrelevant, always (0|0|0), but this means beam is point-like
   BSizeCheck->SetState(kButtonUp); 
   ToggleBSize();
 }else if(cmd == "/gps/pos/type" && string(arg1)=="Beam"){ //spatially extended beam
   BSizeCheck->SetState(kButtonDown);
   BSpotShapeCombo->Select(1, kFALSE);   // GPS's default shape; /gps/pos/shape Circle may follow
   ToggleBSize();
 }else if(cmd == "/gps/pos/shape"){
   if(string(arg1)=="Circle") BSpotShapeCombo->Select(0, kFALSE);
   else{
     BSpotShapeCombo->Select(1, kFALSE);
     ImportWarnings += "Beam: /gps/pos/shape " + string(arg1) + " is read as a rectangle (GPS treats every beam shape but Circle so).\n";
   }
   SetSpotShape();
 }else if(cmd == "/gps/pos/radius"){
   BWidthXNumber->SetNumber(atof(arg1));
   if(string(arg2) == "micrometer" || string(arg2) == "um")  BWidthXUnit->Select(0);
   else if(string(arg2) == "mm")  BWidthXUnit->Select(1);
   else if(string(arg2) == "cm")  BWidthXUnit->Select(2);
 }else if(cmd == "/gps/pos/sigma_r"){
   for(TGNumberEntryField *f : {BSigmaXNumber, BSigmaYNumber}) f->SetNumber(atof(arg1));
   for(TGComboBox *u : {BSigmaXUnit, BSigmaYUnit}){
     if(string(arg2) == "micrometer" || string(arg2) == "um")  u->Select(0);
     else if(string(arg2) == "mm")  u->Select(1);
     else if(string(arg2) == "cm")  u->Select(2);
   }
 }else if(cmd == "/gps/pos/centre"){
   // the form always writes 0 0 0
   if(atof(arg1)!=0 || atof(arg2)!=0 || atof(arg3)!=0)
     ImportWarnings += "Beam: /gps/pos/centre " + string(arg1) + " " + arg2 + " " + arg3 + " " + arg4 + " is not used; the form writes 0 0 0.\n";
 }else if(cmd == "/gps/pos/halfx"){
   BWidthXNumber->SetNumber(atof(arg1));
   if(string(arg2) == "micrometer")  BWidthXUnit->Select(0);
   else if(string(arg2) == "mm")  BWidthXUnit->Select(1);
   else if(string(arg2) == "cm")  BWidthXUnit->Select(2);
 }else if(cmd == "/gps/pos/sigma_x"){
   BSigmaXNumber->SetNumber(atof(arg1));
   if(string(arg2) == "micrometer")  BSigmaXUnit->Select(0);
   else if(string(arg2) == "mm")  BSigmaXUnit->Select(1);
   else if(string(arg2) == "cm")  BSigmaXUnit->Select(2);
 }else if(cmd == "/gps/pos/halfy"){
   BWidthYNumber->SetNumber(atof(arg1));
   if(string(arg2) == "micrometer")  BWidthYUnit->Select(0);
   else if(string(arg2) == "mm")  BWidthYUnit->Select(1);
   else if(string(arg2) == "cm")  BWidthYUnit->Select(2);
 }else if(cmd == "/gps/pos/sigma_y"){
   BSigmaYNumber->SetNumber(atof(arg1));
   if(string(arg2) == "micrometer")  BSigmaYUnit->Select(0);
   else if(string(arg2) == "mm")  BSigmaYUnit->Select(1);
   else if(string(arg2) == "cm")  BSigmaYUnit->Select(2);
 }else if(cmd == "/gps/direction"){
   // the form always writes 0 0 1 (along the beam axis)
   if(atof(arg1)!=0 || atof(arg2)!=0 || !(atof(arg3)>0))
     ImportWarnings += "Beam: /gps/direction " + string(arg1) + " " + arg2 + " " + arg3 + " is not used; the form writes 0 0 1.\n";
 }else if(cmd == "/gps/energy"){ //also defines a sharp beam energy
   BEnGaussCheck->SetState(kButtonUp); 
   ToggleGauss();
   BEnNumber->SetNumber(atof(arg1));
   BEnUnit->Select(0); //unit MeV (was left at MeV/u if the form showed that)
   if(string(arg2)!="" && string(arg2)!="MeV") ImportWarnings += "Beam: energy unit '" + string(arg2) + "' is not MeV; the number is shown as MeV.\n";
 }else if(cmd == "/gps/ene/type" && string(arg1) == "Mono"){ // sharp energy, as the form writes it with /gps/energy
   BEnGaussCheck->SetState(kButtonUp); 
   ToggleGauss();
 }else if(cmd == "/gps/pos/type" && string(arg1) == "Point"){ // pencil beam
   BSizeCheck->SetState(kButtonUp); 
   ToggleBSize();
 }else if(cmd == "/gps/ene/type" && string(arg1) == "Gauss"){ // defines an energy distribution for the beam
   BEnGaussCheck->SetState(kButtonDown); 
   ToggleGauss();
 }else if(cmd == "/gps/ene/mono"){
   BEnNumber->SetNumber(atof(arg1));
   BEnUnit->Select(0); //unit MeV
 }else if(cmd == "/gps/ene/sigma"){
   BEnSigmaNumber->SetNumber(atof(arg1));
   BEnSigmaUnit->Select(0); //unit MeV
 }else if(cmd == "/gps/particle"){
   if(string(arg1) != "ion") ImportWarnings += "Beam: /gps/particle " + string(arg1) + " is not used; the form always writes an ion (/gps/ion).\n";
 }else if(cmd == "/gps/ion"){
   BZnumber->SetNumber(atoi(arg1));
   BAnumber->SetNumber(atoi(arg2));
   // the form writes Q = Z; say so when the macro had another charge state
   if(string(arg3)!="" && atoi(arg3)!=atoi(arg1))
     ImportWarnings += "Beam: initial charge state " + string(arg3) + " is not kept; the form writes Q = Z = " + string(arg1) + " (fully stripped; practically no effect on the stopping).\n";
 }else if(cmd == "/run/beamOn"){
   // 2147483647 (the largest) = no beam-ion cap behind a reaction target
   long n = atol(arg1);
   if(n >= 2147483647L) BcapEvCheck->SetState(kButtonUp);
   else{
     Bprimnumber->SetNumber(n);
     BcapEvNumber->SetNumber(n);
     BcapEvCheck->SetState(kButtonDown);
   }
   ToggleCaps();
 }else if(cmd == "/StopSim/run/maxTime"){
   // shown in the largest unit that keeps the number whole
   string u = arg2;
   Double_t sec = atof(arg1);
   if(u=="ms") sec *= 1e-3;
   else if(u=="min" || u=="minute") sec *= 60.;
   else if(u=="h" || u=="hour") sec *= 3600.;
   else if(u!="" && u!="s" && u!="second") ImportWarnings += "Run: /StopSim/run/maxTime unit '" + u + "' not understood; the number is read as seconds.\n";
   if(sec > 0){
     int unit = (fmod(sec, 3600.)==0) ? 2 : (fmod(sec, 60.)==0) ? 1 : 0;
     BcapTimeNumber->SetNumber(sec/(unit==2 ? 3600. : unit==1 ? 60. : 1.));
     BcapTimeUnit->Select(unit, kFALSE);
     BcapTimeCheck->SetState(kButtonDown);
   }else BcapTimeCheck->SetState(kButtonUp);
   ToggleCaps();
 }else if(cmd == "/run/numberOfThreads"){
   RunThreadsNumber->SetNumber(std::max(0, atoi(arg1)));
 }else if(cmd == "/StopSim/run/stopAfterReactions"){
   BreacNumber->SetNumber(atoi(arg1));
   BreacCheck->SetState(atoi(arg1)>0 ? kButtonDown : kButtonUp);
   ToggleReactionTarget();
 }else if(cmd == "/StopSim/run/progressInterval"){
   //not shown in the form
 }else if(cmd == "/StopSim/Transfer/setExEn"){
   pTransferexENumber->SetNumber(atof(arg1));
 }else if(cmd == "/StopSim/Transfer/setGsEn"){
   //do nothing, it's always 0 keV
 }else if(cmd == "/StopSim/Transfer/targetZ"){
   pTransferT_Z_number->SetNumber(atoi(arg1));
 }else if(cmd == "/StopSim/Transfer/targetA"){
   pTransferT_A_number->SetNumber(atoi(arg1));
 }else if(cmd == "/StopSim/Transfer/recoilZ"){
   pTransferTrecoil_Z_number->SetNumber(atoi(arg1));
 }else if(cmd == "/StopSim/Transfer/recoilA"){
   pTransferTrecoil_A_number->SetNumber(atoi(arg1));
 }else if(cmd == "/StopSim/Transfer/beamZ"){
   //do nothing - taken from beam definition
 }else if(cmd == "/StopSim/Transfer/beamA"){
   //do nothing - taken from beam definition
 }else if(cmd == "/StopSim/Transfer/setEnhance"){ 
   pTransferEnhanceNumber->SetNumber(atof(arg1));
 }else if(cmd == "/StopSim/Transfer/tableAngle"){
   pTransferTableAngleCombo->Select(string(arg1)=="recoil" ? 1 : 0);
 }else if(cmd == "/StopSim/Transfer/aboveMaxAngle"){
   pTransferAboveMaxCombo->Select(string(arg1)=="zero" ? 1 : (string(arg1)=="last" ? 2 : 0));
 }else if(cmd == "/StopSim/Transfer/setTableFile"){
   TransferXSecFileName->SetText(arg1);
 }else 
   /// ////////////////////////////
   ///      STOPPING POWERS     ///
   /// //////////////////////////// 
   if(cmd == "/StopSim/ScaleElDEDX/ReadTable"){
    ExtStopPower(1, string(arg1));
 }else if(cmd == "/StopSim/ScaleNucDEDX/ReadTable"){
   ExtStopPower(2, string(arg1));
 }else if(cmd == "/StopSim/ScaleElDEDX/AddPoint"){
   betaElNumber->SetNumber(atof(arg1));
   dDEDXElnumber->SetNumber(atof(arg2));
   AddErrPt(1);
 }else if(cmd == "/StopSim/ScaleNucDEDX/AddPoint"){
   betaNucNumber->SetNumber(atof(arg1));
   dDEDXNucnumber->SetNumber(atof(arg2));
   AddErrPt(2);
 }else if(cmd == "/StopSim/ScaleElDEDX/Scale"){
   //do nothing
 }else if(cmd == "/StopSim/ScaleNucDEDX/Scale"){
   //do nothing
 }
 
 
 else if(cmd == "/StopSim/target/setTargetSize"){
   //do nothing
 }else if(cmd == "/run/initialize"){
   //do nothing
 }else if(cmd == ""){
   //do nothing
 }else{	//unknown command
   cout << "unknown command '" << cmd << "' with arg1=" << arg1 << ", arg2=" << arg2 << ", arg3=" << arg3 << "." << endl;   
   // the form would leave it out of the macro it writes: say so
   if(cmd.size()>1 && cmd[0]=='/'){
     string line = cmd;
     for(const char *a : {arg1, arg2, arg3, arg4, arg5, arg6}) if(a && *a){ line += " "; line += a; }
     ImportWarnings += "Not shown in the form, left out when it writes the macro: " + line + "\n";
   }
   
 }
 
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSim::ShowHelpParseSRIM(){
  
 new ShowMessage(0, this, (char*) "Parse the output of SRIM ''Stopping / Range Tables''\nfor a specific ion-material couple.\nUnits will be extracted from the SRIM output.\n\nThe SRIM output should be provided in a text-file.");

}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

double StopSim::GetUnitSRIM(string UnitString){
    //translates whatever to MeV
    if(UnitString=="keV") return 0.001;
    else if(UnitString=="MeV") return 1.;
    else if(UnitString=="GeV") return 1000.;
    return 1;
  };

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSim::ParseSRIM(){
  
  ParseWindow= new TGTransientFrame(gClient->GetRoot(), MainWin,UIS(300),UIS(330), kFixedSize);
  
	ParseWindow->Connect("CloseWindow()","TGTransientFrame",ParseWindow,"DontCallClose()");
	    
	TGVerticalFrame* Notify_frame = new TGVerticalFrame(ParseWindow);
	ParseWindow->AddFrame(Notify_frame, new TGLayoutHints(kLHintsCenterY|kLHintsExpandY|kLHintsExpandX | kLHintsFillX,UIS(5),UIS(5),UIS(5),UIS(5)));
	   
		TGGroupFrame *SRIMbeamGFrame = new TGGroupFrame(Notify_frame,"Projectile");
		Notify_frame->AddFrame(SRIMbeamGFrame, new TGLayoutHints(kLHintsTop | kLHintsExpandX | kLHintsFillX,UIS(5),UIS(5),UIS(2),UIS(2)));
		SRIMbeamGFrame->SetLayoutManager(new TGVerticalLayout(SRIMbeamGFrame));    
	
			// horizontal frame
			TGHorizontalFrame *BspeciesHFrame = new TGHorizontalFrame(SRIMbeamGFrame,UIS(506),UIS(26),kHorizontalFrame);
			SRIMbeamGFrame->AddFrame(BspeciesHFrame, new TGLayoutHints(kLHintsCenterX | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
			
				TGLabel *BZlabelSRIM = new TGLabel(BspeciesHFrame,"Z");
				BZlabelSRIM->SetTextJustify(36);
				BZlabelSRIM->SetMargins(0,0,0,0);
				BZlabelSRIM->SetWrapLength(-1);
				BspeciesHFrame->AddFrame(BZlabelSRIM, new TGLayoutHints(kLHintsCenterX | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
				
				BZnumberSRIM = new TGNumberEntry(BspeciesHFrame, (Double_t) BZnumber->GetNumber(),5,-1, TGNumberFormat::kNESInteger, TGNumberFormat::kNEAPositive);
				BspeciesHFrame->AddFrame(BZnumberSRIM, new TGLayoutHints(kLHintsCenterX | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
				
				TGLabel *BAlabelSRIM = new TGLabel(BspeciesHFrame,"A");
				BAlabelSRIM->SetTextJustify(36);
				BAlabelSRIM->SetMargins(0,0,0,0);
				BAlabelSRIM->SetWrapLength(-1);
				BspeciesHFrame->AddFrame(BAlabelSRIM, new TGLayoutHints(kLHintsCenterX | kLHintsTop | kLHintsCenterY,UIS(20),UIS(2),UIS(2),UIS(2)));
			
				BAnumberSRIM = new TGNumberEntry(BspeciesHFrame, (Double_t) BAnumber->GetNumber(),5,-1, TGNumberFormat::kNESInteger, TGNumberFormat::kNEAPositive);
				BspeciesHFrame->AddFrame(BAnumberSRIM, new TGLayoutHints(kLHintsCenterX | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
	
		TGGroupFrame *SRIMtargetGFrame = new TGGroupFrame(Notify_frame,"Target");
		Notify_frame->AddFrame(SRIMtargetGFrame, new TGLayoutHints(kLHintsTop | kLHintsExpandX | kLHintsFillX,UIS(5),UIS(5),UIS(2),UIS(2)));
		SRIMtargetGFrame->SetLayoutManager(new TGVerticalLayout(SRIMtargetGFrame));    
		
			// horizontal frame
			TGHorizontalFrame *SRIMtargetHFrame = new TGHorizontalFrame(SRIMtargetGFrame,UIS(506),UIS(26),kHorizontalFrame);
			SRIMtargetGFrame->AddFrame(SRIMtargetHFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));	
		
// 				TGLabel *TmatLabelSRIM = new TGLabel(SRIMtargetHFrame,"Material: ");
// 				TmatLabelSRIM->SetTextJustify(36);
// 				TmatLabelSRIM->SetMargins(0,0,0,0);
// 				TmatLabelSRIM->SetWrapLength(-1);
// 				SRIMtargetHFrame->AddFrame(TmatLabelSRIM, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
					
				// combo box
				TmatComboSRIM = new TGComboBox(SRIMtargetHFrame,-1,kHorizontalFrame | kSunkenFrame | kDoubleBorder | kOwnBackground);
				SRIMtargetHFrame->AddFrame(TmatComboSRIM, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
				
				for(unsigned int k=0; k<Materials.size(); k++){
				TmatComboSRIM->AddEntry(const_cast<char*>(Materials[k].name.c_str()),k);
				}	
				TmatComboSRIM->Resize(UIS(86),UIS(22));
				TmatComboSRIM->Select(0);
				TmatComboSRIM->Connect("Selected(Int_t)", "StopSim", this, "SelectSRIMtarget(Int_t)");	
				
				SRIMtargetText = new TGTextEntry(SRIMtargetHFrame, new TGTextBuffer(15),-1);
				SRIMtargetText->SetMaxLength(4096);
				SRIMtargetText->SetAlignment(kTextLeft);
				SRIMtargetText->SetText("");
				SRIMtargetText->Resize(UIS(145),oFileName->GetDefaultHeight());
				SRIMtargetHFrame->AddFrame(SRIMtargetText, new TGLayoutHints(kLHintsExpandX | kLHintsTop | kLHintsCenterY,0,UIS(2),UIS(2),UIS(2)));
		
		TGGroupFrame *SRIMfileGFrame = new TGGroupFrame(Notify_frame,"SRIM file");
		Notify_frame->AddFrame(SRIMfileGFrame, new TGLayoutHints(kLHintsTop | kLHintsExpandX | kLHintsFillX,UIS(5),UIS(5),UIS(2),UIS(2)));
		SRIMfileGFrame->SetLayoutManager(new TGVerticalLayout(SRIMfileGFrame));    
	
			
			// horizontal frame
			TGHorizontalFrame *SRIMFileHFrame = new TGHorizontalFrame(SRIMfileGFrame,UIS(506),UIS(26),kHorizontalFrame);
			SRIMfileGFrame->AddFrame(SRIMFileHFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
	
				SRIMFileNameText = new TGTextEntry(SRIMFileHFrame, new TGTextBuffer(15),-1);
				SRIMFileNameText->SetMaxLength(4096);
				SRIMFileNameText->SetAlignment(kTextLeft);
				SRIMFileNameText->SetText("");
				SRIMFileNameText->Resize(UIS(200),oFileName->GetDefaultHeight());
				SRIMFileHFrame->AddFrame(SRIMFileNameText, new TGLayoutHints(kLHintsExpandX | kLHintsTop | kLHintsCenterY,0,UIS(2),UIS(2),UIS(2)));
				
				TGTextButton *oFileButtonSRIM = new TGTextButton(SRIMFileHFrame,"Set..");
				oFileButtonSRIM->Resize(UIS(40),UIS(22));
				oFileButtonSRIM->Connect("Clicked()","StopSim",this,"SetSRIMfile()");			
				SRIMFileHFrame->AddFrame(oFileButtonSRIM, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
				
				
		TGGroupFrame *SRIMscaleGFrame = new TGGroupFrame(Notify_frame,"Scaling");
		Notify_frame->AddFrame(SRIMscaleGFrame, new TGLayoutHints(kLHintsTop | kLHintsExpandX | kLHintsFillX,UIS(5),UIS(5),UIS(2),UIS(2)));
		SRIMscaleGFrame->SetLayoutManager(new TGVerticalLayout(SRIMscaleGFrame));    
	
			// horizontal frame
			TGHorizontalFrame *scaleHFrame = new TGHorizontalFrame(SRIMscaleGFrame,UIS(506),UIS(26),kHorizontalFrame);
			SRIMscaleGFrame->AddFrame(scaleHFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
			
				TGLabel *scaleSRIMlabel = new TGLabel(scaleHFrame,"scale by factor");
				scaleSRIMlabel->SetTextJustify(36);
				scaleSRIMlabel->SetMargins(0,0,0,0);
				scaleSRIMlabel->SetWrapLength(-1);
				scaleHFrame->AddFrame(scaleSRIMlabel, new TGLayoutHints(kLHintsLeft | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
				
				scaleNumberSRIM = new TGNumberEntryField(scaleHFrame, -1, 1.0, TGNumberFormat::kNESReal, TGNumberFormat::kNEAPositive);
				scaleHFrame->AddFrame(scaleNumberSRIM, new TGLayoutHints(kLHintsLeft | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
				scaleNumberSRIM->Resize(UIS(30), scaleNumberSRIM->GetDefaultHeight());
				
		TGLabel *outInfoLabelSRIM = new TGLabel(Notify_frame,"Note: The output will be written\nto the directory of the SRIM file");
		outInfoLabelSRIM->SetTextJustify(36);
		outInfoLabelSRIM->SetMargins(0,0,0,0);
		outInfoLabelSRIM->SetWrapLength(-1);
		Notify_frame->AddFrame(outInfoLabelSRIM, new TGLayoutHints(kLHintsLeft | kLHintsCenterY,UIS(2),UIS(2),UIS(7),UIS(7)));
		
		// horizontal frame
		TGHorizontalFrame *SRIMbuttonHFrame = new TGHorizontalFrame(Notify_frame,UIS(506),UIS(26),kHorizontalFrame);
		Notify_frame->AddFrame(SRIMbuttonHFrame, new TGLayoutHints(kLHintsCenterX | kLHintsTop,UIS(2),UIS(2),UIS(10),UIS(2)));
		
			TGTextButton* Notify_button = new TGTextButton(SRIMbuttonHFrame, "    OK    ");
			SRIMbuttonHFrame->AddFrame(Notify_button, new TGLayoutHints(kLHintsCenterX,UIS(2),UIS(2),UIS(2),UIS(2)));
			Notify_button->Connect("Clicked()","StopSim",this,"ProcessSRIMFile()");
			Notify_button->Resize(UIS(150), Notify_button->GetDefaultHeight());
			
			TGTextButton* cancel_button = new TGTextButton(SRIMbuttonHFrame, " Cancel ");
			SRIMbuttonHFrame->AddFrame(cancel_button, new TGLayoutHints(kLHintsCenterX,UIS(2),UIS(2),UIS(2),UIS(2)));
			cancel_button->Connect("Clicked()","TGTransientFrame",ParseWindow,"CloseWindow()");
			cancel_button->Resize(UIS(150), cancel_button->GetDefaultHeight());
		
	/*	
	double xSize=250;
// 	if(Notify_TextLabel->GetWidth()+50>xSize) xSize=Notify_TextLabel->GetWidth()+50;
	
	ParseWindow->Resize(xSize, UIS(260));*/
	
	// position relative to the parent's window
	ParseWindow->CenterOnParent();
	ParseWindow->SetWindowName("Parse from SRIM output");
	ParseWindow->Layout();
	ParseWindow->MapSubwindows();
	
	// position relative to the parent's window
	ParseWindow->CenterOnParent();

	//window to foreground
	ParseWindow->RaiseWindow();
	
	ParseWindow->MapWindow();
	
    gClient->WaitFor(ParseWindow);
}  

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSim::SetSRIMfile(){
	const char *filetypes[] = { "All files",     "*",
					0,	       0 };
	 static TString dir(".");
	 TGFileInfo fi;
	 fi.fFileTypes = filetypes;
	 fi.fIniDir    = StrDup(dir);
// 	 fi.fOverwrite = kFALSE;		//overwrite without asking - I check that myself
	 new TGFileDialog(fClient->GetRoot(), this, kFDOpen, &fi);
	 dir = fi.fIniDir;
	 
	 string fname(fi.fFilename);
	 string ending = fname.substr(fname.length() -5,5);
	 
	 SRIMFileName=fname;
	 SRIMFileNameText->SetText(const_cast<char*>(fname.substr(fname.find_last_of("/")+1, fname.length()-1-fname.find_last_of("/")).c_str()));
} 

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSim::SelectSRIMtarget(int i){
 if(TmatComboSRIM->GetSelected() < 0 || TmatComboSRIM->GetSelected() >= (int)Materials.size()) return;   // material removed meanwhile
 SRIMtargetText->SetText(const_cast<char*>(Materials[TmatComboSRIM->GetSelected()].name.c_str()));  
} 

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void StopSim::ProcessSRIMFile(){
  cout << "buh" << endl;
  
  
  int pZ=BZnumberSRIM->GetNumber();
  int pA=BAnumberSRIM->GetNumber();
  string Material = string(SRIMtargetText->GetText());
  
  if(Material==""){
    new ShowMessage(gClient->GetRoot(), ParseWindow, (char*) "You have to specify the material for this stopping-power!");
    return;
  }
  if(SRIMFileName==""){
    new ShowMessage(gClient->GetRoot(), ParseWindow, (char*) "You have to specify a file with the SRIM output!");
    return;
  }
  
  double scaling=scaleNumberSRIM->GetNumber();
  
  char OutFNameEl[2000];
  char OutFNameNuc[2000];
  char OutFNameElshort[512];
  char OutFNameNucshort[512];
  string folder=SRIMFileName.substr(0, SRIMFileName.find_last_of("/")+1);
  
  char ScaleWord[512];
  int scaleNum= int((scaling+1e-6-int(scaling))*100);
  if(scaling != 1.){
    if(scaleNum<10) sprintf(ScaleWord, "_scale_%i_0%i", int(scaling),scaleNum);
    else sprintf(ScaleWord, "_scale_%i_%i", int(scaling),scaleNum);
    sprintf(OutFNameElshort, "ElDEDX_%i%s_in_%s%s.dat", pA, const_cast<char*>(ELU[pZ].c_str()), const_cast<char*>(Material.c_str()), ScaleWord);
    sprintf(OutFNameNucshort, "NucDEDX_%i%s_in_%s%s.dat", pA, const_cast<char*>(ELU[pZ].c_str()), const_cast<char*>(Material.c_str()), ScaleWord);
  }else{  
    sprintf(OutFNameElshort, "ElDEDX_%i%s_in_%s.dat", pA, const_cast<char*>(ELU[pZ].c_str()), const_cast<char*>(Material.c_str()));
    sprintf(OutFNameNucshort, "NucDEDX_%i%s_in_%s.dat", pA, const_cast<char*>(ELU[pZ].c_str()), const_cast<char*>(Material.c_str()));
  }
  
  cout << endl << "Reading stopping power for ion " << pA << ELU[pZ] << " in target material " << Material << endl;
  if(scaling != 1.) cout << "Scaling stopping powers by " << scaling*100 << "%" << endl;
  cout << endl <<  "saving output files in folder: " << endl << folder << endl;
  cout << endl <<  "output file names: " << endl << OutFNameElshort << endl << OutFNameNucshort << endl;
  
  sprintf(OutFNameEl, "%s%s", const_cast<char*>(folder.c_str()), OutFNameElshort);
  sprintf(OutFNameNuc, "%s%s", const_cast<char*>(folder.c_str()), OutFNameNucshort);
  
  //stringstream for conversion of strings to double/integer
  istringstream isst;// (stringstream::in | stringstream::out); 
  
  cout << endl << "Reading SRIM file '" <<SRIMFileName <<"'"<< endl;
  ifstream fi; 
  fi.open(const_cast<char*>(SRIMFileName.c_str())); // open SRIM file
  
  if(!fi.good()){
    new ShowMessage(gClient->GetRoot(), ParseWindow, (char*) "Can't read the file with the SRIM output.");
    fi.close();
    return;
  }
  
  string OneLine;
  DEDXdata OneDatum;
  vector<DEDXdata> DataVec;
  
  bool foundFirst=false;
  bool foundLast=false;
  bool foundConversion=false;
  
  double LossUnit=1.;
  string UnitString;
  
  //jump to data
  while(!fi.eof() && !foundFirst){
    getline(fi, OneLine);
    if(OneLine.substr(0,16) == "  --------------"){
      foundFirst=true;
    }
  }
  
  //read data
  while(!fi.eof() && !foundLast){
    getline(fi, OneLine);
    if(OneLine.substr(0,16) == "----------------"){
      foundLast=true;
      break;
    }
    
    //replace ',' by '.'
    ReplaceStringInPlace(OneLine, ",", ".");
  
    isst.str(OneLine);
    isst >> OneDatum.energy >> UnitString >> OneDatum.elec >> OneDatum.nucl;
    
    //transform energy to MeV
    OneDatum.energy*=GetUnitSRIM(UnitString);
    
    DataVec.push_back(OneDatum);
    
    isst.clear();
  }
  
  //find conversion to MeV/(mg/cm²)
  while(!fi.eof() && !foundConversion){
    getline(fi, OneLine);
    
    size_t found = OneLine.find("MeV / (mg/cm2)");
    if (found!=std::string::npos){        //found the line with the conversion
      //replace ',' by '.'
      ReplaceStringInPlace(OneLine, ",", ".");
      
      isst.str(OneLine);
      isst >> LossUnit;
      
      isst.clear();
    }
  }
  
  fi.close();
  
  if(!DataVec.size()){
    new ShowMessage(gClient->GetRoot(), ParseWindow, (char*) "Could not extract data from file with the SRIM output.");
    return;
  }
    
  
  cout << "done. Exporting..." << endl;
  
  //write output files
  
  ofstream ofEl(OutFNameEl, ios::out); // output file
  ofstream ofNuc(OutFNameNuc, ios::out); // output file
  
  //headers
  ofEl << "#pZ pA Material" << endl << pZ << "\t" << pA << "\t" << Material << endl << endl;
  ofEl << "#En/MeV Loss/(MeV*cm2/mg)" << endl;
  
  ofNuc << "#pZ pA Material" << endl << pZ << "\t" << pA << "\t" << Material << endl << endl;
  ofNuc << "#En/MeV Loss/(MeV*cm2/mg)" << endl;
  
  for(unsigned int i=0; i<DataVec.size(); i++){
    ofEl << DataVec[i].energy << "\t" << DataVec[i].elec*LossUnit*scaling << endl;
    ofNuc << DataVec[i].energy << "\t" << DataVec[i].nucl*LossUnit*scaling << endl;
  }
    
  ofEl.close();
  ofNuc.close();
  
  cout << "done." << endl;
  
  char msg[4048];
  sprintf(msg, "created file with electronic stopping power:\n%s\n\nand file with nuclear stopping power:\n%s\n\nBoth files are in the folder\n%s", OutFNameElshort, OutFNameNucshort, const_cast<char*>(folder.c_str()));
  new ShowMessage(gClient->GetRoot(), ParseWindow, msg);
  
  
  ParseWindow->CloseWindow();
  
}

