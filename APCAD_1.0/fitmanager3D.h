/// ****************************************************************
/// ** FILE: fitmanager3D.h
/// ** Manages the fit of lineshapes to experimental data, holds and
/// ** manages fit parameters
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#ifndef fitmanager3D_h
#define fitmanager3D_h 1

// Root classes
#include <TROOT.h>
#include <TTree.h>
#include <TFile.h>
#include <TH2F.h>
#include <TH1F.h>
#include <TH1D.h>
#include <TF1.h>
#include <TF2.h>
#include <TBranch.h>
#include <TApplication.h>
#include "TMinuit.h"
#include "TVirtualFitter.h"
#include "TGRedirectOutputGuard.h"
#include "TGTextView.h"
#include "RQ_OBJECT.h"
#include "TFitResultPtr.h"
#include "TFitResult.h"
#include "TMatrixTSym.h"
#include "TStopwatch.h"

//standart libraries
#include <string>
#include <cmath>
#include <time.h>

//own classes
#include "readmatrix.h"
#include "histohandler.h"
#include "globals.h"
#include "sessionhandler.h"
#include "rootapp.h"
#include "decayhandler.h" 
// #include "shapeCalculator.h"
// #include "gammaSpec.h"

using std::ios;
using namespace std;


class ShapeCalculator;
class RootApp;
class FitTracker;
class FitStatus;
class PlotWindow;
class gammaSpec;
class HistoHandler;

typedef TMatrixTSym<double> TMatrixDSym;

struct parameterlist{
  vector<Double_t> start;
  // "start" contains the fit parameters:  
  //    Gamma E0 [keV]
  //    No. of events
  //    Lifetime [ps], if shortlived
  //	Angdist F2
  //    Angdist F4
  vector<Double_t> prec;
  vector<bool> fixed;
  vector<bool> range;
  vector<Double_t> rangeHI;
  vector<Double_t> rangeLO;  
};

struct FeederStruct{
  bool IsLongLived;
  bool HasOwnAngDist;
  bool IsVisible;
  parameterlist parlist;
  //ordering of the parameters:
  //
  // contribution [percent or absolute]
  // lifeteime [ps] , if shortlifed
  // fed fraction A2, if own AngDist
  // fed fraction A4, if own AngDist
  // feeder peak E_gamma [keV], if visible
  // feeder peak A2, if visible
  // feeder peak A4, if visible
  Int_t npars;
  vector<string> parDesc;
};

struct ContaminantsStruct{
  parameterlist parlist;
  Bool_t ShortLived;
  Bool_t LongLived;
  Bool_t Stopped;
  Int_t npars;
  vector<FeederStruct> FeederVec;
};

struct BGparameterlist{
 vector<vector<Int_t> > bgo;
 vector<vector<vector<Double_t> > > start;
 vector<vector<vector<Double_t> > > prec;
 vector<vector<vector<bool> > > fixed;
 vector<vector<vector<bool> > > range;
 vector<vector<vector<Double_t> > > rangeHI;
 vector<vector<vector<Double_t> > > rangeLO;  
};

struct datapoint{
  Double_t t;           //polar angle theta
  Double_t E;           //Energy
  Double_t N;           //counts
  Double_t dN;          //error of counts
};

// extern void myFCN(Int_t &npar, Double_t *gin, Double_t &f, Double_t *par, Int_t iflag);

class FitManager3D
{
//   RQ_OBJECT("FitManager3D")
public:
  
  ~FitManager3D();
  //default destructor
  
  void AddBGRegion(int tbin);
   
  void AddContaminant(vector<Double_t> pars);
  
  void ApplyPars(parameterlist* plist);
  // Apply a set of start parameters
  
  void AutoSetFitRegions();
  //automatically sets regions for the lineshape fit
  
  void CheckForNewPars(const vector<Double_t> par);
  void CheckForNewPars(const Double_t* par);
  //check if parameters have changed. Input is a MERGED parameter list, it is comapred to the "lastpar" arrays of all spectra (bg, fit, contaminants)
  
