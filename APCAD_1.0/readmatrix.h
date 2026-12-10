/// **********************************************************************
/// ** FILE: readmatrix.h
/// ** Loading and storing stopping matrices, handling projections, 
/// ** do trace selection
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// ***********************************************************************

#ifndef readmatrix_h
#define readmatrix_h 1

#include <vector>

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
#include <TVector3.h>
#include <TRotation.h>

#include "decayhandler.h"
#include "histohandler.h"

//to find number of cores
#ifdef _WIN32
#include <windows.h>
#elif MACOS
#include <sys/param.h>
#include <sys/sysctl.h>
#else
#include <unistd.h>
#endif

using std::ios;
using namespace std;

struct traceInfo{
  float	    vertex[3];
  float	    ExitTtheta;
  float	    ExitTphi;
  float	    ExitTbeta;
  float	    ExitTkinE;
  float	    ExitTpoint[3];
  float	    ExitBtheta;
  float	    ExitBphi;
  float	    ExitBbeta;
  float	    ExitBkinE;
  float	    ExitBpoint[3];
  Bool_t    bLikeStopped;
  Bool_t    bLikeEscaped;
  Bool_t    tLikeStopped;
  Bool_t    tLikeEscaped;
};

struct stopmatentry{
  Double_t N;
};

struct stopmat{
  vector<vector<stopmatentry> > dat;	//2D array [t][v]
  vector<Double_t> tsum;	//number of entries for a certain time t
};
  
struct DopplerShiftDist{
//   float v;  //velocity
  float shift; //doppler-shift: E'=E*(1+shift)
  float p;  //probability of value for doppler shift
};

struct LegendrePolynome{
  float P2;
  float P4;
};

typedef DopplerShiftDist* ShiftDist;

class SessionHandler;
class FitManager3D;
class ProgressWindow;

class MatrixReader
{
public:
  static MatrixReader* getInstance();
  ~MatrixReader();
  
  bool read(char stopfile[]);
  //reads root-trees from files, filename given in argument. Returns true on success, false on failure.
  
  bool readStopFileInfo(TFile* f_file, bool radio);
  //reads info tree from stop-file

  void ApplyPartConds(bool radio=true);
  //apply all conditions on recoils
  
  void ApplyPartCircCond(vector<Double_t>* CondInfo, bool radio=true);
  void ApplyPartRectCond(vector<Double_t> *CondInfo, bool radio=true);
  //sorts out ion tracks for that the condition on the recoiling ion direction isn't fullfilled.
  
  vector<Int_t> ApplyPartCircCond(vector<traceInfo>* datavec, vector<Double_t>* CondInfo, bool radio=true); 
  vector<Int_t> ApplyPartRectCond(vector<traceInfo>* datavec, vector<Double_t>* CondInfo, bool radio=true); 
  
  void ApplyRecoilHitPattern(int idx, int UseWhichAxis, bool radio);
  //sort out traces hitting the idx'th detector in order to match a given hitpattern
  
  Double_t OmegaCorr(TVector3 IonPos,TVector3 DetPos, TVector3 DiffVec); // Function calculating correction factor the perceived solid angle element
 
  Double_t GetP2(TVector3 IonPos,TVector3 DetPos, TVector3 Photoemission, TVector3 VeloVector);
  
  Double_t GetP4(TVector3 IonPos,TVector3 DetPos, TVector3 Photoemission, TVector3 VeloVector);
  
  void CreateDummyStopFile();
  //Create a Stop-File
  
  void InitProjections();
  
  void InitPolarAngles(int th);
  
  void AddGammaDetector(int th, vector<Double_t> pars);
  
  void RemoveGammaDetector(int th, int index);
  
  void UpdateSolidAngles();
  
  void ClearProjections();
  
  void DoAllProjections();
  //projects the ion traces for all recoil detector conditions
  
  void ExportProjections();
  
  void ImportProjections(char fname[]);
    
  void ProjectDummy();
  
  void GetEmptyStopmat(stopmat* mat);
  inline stopmat GetEmptyStopmat(){stopmat* projection = new stopmat; GetEmptyStopmat(projection); return *projection;};
  //returns an empty stopping matrix
  
  void GetEmptyLegendrePolynomeHist(vector<vector<LegendrePolynome> > *poHist);
  
  void ClearStopMat(stopmat* mat);
  //clears stopping matrix
    
  void DeleteStopMat(stopmat* mat);
  //deletes stopping matirx
    
  ShiftDist GetEmptyShiftDist();
  //returns an empty time distribution
  
  void ClearShiftDist(ShiftDist vdist);
  
