/// ****************************************************************
/// ** FILE: projector.h
/// ** projects stopping matrices on detector positions
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************


#ifndef projector_h
#define projector_h 1

#include "readmatrix.h"
#include "fitmanager3D.h"

#include <mutex>   
#include <pthread.h>
// #include "threadWrapper.h"

class Projector;
class ProjTask;

struct ProjectJob{
  int did;		 //ID of sub-set of ion traces to be processed by the Job
  char msg[264];	 // a message
  ProjTask* pTask;	 //projection task object
  vector<Int_t> *IndexVec;//vector with trace indices to be projected in this Job
  int PhiComp;		 //projection by this Job will be weighted by cos(PhiComp * phi_gamma_theta)
  Projector* pr;	 //pointer to the Projector object
  std::mutex* mtx_file;	 //mutex protecting opening of the stopsim file and registering of the trace tree
  std::mutex* mtx_merge; //mutex protecting merging the stopping matrices of each thread
  std::mutex* mtx_cout;	 //mutex protecting the cout
  std::mutex* mtx_thread;//mutex protecting the management of threads
  bool cancel;		//flag wheter to cancel the projections
};

/// /////////////////////////// ///
/// CLASS FOR Projection THREAD ///
/// /////////////////////////// ///

class ProjThread {
  
  public:
    //cstr
    ProjThread(void* arg) : argument(arg) {/* empty */}
    
    // Returns true if the thread was successfully started, false if there was an error starting the thread
    int StartThread()
    {
	return pthread_create(&_thread, NULL, InternalThreadEntryFunc, this);
    }

    // Will not return until the internal thread has exited.
    int WaitForThread()
    {
	return pthread_join(_thread, NULL);
    }
    
    // Pointer to thread
    pthread_t* GetThread(){return &_thread;}
    
    // the function argument **/
    void* argument;
        
    // message container
    char msg[256];
    
  protected:
    void ThreadFunc();

  private:
    static void * InternalThreadEntryFunc(void * This) {
      //call user function
      ((ProjThread *)This)->ThreadFunc(); 
      return NULL;
    }

    pthread_t _thread;
  
};

/// ////////////////////////////////////
/// Projector organizing the projections
/// ////////////////////////////////////

class Projector{

public:
    //cstr
    Projector(vector<Int_t> *IndexVec, Int_t nT);
    //dstr
    ~Projector();
    
    //print mutex-protected message from thread
    void Radio(int tid, char* msg);
    
    //start projections
    bool Start();
    
    //merge projections
    void Merge(ProjTask* PT);
    
    //submit projections to MatrixReader
    void Submit();
    
    //increment counter for Progress bar window for Phi-component phi
    void IncrementCounter(int phi);
   
    char msg[256];
    
    /// Threads
    int GetNActThreads();
 
    int nActThreads;			//number of currently running threads
    
private:
  
  MatrixReader* mReader;
  
  int nThreads;				//number of threads
  int nJobs;				//number of Jobs
  ProjThread** pThreadList;		//array of threads
  vector<ProjectJob*> JobVec;		//vector of ProjectJobs
  vector<ProjThread*> ThreadVec;	//vector of threads
    
  std::mutex mtx_merge;			//mutex protecting the merging of stopping matrices
  std::mutex mtx_cout;			//mutex protecting the output to console
  std::mutex mtx_file;			//mutex protecting opening the stopsim-file and registering the branches
  std::mutex mtx_progress;		//mutex protecting incrementing the progress bar
  std::mutex mtx_thread;		//mutex protecting the management of threads
  
  vector<vector<Int_t> > DistributedIndicesVec;
  
  Double_t* ProgressCounter;
  
  int UsedTraces;			//maximum number of traces to be projected
  
};

/// ///////////////////////////////////////////
/// ProjTask doing the projection in one Thread
/// ///////////////////////////////////////////

class ProjTask{

public:
      //cstr
      ProjTask(ProjectJob* tJ);
      //dstr
      ~ProjTask();
  
      char msg[256];
  
      Int_t theta_bins, shift_bins, time_bins, ExtTime_bins;
  
      stopmat *ThreadProjections; //array of projected stopping matrices belonging to the ReadMatrix object
      vector<vector<LegendrePolynome> > ThreadLegendrePolynomeHist;	//vector with P2 & P4 for each time-bin and theta-bin
      
      TH1F* pgPhiDist;
      
      //weight projection by cos(PhiComp * phi_gamma_theta)
      int PhiComp;
   
private:
   
  ///projections for full germanium detectors (position sensitive devices like AGATA, GRETA)
    void DoAllProjectionsFullGe(vector<Int_t> *IndexVec); //save projections in the projected stopping matrix 'projections'
  
  ///projections detectors with cylindrical shape (assume it points towards the target, neglect the volume, treat the round front surface only)
    void DoAllProjectionsCylinder(vector<Int_t> *IndexVec);
  
  Double_t OmegaCorr(TVector3 IonPos,TVector3 DetPos, TVector3 DiffVec); // Function calculating correction factor the perceived solid angle element
 
  Double_t GetP2(TVector3 Photoemission, TVector3 VeloVector);
  
  Double_t GetP4(TVector3 Photoemission, TVector3 VeloVector);
  
  
  
  Double_t GetPhiNorm(TVector3 Photoemission, TVector3 VeloVector, Double_t pgPhi);
  
  Double_t GetPhiWeight(TVector3 Photoemission, TVector3 VeloVector, Double_t pgPhi);
  
  Double_t AssocLegendre(int l, int m, Double_t x);
  
  Double_t FactorKQ(int k, int q, Double_t costR);
  
  
  
  
  
  float GetGaussRND(float sigma);
  
  float RandomSinus(float ThetaLow, float ThetaHigh);
  
  MatrixReader* mReader;
  FitManager3D* fManager3D;
  
  Double_t PI, tRes, ExtTRes, tMax, cTimesPS, TargetLongPos, BeamXPos, BeamYPos, ExitVelOffset, ExitVelError, DeExcPositionOffset;
  
  Bool_t ExitVelDopplerCorr, TrackBeamLike;
  
  vector<traceInfo>* TraceInfoVec;
  
  TFile* f_file;
  
  TTree* t_trace;
  
  ProjectJob* thisProjectJob;
  
  // List of branches
  TBranch        *b_vXtree;
  TBranch        *b_vYtree;
  TBranch        *b_vZtree;
  TBranch        *b_vBtree;
  
  // Declaration of leaf types
  vector<Float_t>  *velXVecPointer;
  vector<Float_t>  *velYVecPointer;
  vector<Float_t>  *velZVecPointer;
  vector<Float_t>  *velBetaVecPointer;
  
  //random number seed
  unsigned int seed;
  
};


#endif