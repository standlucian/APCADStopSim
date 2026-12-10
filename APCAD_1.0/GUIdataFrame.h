/// ****************************************************************
/// ** FILE: GUIdataFrame.h
/// ** provides GUI for composing and loading experimental spectra
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#ifndef LoadDataFrame_h
#define LoadDataFrame_h 1

#include <iostream>
#include <cmath>
#include <vector>

#include "TGFrame.h"
#include "TGTableLayout.h"
#include "TGLabel.h"
#include "TGButton.h"
#include "TGListBox.h"

#include "readmatrix.h"
#include "fitmanager3D.h"
#include "sessionhandler.h"
#include "TGDoubleSlider.h"
#include "histohandler.h"

using std::ios;
using namespace std;

struct datapoint;
class HistoHandler;

struct SpecEntry{
  Double_t t;           //polar angle theta
  Double_t E;           //Energy
  Double_t N;           //counts
  Double_t dN;          //error of counts
};

struct dataFile{
  string fName;          //file location and name
  Int_t tBins;          //polar angle bins
  Int_t fType;          //file Type: 
			//0-ASCII
			//1- spc (TV-format)
			//2-root
			//3-empty data
  string content;	//string giving the content of the data, eg. "Theta:En:N" if the data contains angle, energie and bin content
};

struct AngleBin{
  Double_t theta;	//the polar angle
  vector<vector<Int_t> > Op;	//operation to be used for the different spectra from files:
			//0 - add to spectrum
			//1 - substract from spectrum
			//2 - ignore
  Bool_t dNfromN;	//calculate bin error from dN=sqrt(N)
};

struct BinComp  {
  bool operator() (AngleBin i, AngleBin j) { return (i.theta<j.theta);}
};

struct SortStructSpecAngle {
  bool operator() (SpecEntry i, SpecEntry j) {return (i.t<j.t);}
};

struct SortStructSpecEn {
  bool operator() (SpecEntry i, SpecEntry j) {return (i.E<j.E);}
};

class LoadDataFrame : public TGVerticalFrame
{
public:
  LoadDataFrame(TGCompositeFrame* cont, bool nSession=false, string* fName=NULL);
  
  ~LoadDataFrame();
  
  void InitFriends();
  
  vector<vector<SpecEntry> >  ReadASCII(string FileName);
  
  void DefineEmpty();
  
  void OpenASCII();
  
  void ReadASCIIaction(string fileName);
  
  void OpenSPE();
  
  void ReadSPE(string fileName);
  
  void LoadFullASCII();
  
  void LoadFullASCIIfromFile(string fileName);
  
  void OpenROOT();
  
  void ReadROOTth1(TH1* spec);
  
  void ReadROOTth2(TH2* spec);
  
  void AddAngle(Double_t theta=-1000);
  
  void RemoveAngle(Int_t sel=-1);
  
  void SetAngle();
  
  void AngleSelected(Int_t sel);
  
  vector<SpecEntry> ComposeSpec(Int_t sel);
  
  void ComposeAndClose();
  
  void PlotOneSpec(Int_t datafile, Int_t tBin);
  
  void DelOneSpec(Int_t datafile, Int_t tBin);
  
  void DeleteAllData();
  
  void DeleteMarkedData();
  
  void PlotAngleSpec();
  
  void UpdateAngleList();
  
  void UpdateDataEntry();
  
  void UpdateDataEntryOperation();
  
  void UseDataAngles();
  
  void ToggleDN();
  
  void ToggleOperation(Int_t datafile, Int_t tBin);

  ClassDef(LoadDataFrame,0)

private:
  
  SessionHandler* sHandler;
  sessionInfo* sInfo;
  HistoHandler* histo;   
  
  TGCompositeFrame* motherFrame;
  TGTextEntry* AngleVal;
  
  string* DatFileNameAdd;
  
  ULong_t whiteBGcolor, yellowBGcolor, redBGcolor, greenBGcolor, grayBGcolor;        // will reflect user color changes
  
  Double_t CurEmax, CurEmin;
  
  vector<AngleBin> TheBinList;
  vector<dataFile> DatFiles;	//the data files with the spectra
  vector<vector<vector<SpecEntry> > > SpectraVec;	//the gamma ray spectra
  
  vector<TGHorizontalFrame*> DataFileHFList;
  vector<TGLabel*> DataFileLBList;
  vector<TGTextButton*> DataFileOPList;
  vector<TGTextButton*> DataFilePlotList;
  vector<TGCheckButton*> DataFileDelList;
  
  bool NewSession;
  
  TGVerticalFrame *SpecListVFrame, *SpecListContainer ;
  TGListBox *PolarListBox;
  TGTextButton *SpecASCIIButton, *LoadSPEButton, *SpecRootButton, *SpecEmptyButton, *SetThetaButton, *PlotSelectedButton, *PolarRemoveButton, *UseAngleButton;
  TGCanvas *SpecList_Can;
  TGRadioButton *dNfromNCheck, *dNfromFileCheck;
  TGNumberEntryField *lowerEval, *upperEval, *RebinVal;
  