  int GetTBin(float t);
  int GetShiftBin(Double_t t);
  
  Bool_t IncrementProgressBar(Double_t* status);
  
  int getNumCores();
  //number of CPU cores
  
  TH1D* GetTimeDist(Double_t vel, TH2F* mat);
  //returns time distribution for a certain velocity 'vel' (beta in terms of c) from projection of 2d-Histogramm 'mat'
  
  void WriteShiftDist2File(char name[], ShiftDist spec);
  //writes velocity distribution 'spec' to file 'name'
  
  void PrintShiftDist(ShiftDist spec);
  //writes shift dist spec to the console
  
  void PlotShiftDist(ShiftDist spec);
  //plots velocity distribution 'spec' using gnuplot
  
  int GetNumAccpetedTraces();
  //get number of traces available/selected by particle counters
  
    
/// GETTER

  Int_t GetNprojThreads(){return nProjThreads;};

  //time
  Double_t GetTsRes(){return tRes;};
  Double_t GetTsMax(){return tMax;};
  int GetTimesBins(){return time_bins;};
  Double_t GetProposedExtTime(){return ProposedExtTime;};
  Double_t GetProposedExtTRes(){return ProposedExtTRes;};
  Double_t GetExtTime(){return ExtTime;};
  Double_t GetExtTRes(){return ExtTRes;};
  Int_t GetExtTimesBins(){return ExtTime_bins;};
  
  //shift
  Double_t GetShiftRes(){return shiftRes;};
  Double_t GetShiftMax(){return shiftMax;};
  int GetShiftBins(){return shift_bins;};
  Int_t GetHighestFilledShiftBin(){return AbsHighestFilledShiftBin;};
  Int_t GetLowestFilledShiftBin(){return AbsLowestFilledShiftBin;};
  Int_t GetHighestFilledShiftBin(int t){return HighestFilledShiftBin[t];};
  Int_t GetLowestFilledShiftBin(int t){return LowestFilledShiftBin[t];};
  Int_t GetHighestFilledShiftBin(int theta, int time){return HighestFilledShiftBinPerTime[theta][time];};
  Int_t GetLowestFilledShiftBin(int theta, int time){return LowestFilledShiftBinPerTime[theta][time];};
  
  //projection
  Bool_t GetProposedExitVelDopplerCorr(){return ProposedExitVelDopplerCorr;};
  Bool_t GetExitVelDopplerCorr(){return ExitVelDopplerCorr;};
  Bool_t GetTrackBeamLike(){return TrackBeamLike;};
  Double_t GetProposedExitVelError(){return ProposedExitVelError;};
  Double_t GetExitVelError(){return ExitVelError;};
  Double_t GetProposedExitVelOffset(){return ProposedExitVelOffset;};
  Double_t GetExitVelOffset(){return ExitVelOffset;};
  Double_t GetProposedDeExcPositionOffset(){return ProposedDeExcPositionOffset;};
  Double_t GetDeExcPositionOffset(){return DeExcPositionOffset;};
  Double_t GetProposedTargetLongPos(){return ProposedTargetLongPos;};
  Double_t GetTargetLongPos(){return TargetLongPos;};
  Double_t GetProposedBeamXPos(){return ProposedBeamXPos;};
  TVector3 GetBeamPosVec(){return TVector3(ProposedBeamXPos, ProposedBeamYPos, ProposedTargetLongPos);};
  Double_t GetBeamXPos(){return BeamXPos;};
  Double_t GetProposedBeamYPos(){return ProposedBeamYPos;};
  Double_t GetBeamYPos(){return BeamYPos;};
  Double_t GetProposedPosRes(){return ProposedPosRes;};
  Double_t GetPosRes(){return PosRes;};
  Bool_t GetProposedBetaMeasured(){return ProposedBetaMeasured;};
  Bool_t GetBetaMeasured(){return BetaMeasured;};
  Double_t GetProposedBetaFixedVal(){return ProposedBetaFixedVal;};
  Double_t GetBetaFixedVal(){return BetaFixedVal;};
  Bool_t GetProposedVertexKnown(){return ProposedVertexKnown;};
  Bool_t GetVertexKnown(){return VertexKnown;};
  Bool_t GetProposedIonDirMeasured(){return ProposedIonDirMeasured;};
  Bool_t GetIonDirMeasured(){return IonDirMeasured;};
  Int_t GetNumTracesUsed(){return NumTracesUsed;};
  