  void ConstructCommonParList();
  //Adds parameter lists from background, lineshape of interest, angular distributions and contaminants to a common one for the fit procedure

  void CountNFitBins();
  //count number of bins used for the fit of the lineshape (used to determine NDF for chi²)
  
  Int_t CountNFreePars();
  //counts and return number of free (non-fixed) fit parameters 
  
  void CreateBGparsLUT();
  //create Lookup-table for background paramters

  void DistributeCommonParList(parameterlist plist);
  inline void DistributeCommonParList(){DistributeCommonParList(CommonParList);};
  //inverse of ConstructCommonParList
  
  void ExportFit();
  //export the fit to an ASCII file or root histogram
  
  void Fit(int meth, int stepmax, int MinosPar=0);
  //performs the fit
  
  void FitBG(gammaSpec* spec, int tbin, int region, bool verbose=true);
  //fit backgroung to data of angle bin tbin and save the result in spectrum 'spec'. Start values and bg order taken from BGstartpars and BGorder
   
  void FixPar(int i, Double_t val);
  void FixPar(int i){FixPar(i, CommonParList.start[i]);};
  //fix parameter i to value value
 
  void FreePar(int i);
  //Remove any restrictions on parameter i
  
  void FTrackerClosed(){FTracker = NULL;};
  
  void FStatusClosed(){FStatus = NULL;};
  
  Double_t GetCountsOverBG(int th, int Elo, int Ehi, bool refreshFunction=false);
  Double_t GetCountsOverBGtotal(int Elo, int Ehi, bool refreshFunction=false);
  //Returns the integral of the spectrum minus the background, counted in the exp. data spectrum
  
  TH2F* GetData();
  //return root histogramm with experimental Data
  
  TH1F* GetData(int th);
  //return root histogramm with experimental Data for angle bin th
  
  TH1F* GetDataRange(int th);
  //return root histogramm with experimental Data for angle bin th showing only the data within the fit region
  
  Double_t GetFCN(vector<Double_t> pars);
  Double_t GetFCN(){return GetFCN(CommonParList.start);};
  
  TH2F* GetFitHisto(bool refreshFunction=true);
  
  TH1F* GetFitHisto(int th, bool refreshFunction=true);
  
  TH1F* GetFitResidualDist(int th, Double_t firstEbin=-1, Double_t lastEbin=-1, bool refreshFunction=true);
  
  TH2F* GetFitResidualHisto(bool refreshFunction=true);
  
  TH1F* GetFitResidualHisto(int th, bool refreshFunction);
  TH1F* GetFitResidualHistoRange(int th, bool refreshFunction);
  
  Double_t GetFitResidualMean(int th, Double_t firstE=-1, Double_t lastE=-1);
  
  void GetComponents(vector<vector<TH1F*> >* SpecVec);
  
  Int_t GetNBGFitRegions(Int_t theta, Int_t region);
  
  void GetSingleShapeHistos(vector<vector<TH1F*> >* SpecVec);
  
  static FitManager3D* getInstance();
  //return pointer to singleton object
  
  void InitParList(parameterlist* plist, int n_parameters, bool radio=false);
  //initialize parameter list "plist" for a lineshape
  
  void DeleteParList(parameterlist* plist);
  //delete parameter list
  
  void RemoveParListEntry(parameterlist* plist, int n);
  //remove entry in parameter list at position n
  
  void InsertParListEntry(parameterlist* plist, int n);
  //insert entry in parameter list at position n
  
  void CopyPar(parameterlist* p2, int n2, parameterlist* p1, int n1);
  //copies parameter n1 from list p1 to parameter n2 from list p2
  
  void InitBGPars();
  //initialize parameters for background description
  void InitBGPars(int tbin, int region, int bgo);
  //initialize parameters for background description for polar angle bin tbin and fit region 'region' for a bg polynome of order bgo
  