  Int_t lastC1asc, lastC2asc, lastC3asc, lastC4asc,lastC1tv, lastC2tv;
  Int_t lastC1th1, lastC2th1, lastC3th1, lastC1th2, lastC2th2, lastC3th2, lastC4th2;
  
};

/// Empty spectrum definition Window class

class DefineEmptyWindow : public TGTransientFrame
{
public:
   DefineEmptyWindow(const TGWindow *p, const TGWindow *main, const vector<dataFile> *dFiles, vector<vector<vector<SpecEntry> > > *sV, bool *ch);
  
  ~DefineEmptyWindow();
  
  void ChooseCopySpec(Int_t sel);
  
  void Apply();
  
  void Cancel();
  
  ClassDef(DefineEmptyWindow,0)

private:
  
  bool *changed;
  vector<vector<vector<SpecEntry> > > *sVec;
  TGNumberEntryField *emptyEminVal, *emptyEmaxVal, *emptyEresVal;
  TGListBox *selHist_list;

};

/// ASCII definition Window class

class ASCIIdefWindow : public TGTransientFrame
{
public:
   ASCIIdefWindow(const TGWindow *p, const TGWindow *main, Int_t* C1, Int_t* C2, Int_t* C3, Int_t* C4);
  
  ~ASCIIdefWindow();
  
  void ReadCombos();
  
  void Cancel();
  
  ClassDef(ASCIIdefWindow,0)

private:
   Int_t *C1choice;
   Int_t *C2choice;
   Int_t *C3choice;
   Int_t *C4choice;
   
   TGComboBox *C1Combo, *C2Combo, *C3Combo, *C4Combo;

};

/// TV spec definition Window class

class TVdefWindow : public TGTransientFrame
{
public:
   TVdefWindow(const TGWindow *p, const TGWindow *main, Int_t* C1, Int_t* C2);
  
  ~TVdefWindow();
  
  void ReadCombos();
  
  void Cancel();
  
  ClassDef(TVdefWindow,0)

private:
   Int_t *C1choice;
   Int_t *C2choice;
   
   TGComboBox *C1Combo, *C2Combo;

};

/// ROOTspec definition Window class

class ROOTdefWindow : public TGTransientFrame
{
public:
   ROOTdefWindow(const TGWindow *p, const TGWindow *main, Bool_t haveTH1, Bool_t haveTH2, Int_t* C1th1, Int_t* C2th1, Int_t* C3th1, Int_t* C1th2, Int_t* C2th2, Int_t* C3th2, Int_t* C4th2);
  
  ~ROOTdefWindow();
  
  void ReadCombos();
  
  void Cancel();
  
  ClassDef(ROOTdefWindow,0)

private:
   Int_t *C1th1choice;
   Int_t *C2th1choice;
   Int_t *C3th1choice;
   
   Int_t *C1th2choice;
   Int_t *C2th2choice;
   Int_t *C3th2choice;
   Int_t *C4th2choice;
   
   Bool_t readTH1, readTH2;
   
   TGComboBox *C1th1Combo, *C2th1Combo, *C3th1Combo;
   TGComboBox *C1th2Combo, *C2th2Combo, *C3th2Combo, *C4th2Combo;

};

/// ROOTspec selection Window class

class ROOTselectWindow : public TGTransientFrame
{
public:
  
   ROOTselectWindow(const TGWindow *p, const TGWindow *main, vector<TH1*> *TH1vec, vector<TH2*> *TH2vec, TFile* rootFile);
  
  ~ROOTselectWindow();
  
  void SearchROOTdir(TDirectory* aDir, Int_t position, Int_t depth);
  void SearchROOThist(TDirectory* aDir);
  void UpdateDirList();
  
  void SelectDir(Int_t id);
  void SelectHist(Int_t id);
  
  void Apply();
  
  void Cancel();
  
  ClassDef(ROOTselectWindow,0)

private:
  
    TGListBox *listDir;
    TGListBox *listHisto;
    TGTextButton *ApplyButton, *CancelButton;
    TH2** selectedHist;
    TFile* rFile;
    vector<TH1*> HistoVecTH1;
    vector<TH2*> HistoVecTH2;
    vector<TDirectory*> DirVec;
    vector<Int_t> DirDepthVec;
    
    Int_t DirDepth;
    
    vector<TH1*> *TH1vecAdd;
    vector<TH2*> *TH2vecAdd;

};

/// Simple Plot Window class

class SimplePlotWindow : public TGTransientFrame
{
public:
   SimplePlotWindow(const TGWindow *p, const TGWindow *main, TH1* hist);
   
   void SliderMoved();
  
  ~SimplePlotWindow();

  ClassDef(SimplePlotWindow,0)

private:
  
  TGListBox *aText;
  
  TH1* theHisto;
  
  TCanvas*  Plot_single_canvas;
  
  TGDoubleHSlider *Hslider;
  
};

#endif