  stopmat* GetProjections(){return projections[0];};
  stopmat* GetProjections(int i){return projections[i];};
  stopmat** GetProjectionsAll(){return projections;};
  const stopmat* GetProjectionsConst(){return projections[0];};
  const stopmat* GetProjectionsConst(int i){return projections[i];};
  vector<traceInfo>* GetTraceInfoVecAdd(){return &TraceInfoVec;};
  Int_t GetProposedNProjections(){return ProposedNProjections;};
  Int_t GetNprojections(){return nProjections;};
  
  //gamma detectors
  Int_t GetGammaType(){return GammaType;}; 
  inline vector<Double_t>* GetGammaSolidInfoAdd(int i){return &(GammaSolidInfo[i]);};
  inline Double_t GetOmega(int i){return Omega[i];}; //solid angle covered at theta bin i
  
  //particle detectors
  inline vector<vector<Double_t> >* GetRecoilCondInfo(){return &RecoilCondInfoVec;};
  inline vector<vector<Double_t> > GetGammaSolidInfo(){return GammaSolidInfo;};
  inline vector<vector<Double_t> >* GetGammaSolidInfoAdd(){return &GammaSolidInfo;};
  inline vector<Double_t> GetOmega(){return Omega;};
  inline bool NeedNewProjections(){return NeedProjectionUpdate;};
  inline bool TracesAreRead(){return TracesRead;};
  inline Double_t GetGammaGridSpacing(){return GammaGridSpacing;};
  inline vector<vector<vector<Double_t> > >* GetAcceptedTraces(){return &AcceptedTracesVec;};
  vector<vector<Int_t> >* GetRecoilGatedData(){return &RecoilGatedData;};
  vector<TH2*>* GetRecoilHitPatHists(){return &RecoilHitPatHists;};
  vector<Int_t>* GetRecoilHitPatUseWhichAxis(){return &RecoilHitPatUseWhichAxis;};
  
  //Legendre Polynomials
  inline double GetLegendreP2(int theta_bin, int time_bin){return LegendrePolynomeHist[theta_bin][time_bin].P2;};
  inline double GetLegendreP4(int theta_bin, int time_bin){return LegendrePolynomeHist[theta_bin][time_bin].P4;};
  inline vector<vector<LegendrePolynome> > GetLegendreP(){return LegendrePolynomeHist;};
  inline vector<vector<LegendrePolynome> >* GetLegendrePadd(){return &LegendrePolynomeHist;};
  
  //target
  Int_t GetNLayers(){return n_layers;};
  Double_t GetLayerThick(int i){return layer_thick[i];};
  Char_t* GetLayerMat(int i){return layer_mat[i];};
  
/// Setter
  inline void SetNeedNewProjections(){NeedProjectionUpdate=true;};
  inline void SetThetaBins(Int_t t){theta_bins=t;};
  inline void SetGammaGridSpacing(Double_t dx){GammaGridSpacing=dx;};
  inline void ProposeExtTime(Double_t t){ProposedExtTime = t;};
  inline void ProposeExtTRes(Double_t t){ProposedExtTRes = t;};
  inline void ProposeExitVelDopplerCorr(Bool_t corr){ProposedExitVelDopplerCorr=corr;};
  inline void ProposeExitVelError(Double_t dv){ProposedExitVelError=dv;};
  inline void ProposeExitVelOffset(Double_t dv){ProposedExitVelOffset=dv;};
  inline void ProposeDeExcPositionOffset(Double_t dv){ProposedDeExcPositionOffset=dv;};
  inline void ProposeTargetLongPos(Double_t dv){ProposedTargetLongPos=dv;};
  inline void ProposeBeamPos(Double_t x, Double_t y){ProposedBeamXPos=x; ProposedBeamYPos=y;};
  inline void ProposePosRes(Double_t r){ProposedPosRes=r;};
  inline void ProposeVertexKnown(Bool_t v){ProposedVertexKnown=v;};
  inline void ProposeBetaMeasured(Bool_t v){ProposedBetaMeasured=v;};
  inline void ProposeBetaFixedVal(Double_t x){ProposedBetaFixedVal=x;};
  inline void ProposeIonDirMeasured(Bool_t x){ProposedIonDirMeasured=x;};
  inline void ProposeNProjections(Int_t n){ProposedNProjections=n;};
  
  inline void SetAbsLowestFilledShiftBin(int b){AbsLowestFilledShiftBin=b;};
  inline void SetAbsHighestFilledShiftBin(int b){AbsHighestFilledShiftBin=b;};
  inline void SetLowestFilledShiftBin(int theta, int b){LowestFilledShiftBin[theta]=b;};
  inline void SetHighestFilledShiftBin(int theta, int b){HighestFilledShiftBin[theta]=b;};
  inline void SetLowestFilledShiftBinPerTime(int theta, int time, int b){LowestFilledShiftBinPerTime[theta][time]=b;};
  inline void SetHighestFilledShiftBinPerTime(int theta, int time, int b){HighestFilledShiftBinPerTime[theta][time]=b;};
  inline void SetNprojThreads(Int_t nT){nProjThreads = nT;};
  inline void SetNumTracesUsed(Int_t nU){NumTracesUsed = nU;};
  
