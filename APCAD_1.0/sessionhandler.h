/// ****************************************************************
/// ** FILE: sessionhandler.h
/// ** Saving and loading sessions, handles root application
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#ifndef sessionhandler_h
#define sessionhandler_h 1

// Root classes
#ifndef rootclasses
#define rootclasses
#include <TROOT.h>
#include <TTree.h>
#include <TFile.h>
#include <TH2F.h>
#include <TH1F.h>
#include <TH1D.h>
#include <TF1.h>
#include <TF2.h>
#include <TList.h>
#include <TBranch.h>
#include <TApplication.h>
#endif

#include "TGWindow.h"
#include <vector>

struct parameterlist;
struct BGparameterlist;
class FitManager3D;
class MatrixReader;
class RootApp;

using std::ios;
using namespace std;

struct sessionInfo{
  Int_t respFtype;              //Detector Response function type
  Int_t tbins;
  Int_t bgtype;			//0 -> same BG for all angles, 1 -> individual backgrounds
  Int_t npars;			//number of fit parameters
  Bool_t SimFitBG;              //flag wether to simulataneously fit the Background
  Bool_t SimFitAlignment;       //flag wether to simulataneously fit the energy alignment
  Double_t* fit_startpars;
  Double_t* fit_lastpars;
  Bool_t* fixed;
  Bool_t* range;
  Double_t* fixval;
  Double_t* rangeHI;
  Double_t* rangeLO;
  Bool_t* excluded;
  Int_t GammaType;            //type of Gamma detectors:
                                //0 - full Germanium array (AGATA/GRETA-Type)
                                //1 - cylindrical Germanium Detector
  Double_t GammaGridSpacing;	//spacing of the meshpoint for numerical integration of ion trajetory
				//projections over the gamma detector solid angle
				//for gamma det type 0-> mesh in azimuth angle, value is in degree
				//for gama det type 1-> mesh in x and y on the detector front face, value is in mm
  Bool_t UseSolidAngleForDist;	//weight angular distribution by solid angle covered in polar angle bin
  Int_t data_source;		//source of experimental data:
				// 1->text file
				// 2->root file
  Char_t data_file[1024];		//file with experimental data
  Char_t stop_file[1024];		//file with the stopping matrix
  Bool_t proj_exported;
  Char_t proj_file[1024];
  Int_t part_cond_flag;		//flag wether condition on particle-like recoils is set for the stopping matrix
				//0->no condition
				//1->condition on angles
				//2->condition on coordinates (still to come..)
  Double_t part_cond[4];	//condition on particle-like recoil angles: [0]->polar angle min
				//					    [1]->polar anlge max
				//					    [2]->azimuth anlge min
				//					    [3]->azimuth anlge max
  Bool_t FeedingInPercent;	// flag wether feeder contribution are given in percent or in absolute counts
  Double_t MINUITprec;		//machine precision for the minuit minimizers
  Double_t MINUITerrDef;	//error definition for the minuit fit parameter errors (see MINUIT manual)
  Bool_t TrackFit;		//Show a window with the change of a certain parameter during Fitting
  Int_t  TrackPar;		//Index of the parameter to be tracked during Fitting
  Int_t PGphiOrder;		//maximum multipole order for fitting particle-gamma azimuth angle correlation
  
};

class SessionHandler
{
public:
  static SessionHandler* getInstance();
  //return pointer to singleton object
  
  ~SessionHandler();
  
  void StartGUISession(int argc, char** argv);
  
  void NewSession(char datfile[]);
  
  void Save(bool overwrite, char name[], bool verbose);
  
  int openfile(TFile** fname, TTree** tree, char name[], bool overwrite, bool ReadOnly, bool CreateTree);
  inline int openfile(char name[], bool overwrite, bool ReadOnly, bool CreateTree=false){return openfile(&s_file, &s_tree, name, overwrite, ReadOnly, CreateTree);};
  //open file specified in 'name' into the TFile 'fname', create/register the TTree 'tree'. Returns 0 if open is successfull.
  
  bool checkAutoSave(char name[], bool need_sessions);
  
  bool GetFileContentShortInfo(char name[], vector<sessionInfo>* desc);
  //writes descriptions of the sessions saved in the file 'name' into the vector 'desc'
  
  bool AutoSave();
    
  bool UpdateSavePars();
  // update paramters of the session to be saved to a file
  
  bool Load(char name[], int entry_sel, bool last);
  //load session from file name, if 'last' load last saved session from autosave
  
  void SetBranches(TTree* tree);

  void RegisterBranches(TTree* SessionTree, sessionInfo* Info);
  inline void RegisterBranches(TTree* SessionTree){RegisterBranches(SessionTree, &sInfo);};
  
  int GetDataDimension(char fname[]);
  
  inline void GetLast(){Load((char*) "autosave.dsam", 0, true);};
  
  void RefreshFitMan3D();
  
  /// GETTER
  inline string GetDataFile(){return sInfo.data_file;};
  inline string GetStopFile(){return sInfo.stop_file;};
  inline TFile* GetSFile(){return s_file;};
  sessionInfo* GetSInfoPointer(){return &sInfo;};
  RootApp* GetRApp(){return rApp;};
  TGWindow* GetRWin(){return reinterpret_cast<TGWindow*>(rApp);};
  TGWindow* GetSWin();
  const TGWindow* GetClRoot(){return gClient->GetRoot();};
  TGClient* GetClient(){return gClient;};
  char* GetAutosaveLoc(){return autosaveloc;};
  char* GetCWD(){return cwd;};
  