  void InitDetPars(int oldRType);
  void InitDetPars(){InitDetPars(-1);};
  //initialize parameters for Detector properties, the old response function type was oldRType
  
  Bool_t IsInFitRegion(Int_t t, Int_t e);
  //return wether angle bin t energy bin e is inside a fit region
  
  void PlotOneAngle(Double_t theta);
  //plot gamma spectrum for angle theta only
  
  void Plot3D();
  // plot 3D gamma spectrum
  
  void PrintPars();
  
  void RangePar(int i, Double_t lo, Double_t hi);
  //limit parameter i to values from lo to hi
  
  void ReadData3DFromText(char name[]);
  //reads experimental data from a ASCII file specified in 'name'
  
  void RemoveBGRegion(Int_t tbin, Int_t region, bool RemoveFromRegionVec);
  
  void RemoveContaminant(int sel);
  
  void SetBGoneforall(vector<Double_t> BGpars, int region);
  //set polynomial background of order bg_order for all angle theta, specified by parameters in BGpars, covariance matrix of parameters given in BGcov
  
  void SetBGoneforall(gammaSpec* spec);
  //set the spectrum in 'spec' as background for all angles theta
  
  void SetBGoneTheta(vector<Double_t> BGpars, int t, int region);
  //set polynomial background of order bg_order species by parameters in BGpars for polar angle theta bin t, covariance matrix of parameters given in BGcov
  
  void SetBGstartpars(int tbin, int region, vector<Double_t>);
  
  void SetResponseFuncType(int num);
  //set detector response function type
  
  void SetSimFitAlignment(bool sf);
  //set whether or not to fit the energy alignment simultaneously
  
  void SetPGphiOrder(int n);
  //set maximum multipole order for particle-gamma angular correlation in phi
  
  void UnFixPar(int i);
  //unfix parameter i
  
  void UnRangePar(int i);
  //remove limits for parameter i
  
  void RebuildSCalc();
  //Destroy and re-create ShapeCalculator object. Necessary of number of parameters changed (Feeder/contaminant added, PGphiOrder changed) or number of time-bins changed (AngDists, Decayfuncs change)
      
  void WriteFileOneAngle(Int_t tbin, char name[]);
  //write data, fit and background for angel 'theta' to file
  
  void Write3Dfile(char name[]);
  //write data, fit and background for full 3D spectrum to file

  /// GETTER
  //generals

  //angle bins
  inline int GetThetaBins(){return ThetaBins;};
  inline Double_t GetThetaMax(){return Tmax;};
  inline Double_t GetThetaMin(){return Tmin;};
  inline Double_t GetTheta(int i){return ThetaBinCenters[i];};
  Int_t  GetThetaBin(float f);
  inline Double_t GetThetaLowEdge(int i){return ThetaBinLowEdges[i];};
  inline Double_t GetThetaHighEdge(int i){return ThetaBinLowEdges[i+1];};
  inline Double_t GetThetaBinWidth(int i){return ThetaBinWidths[i];};
  
  //energy bins
  inline int GetEBins(){return Ebins;};
  inline Double_t GetEMax(){return Emax;};
  inline Double_t GetEMin(){return Emin;};
  inline Double_t GetERes(){return Eres;};
  
  //spectra
  inline gammaSpec* GetExpData(){return dataExp;};
  inline gammaSpec* GetExpDataError(){return dataExpErr;};
  Double_t GetExpDataCont(int i, int j);
  Double_t GetExpDataErrorSquare(int i, int j);
  inline gammaSpec* GetSumSpec(){return SumSpec;};
  inline ShapeCalculator* GetSCalc(){return SCalc;};
  //spectrum alignment
  inline Double_t GetAlignment(Int_t t){if(t<ThetaBins) return Alignment[t]; else return 0;};
  inline vector<Double_t>* GetAlignPointer(){return &Alignment;};
  