  Double_t PI;
  
  void SetGammaType(int t){GammaType=t;};
  
  static MatrixReader* fReader;
  
private:
  //default constructor
  MatrixReader();
  
  // Declaration of leaf types
  vector<Float_t>  *layerVecPointer;
  Float_t	    vertex[3];
  Float_t          ExitTtheta;
  Float_t          ExitTphi;
  Float_t          ExitTbeta;
  Float_t          ExitTkinE;
  Float_t          ExitTpoint[3];
  Float_t          ExitBtheta;
  Float_t          ExitBphi;
  Float_t          ExitBbeta;
  Float_t          ExitBkinE;
  Float_t          ExitBpoint[3];
  Bool_t	    tLikeStopped;
  Bool_t	    tLikeEscaped;
  Bool_t	    bLikeStopped;
  Bool_t	    bLikeEscaped;
  Bool_t	    TrackBeamLike;
  Float_t*	    layer_thick;
  Char_t	    layer_mat1[100];
  Char_t	    layer_mat2[100];
  Char_t	    layer_mat3[100];
  Char_t	    layer_mat4[100];
  Char_t	    layer_mat5[100];
  
  Int_t		    n_layers;
  
  // List of branches
  TBranch        *b_layer;
  TBranch        *b_vertex;
  TBranch        *b_exitTtheta; 
  TBranch        *b_tLikeStopped; 
  TBranch        *b_tLikeEscaped; 
  TBranch        *b_bLikeStopped; 
  TBranch        *b_bLikeEscaped;
  TBranch        *b_exitTphi; 
  TBranch        *b_exitTbeta; 
  TBranch        *b_exitTkinE; 
  TBranch        *b_exitTpoint; 
  TBranch        *b_exitBtheta; 
  TBranch        *b_exitBphi; 
  TBranch        *b_exitBbeta; 
  TBranch        *b_exitBkinE; 
  TBranch        *b_exitBpoint; 
  TBranch        *b_TrackBeamLike;
  TBranch        *b_nLayers;
  TBranch        *b_layer_mat1;
  TBranch        *b_layer_mat2;
  TBranch        *b_layer_mat3;
  TBranch        *b_layer_mat4;
  TBranch        *b_layer_mat5;
  TBranch        *b_layer_thick;
  TBranch        *b_TimeRes;
  TBranch        *b_MaxTime;
  TBranch        *b_MaxBeta;
   
  SessionHandler* sHandler;
  