  /// SETTER
  inline void SetBGtype(int type){sInfo.bgtype=type;};
  inline void SetPartCondFlag(Bool_t flag){sInfo.part_cond_flag = flag;};
  void SetPartCond(Double_t tmin, Double_t tmax,Double_t pmin, Double_t pmax){
				sInfo.part_cond[0]=tmin;
				sInfo.part_cond[1]=tmax;
				sInfo.part_cond[2]=pmin;
				sInfo.part_cond[3]=pmax;
				sInfo.part_cond_flag = true;};
	    
/*  inline void SetPars(parameterlist list){sInfo.fit_startpars=list.start;
					      sInfo.fit_lastpars=list.last;
					      sInfo.fixed=list.fixed;
	das macht jetzt Update()!!!!	      sInfo.range=list.range;
					      sInfo.fixval=list.fixval;
					      sInfo.rangeHI=list.rangeHI;
					      sInfo.rangeLO=list.rangeLO;};
*/
  
  // DAS MACHT NUR ÄRGER HIER:
  //inline void SetDataFile(string file){sInfo.data_file=const_cast<Char_t*>(file.c_str());};
  //inline void SetStopFile(string file){sInfo.stop_file=const_cast<Char_t*>(file.c_str());};
  
  static SessionHandler* fSession;
  
private:
  SessionHandler();
  
  TFile *s_file;	//Tfile for loading sessions and saving them
  TTree *s_tree;	//its root tree for saving the session parameters
  sessionInfo sInfo;	// contains all information on the current session and is used for loading/saving from file
  
  string stop_file, data_file;
  
  bool LoadedWithoutRespType;
  
  //instances of other classes
  FitManager3D* fManager3D;
  MatrixReader* mReader;
  RootApp* rApp;
  
  parameterlist* parlist;
  
  string filename;
  
  char cwd[1024];
  char autosaveloc[1024];
  
  //branches
  TBranch        *b_npars;
  TBranch        *b_SimFitBG;
  TBranch        *b_SimFitAlignment;
  TBranch        *b_fit_startpars;
  TBranch        *b_fixed;
  TBranch        *b_range;
  TBranch        *b_rangeHI;
  TBranch        *b_rangeLO;
  TBranch        *b_data_source;
  TBranch        *b_data_file;
  TBranch        *b_stop_file; 
  TBranch	 *b_proj_exported;
  TBranch	 *b_proj_file;
  TBranch	 *b_part_cond_flag;
  TBranch	 *b_part_cond;  
  TBranch	 *b_F2;
  TBranch	 *b_F4;
  TBranch	 *b_excluded;  
  TBranch	 *b_tbins;
  TBranch	 *b_bgtype;  
  TBranch	 *b_BGregionsOrderVec;
  TBranch	 *b_BGregionsVec;
  TBranch        *b_BGFitRegions;  
  TBranch        *b_FitRegions;  
  TBranch        *b_Contaminants;  
  TBranch        *b_RecoilCondInfo;
  TBranch	 *b_RecoilHitPat;
  TBranch	 *b_RecoilHitPatAxes;
  TBranch	 *b_GammaSolidAngle;
  TBranch        *b_GammaType;
  TBranch	 *b_GammaGrid;
  TBranch	 *b_UseSolidAngleForDist;
  TBranch	 *b_Align;
  TBranch        *b_ResponseType;
  TBranch	 *b_LOIfeeder;
  TBranch	 *b_ContFeeder;
  TBranch	 *b_FeedingInPercent;
  TBranch	 *b_MINUITprec;
  TBranch	 *b_MINUITerrDef;
  TBranch	 *b_TrackFit;
  TBranch	 *b_TrackPar;
  TBranch	 *b_PGphiOrder;
  
  vector<vector<Int_t> > BGregionsOrderVec;  
  vector<vector<Int_t> > *BGregionsOrderVecPointer; 
  vector<vector<Double_t> > BGregionsVec;  
  vector<vector<Double_t> > *BGregionsVecPointer; 
  
  vector<vector<Double_t> > AlignVec;
  vector<vector<Double_t> > *AlignVecPointer;
  vector<vector<Double_t> > BGFitRegions;
  vector<vector<Double_t> > *BGFitRegionsPointer;
  vector<vector<Double_t> > FitRegions;
  vector<vector<Double_t> > *FitRegionsPointer;
  vector<vector<Double_t> > LOIfeeder;  
  vector<vector<Double_t> > *LOIfeederPointer;  
  vector<vector<Double_t> > Contaminants;  
  vector<vector<Double_t> > *ContaminantsPointer;
  vector<vector<vector<Double_t> > > ContFeeder;  
  vector<vector<vector<Double_t> > > *ContFeederPointer;  
  vector<vector<Double_t> > RecoilCondInfoVec;
  vector<vector<Double_t> > *RecoilCondInfoVecPointer;
  TList*		   	   RecoilHitPatList;
  vector<vector<Int_t> > RecoilHitPatUseWhichAxis;
  vector<vector<Int_t> > *RecoilHitPatUseWhichAxisPointer;
  vector<vector<Double_t> > GammaSolidAngle;
  vector<vector<Double_t> > *GammaSolidAnglePointer;
};

#endif