  //force full spectrum re-calculation
  inline bool NeedRefresh(){return FunctionRefresh;};
  inline void SetRefresh(bool f){FunctionRefresh = f;};
  
  //background
  inline gammaSpec* GetBGoneTheta(){return bg_onetheta;};
  inline Int_t GetBGorder(int t, int region){return (BGparlist.bgo)[t][region-1];}; 
  inline Int_t GetBGorder(){return (BGparlist.bgo)[BGfitCurTbin][BGfitCurRegion-1];};
  inline vector<vector<Int_t> > GetBGOs(){return BGparlist.bgo;};
  inline void SetBGorder(int t, int region, int bgo){BGparlist.bgo[t][region-1]=bgo;};
  inline int GetNParsBG(){return n_pars_bg;};
  inline void SetNParsBG(int n_Pars){n_pars_bg = n_Pars;};
  inline void AddNParsBG(int n_Pars){n_pars_bg += n_Pars;};
  inline vector<vector<Double_t> >* GetBGRegions(){return &BGregions;};
  inline Double_t GetBGRegion(int i, int j){return BGregions[i][j];};
  inline vector<Double_t>* GetCurrentBGRegions(){return &(BGregions[BGfitCurTbin]);};
  inline vector<vector<Double_t > >* GetBGFitRegions(){return &BGFitRegions;};
  inline vector<Double_t> GetCurrentBGFitRegions(){return BGFitRegions[BGfitCurTbin];};
  inline vector<Double_t> GetBGstartpars(int t, int region){return (BGparlist.start)[t][region-1];};
  inline Int_t GetBGLUT(int parNo, int sel){return BGparsLUT[parNo][sel];};
  inline BGparameterlist* GetBGparlistPointer(){return &BGparlist;};
  inline int GetBGfirstPar(int i, int j){return BGfirstPar[i][j] + n_pars_det + n_pars_alignment;};//return index of first parameter for background for angle i, region j in a full parameter list
  
  //fit
  inline char* GetRespFuncTypeDescription(int i){return RespFunctype_description[i];};
  inline char* GetRespParDescription(int i, int j){return respPar_description[i][j];};
  inline char* GetParDescriptionShortLived(int i){return par_description_shortlived[i];};
  inline char* GetParDescriptionLongLived(int i){return par_description_longlived[i];};
  inline char* GetParDescriptionStopped(int i){return par_description_stopped[i];};
  inline char* GetParDescriptionAngDist(int i){return par_description_AngDist[i];};
  inline char* GetDetParDescription(int i){return detPar_description[i];};
  inline int GetNParsShapeShortLived(){return n_pars_shape_shortlived;};  
  inline int GetNParsShapeLongLived(){return n_pars_shape_longlived;};  
  inline int GetNParsShapeStopped(){return n_pars_shape_stopped;};  
  inline int GetNParsAngDist(){return n_pars_angDist;};  
  inline int GetNParsAlignment(){return n_pars_alignment;};  
  inline int GetNParsResp(int i){return n_parsResp[i];};  
  inline int GetNParsResp(){return n_parsResp[sHandler->GetSInfoPointer()->respFtype];};  
  inline int GetMaxNParsResp(){return n_pars_resp_max;}; 
  inline int GetNPars(){return nPars;};  
  inline void AddNPars(int n_Pars){nPars += n_Pars;};
  inline int GetNParsDet(){return n_pars_det;};
  inline parameterlist GetFitParList(){return FitParlist;};
  inline parameterlist* GetFitParListPointer(){return &FitParlist;};
  inline parameterlist GetDetParList(){return DetParList;};
  inline parameterlist* GetParlistPointer(){return &CommonParList;};
  inline vector<Double_t> GetStartPars(){return CommonParList.start;};
  inline Double_t GetStartPar(Int_t i){return (CommonParList.start)[i];};
  inline vector<Double_t> GetPrecs(){return CommonParList.prec;};
  inline Bool_t IsFixed(int i){return CommonParList.fixed[i];};
  inline Bool_t IsRanged(int i){return CommonParList.range[i];};
  inline Double_t GetRangeLO(int i){return CommonParList.rangeLO[i];};
  inline Double_t GetRangeHI(int i){return CommonParList.rangeHI[i];};
  inline vector<vector<Double_t > >* GetFitRegions(){return &FitRegions;};
  inline bool* GetExcludedAngles(){return ExcludedAngles;};
  inline bool IsExcluded(int i){return ExcludedAngles[i];};
  inline vector<ContaminantsStruct>* GetContVec(){return &ContList;};
  inline vector<FeederStruct>* GetLOIFeeders(){return &LOIFeederList;};
  inline void AddLOIFeeder(FeederStruct newFeeder){LOIFeederList.push_back(newFeeder);};
  inline void AddContFeeder(Int_t cont, FeederStruct newFeeder){ContList[cont].FeederVec.push_back(newFeeder);};
  inline vector<vector<Double_t> >* GetContaminantsPointer(){return &Contaminants;};
  inline Int_t GetNFitBins(){return nFitBins;};
  inline FitTracker* GetFTracker(){return FTracker;};
  inline FitStatus* GetFStatus(){return FStatus;};
  inline int GetNThreadsFit(){return nThreadsShape;};
  inline bool GetCancelFit(){return CancelFit;};
  inline bool GetShowShapeAtFit(){return ShowShapeAtFit;};
  inline PlotWindow* GetFitFramPlotWin(){return FitFramePlotWindow;};
  inline Double_t GetLastFCNshown(){return LastFCNshown;};
  inline Double_t GetLastFCN(){return LastFCN;};
  inline parameterlist* GetAlignmentParListPointer(){return &AlignmentParList;};
  inline parameterlist GetAlignmentParList(){return AlignmentParList;};
  inline int GetPGphiOrder(){return PGphiOrder;};
  