  Double_t tRes;	//time resolution of the stopping matrix, the projections (for the time ions are inside the target), decay functions
  Double_t tMax;	//maximum time of the stopping matrix, the projections (for the time ions are inside the target), decay functions
  Double_t shiftRes;	//resolution of the relative doppler shift in the stopping matrices and shift distributions
  Double_t shiftMax;	//maximum relative doppler shift in the stopping matrices and shift distributions
  Double_t VMAX;
  Double_t cTimesPS;	//speed of light times one picosecond in millimeter;
  Double_t ProposedExtTime;	//Time for tracking ions after they are stopped / have left the target to be used for the next projection
  Double_t ProposedExtTRes;	//Time resolution for tracking ions after they are stopped / have left the target to be used for the next projection
  Double_t ExtTime;	//Time for tracking ions after they are stopped / have left the target
  Double_t ExtTRes;	//Time resolution for tracking ions after they are stopped / have left the target
  Int_t ExtTime_bins;
  int theta_bins;
  int time_bins;
  int shift_bins;
  Bool_t ProposedExitVelDopplerCorr;	//Flag whether a Doppler correction on the velocity of the ions leaving the target should be performed for the next projection
  Bool_t ExitVelDopplerCorr;		//Flag whether a Doppler correction on the velocity of the ions leaving the target is performed
  Double_t ProposedExitVelError; 	//Uncertainty of the velocity used for the Doppler-Correction to be used for the next projection
  Double_t ExitVelError; 		//Uncertainty of the velocity used for the Doppler-Correction
  Double_t ProposedExitVelOffset; 	//Offset of the velocity used for the Doppler-Correction to be used for the next projection
  Double_t ExitVelOffset; 		//Offset of the velocity used for the Doppler-Correction
  Double_t ProposedDeExcPositionOffset; //Offset of the z-coordinate (along beam-line) assumed for the emission point of the gamma-ray used for the Doppler-Correction to be used for the next projection
  Double_t DeExcPositionOffset; 	//Offset of the z-coordinate (along beam-line) assumed for the emission point of the gamma-ray used for the Doppler-Correction
  Double_t ProposedTargetLongPos;	//Offset for target position. 0=centeres at origin, + -> shifted downstream, - -> shifted upstream to be used for the next projection
  Double_t TargetLongPos;		//Offset for target position. 0=centeres at origin, + -> shifted downstream, - -> shifted upstream
  Double_t ProposedBeamXPos;		//Offset for beam X position. 0=centeres at origin, to be used for the next projection
  Double_t BeamXPos;			//Offset for beam X position. 0=centeres at origin
  Double_t ProposedBeamYPos;		//Offset for beam X position. 0=centeres at origin, to be used for the next projection
  Double_t BeamYPos;			//Offset for beam X position. 0=centeres at origin
  Double_t ProposedPosRes;		//Detector Position Resolution, to be used for the next projection
  Double_t PosRes;			//Detector Position Resolution
  Bool_t ProposedVertexKnown;		//flag wheter lateral ion position (=reaction vertex x,y coordinate) is measured or not, to be used for the next projection
  Bool_t VertexKnown;			//flag wheter lateral ion position (=reaction vertex x,y coordinate) is measured or not
  Bool_t ProposedBetaMeasured;		//flag wheter ion exit was measured or not
  Bool_t BetaMeasured;
  Double_t ProposedBetaFixedVal;		//fixed value of ion exit velocity used for Doppler-correction
  Double_t BetaFixedVal;
  Bool_t ProposedIonDirMeasured;	//direction of ions leaving the target are measured and used for Doppler-correction
  Bool_t IonDirMeasured;
  
  Bool_t TracesRead;
    
  Char_t** layer_mat;
  
  //conditions on recoils
  vector<traceInfo> TraceInfoVec;		//vector with infos on the ion traces in the stopping file
  vector<vector<Int_t> > RecoilGatedData; 	//vector of trace indices selected by the different conditions on recoiling ions
  vector<TH2*> RecoilHitPatHists; 		//vector of HitPatterns for the different recoil detectors (conditions on recoiling ions)
  vector<Int_t> RecoilHitPatUseWhichAxis; 	//vector of integern telling which axis of the HitPatterns to normalize to. 1=both axes, 2=x-axis only, 3=y-axis only
  vector<vector<Double_t> > RecoilCondInfoVec;	//vector with parameters defining the recoil detectors
  
  vector<vector<vector<Double_t> > > AcceptedTracesVec; 	//vector with parameters of the traces selected by the different conditions on recoiling ions
						//0,1,2 - vertex x,y,z
						//3,4   - exit theta, phi
						//5     - beam-like (1) or target-like (0) ion
						//6     - scale factor to reach the detector
  
  //Info on Recoils, Gamma Detector solid angle
  bool NeedProjectionUpdate;		//flag wether Projections have to be re-calculated
  vector<vector<Double_t> > GammaSolidInfo;     //array of vectors containing the gamma detector azimuth angle coverage, one vector for each polar angle bin
  vector<Double_t> Omega;
  vector<vector<LegendrePolynome> > LegendrePolynomeHist;	//vector with P2 & P4 for each time-bin and theta-bin
    
  Int_t GammaType;      //type of the gamma detectors:
                        //0 - full Germanium array (AGATA/GRETA-Type)
                        //1 - cylindrical Germanium Detector
  Double_t GammaGridSpacing;//spacing of the meshpoint for numerical integration of ion trajetory
			//projections over the gamma detector solid angle
			//for gamma det type 0-> mesh in azimuth angle, value is in degree
			//for gama det type 1-> mesh in x and y on the detector front face, value is in mm
  int nProjections;	//number of projected stopping matrices for each angle - they are decompositions of the stopping matrix into terms cos(n*phi_gamma_particle)
  int ProposedNProjections;	//nProjections to be used at the next projection
  stopmat **projections; //array of projected stopping matrices for all angles theta in the gamma spectrum
  int NumTracesUsed;	//maximum number of traces used for projection
  Int_t *LowestFilledShiftBin, *HighestFilledShiftBin;
  Int_t **LowestFilledShiftBinPerTime, **HighestFilledShiftBinPerTime;
  Int_t AbsLowestFilledShiftBin, AbsHighestFilledShiftBin;
  
  Int_t nProjThreads;	//number of threads to be used for projection
  ProgressWindow* pWin;
  
};

#endif