  /// SETTER
  inline void SetStartPars(vector<Double_t> pars){  for(int i=0; i<nPars; i++){
                                               CommonParList.start[i]=pars[i];
                                             }
                                          };
  inline void SetStartPars(Double_t* pars){  for(int i=0; i<nPars; i++){
                                               CommonParList.start[i]=pars[i];
                                             }
                                          };
  inline void SetPrecs(vector<Double_t> precs){  for(int i=0; i<nPars; i++){
						CommonParList.prec[i]=precs[i]; 
					      }
					    }; 
  inline void SetPrecs(Double_t* precs){  for(int i=0; i<nPars; i++){
						CommonParList.prec[i]=precs[i]; 
					      }
					    }; 
                                          
  inline void SetExcludedAngles(Bool_t* excl){  for(int i=0; i<ThetaBins; i++){
						  ExcludedAngles[i]=excl[i];
						}
					      };
                                              
  inline void SetStartPar(Int_t i, Double_t par){CommonParList.start[i]=par;};
                                          
  inline void SetAlignment(Int_t t, Double_t val){if(t<ThetaBins) Alignment[t]=val;}
  
  inline void ApplyPars(){ApplyPars(&CommonParList);};
  // give start values to the fit function
  
  inline void SetCancelFit(){CancelFit=true;};
  inline void SetShowShapeAtFit(bool s){ShowShapeAtFit=s;};
  inline void SetFitFramPlotWin(PlotWindow* pw){FitFramePlotWindow=pw;};
  inline void SetLastFCNshown(Double_t f){LastFCNshown=f;};
  inline void SetNParsAlignment(int n){n_pars_alignment=n;};  
  
  void SetPipeGuard(TGRedirectOutputGuard* g){PipeGuard = g;};
  void SetPipeOut(TGTextView* o){PipeOut = o;};
  void SetRApp(RootApp* r){rApp = r;};
  void SetNThreadsFit(int n);
    
  //Public variables
  static int n_RespFuncTypes;
  static FitManager3D* fFitter;  
  
private:
  FitManager3D();
  
  HistoHandler* histo;
  SessionHandler* sHandler;
  
  MatrixReader* reader;
  RootApp* rApp;
  FitTracker* FTracker;
  FitStatus* FStatus;
  ShapeCalculator* SCalc;
  
  // background
  TVirtualFitter* BGFitter;
  TH1F* BGdata;
  BGparameterlist BGparlist;
  int BGfitRegions;                //no of regions for background fit
  vector<vector<Double_t > > BGFitRegions; //array of fit regions point vectors
  vector<vector<Double_t > > BGregions;	//vector of vector with bg region boundaries (not fit regions, but regions for a BG polynome to be applied)
  int n_pars_bg;                	//Number of Fit parameters for background
  int BGfitCurTbin, BGfitCurRegion;
  
  vector<vector<Int_t> > BGparsLUT;  //Lookup-table for background parameters: number in common parlist paramter number i belonging to a certain BAckground parameter,
                                         // BGparLUT[i]={theta, region, coeff-#} means the i-th entry in common par list belongs to the (coeff-#)-th bg parameter of region 'region' of polar angle 'theta'
  vector<vector<int> > BGfirstPar;       //list with the index of the first paramter in the common par list belonging to a certain angle and bg region, that is
                                //BGfirstPar[1, 0]=15 means the first paramter for the background of angle bin 1 (=the 2nd angle bin) and region 0 (=first region) is parameter# n_pars_det+15 in the common
                                //par list. Remember to add the number of detector parameters to the value from BGfirstPar
  
  //fit
  parameterlist CommonParList;
  parameterlist FitParlist;
  parameterlist DetParList;
  parameterlist AlignmentParList;
  char** par_description_shortlived;
  char** par_description_longlived;
  char** par_description_stopped;
  char** par_description_AngDist;
  char** RespFunctype_description;
  char** detPar_description;
  char*** respPar_description;
  Int_t n_pars_shape_shortlived;
  Int_t n_pars_shape_longlived;
  Int_t n_pars_shape_stopped;
  Int_t n_pars_angDist;   //Number of Fit parameters for angular distribution
  Int_t n_pars_alignment;
  Int_t* n_parsResp;
  int n_pars_resp_max;
  int n_pars_det;       //Number of Fit parameters for detector properties (response)
  vector<vector<Double_t > > FitRegions;
  bool* ExcludedAngles;
  Int_t nFitBins;
  vector<vector<Double_t> > Contaminants;
  TMinuit* minuit;
  TGRedirectOutputGuard* PipeGuard;
  TGTextView* PipeOut;
  bool ShowShapeAtFit;
  PlotWindow* FitFramePlotWindow;
  Double_t LastFCNshown;
  Double_t LastFCN;
  Bool_t FitAngDistPhi;	//flag whether fit the particle-gamma phi-correlation
  
  //vector of contaminants
  vector<ContaminantsStruct> ContList;
  
  //vector of feeders of the LOI
  vector<FeederStruct> LOIFeederList;
    
  //Data
  Double_t Emax;
  Double_t Emin;
  Double_t Eres;
  Double_t Tmin;
  Double_t Tmax;
  int Ebins;
  int ThetaBins;            //number of polar angle bins
  vector<Double_t> ThetaBinCenters;
  vector<Double_t> ThetaBinLowEdges;
  vector<Double_t> ThetaBinWidths;
  Int_t nPars, lastNPars;
  vector<Double_t> Alignment;	//Alignment of spectra for every angular bin: Offset for rest energy
  gammaSpec* SumSpec;
  gammaSpec* dataExp;    // experimental data 2D array
  gammaSpec* dataExpErr;    // experimental data Error 2D array
  gammaSpec* bg_onetheta;    // one-dimensional spectrum for BG calculation / fitting
  
  //generals
  bool FunctionRefresh;
  bool CancelFit;
  int nThreadsShape;
  int PGphiOrder;		//maximum multipole order for particle-gamma angular correlation in phi

};

#endif
