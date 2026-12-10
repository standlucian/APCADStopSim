/// ****************************************************************
/// ** FILE: shapeCalculator.h
/// ** handles lineshape clalculations in multiple threads:
/// ** defines necessary calculations and distributes them
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#ifndef shapeCalculator_h
#define shapeCalculator_h 1

#include "readmatrix.h"
#include "fitmanager3D.h"
#include "decayhandler.h"
#include "gammaSpec.h"
#include "shapeInfo.h"
#include "shapeCalcTask.h"

#include <mutex>   
#include <pthread.h>

class ShapeCalculator;
class ShapeCalcTask;
class ShapeCalcThread;
class ShapeCalcThreadHandler;
class gammaSpec;
class DetResponse;
class ShapeInfo;
struct FeederStruct;

struct ShapeCalcJob{
  int thetaBin;			//thetaBin to be processed in this thread
  ShapeCalculator* sc;		//pointer to the ShapeCalculator object
  ShapeCalcThreadHandler* sch;	//pointer to the ShapeCalcThreadHandler object
  std::mutex *mtx_t;		//mutex protecting the management of threads
  std::mutex *mtx_c;		//mutex protecting the output to console
};

struct AngDistStruct{
  Double_t** Flying;
  Double_t* Stopped;
  Double_t* P2stopped;
  Double_t* P4stopped;
  Double_t A20;
  Double_t A21;
  Double_t A22;
  Double_t A40;
  Double_t A41;
  Double_t A42;
  Double_t A43;
  Double_t A44;
};

/// //////////////////////////////////////////// ///
/// CLASS FOR HANDLING SHAPE CALCULATION THREADS ///
/// //////////////////////////////////////////// ///

class ShapeCalcThreadHandler{
  
  public:
    //cstr
    ShapeCalcThreadHandler(int nT, ShapeCalculator* SC);
    
    //dstr
    ~ShapeCalcThreadHandler();
    
    ShapeCalcJob* GetJob(int i){return unfinishedJobVec[i];};
    
    int nThreads;
    int nJobs;
    
    ShapeCalculator* sc;
    
    std::mutex mtx_thread;	//mutex protecting the management of threads
    std::mutex mtx_cout;		//mutex protecting the output to console
    
    int nActThreads;
    
    
  private:
    
    std::vector<ShapeCalcJob*> unfinishedJobVec;
    std::vector<ShapeCalcThread*> ThreadVec;
    
    /// Threads
    int GetNActThreads();
    
};
/// /////////////////////////// ///
/// CLASS FOR SHAPE CALCULATION THREAD ///
/// /////////////////////////// ///

class ShapeCalcThread {
  public:
    ShapeCalcThread(ShapeCalcJob* ARG):sc(ARG->sc), sch(ARG->sch), thetaBin(ARG->thetaBin), mtx_thread(ARG->mtx_t), mtx_cout(ARG->mtx_c) {}
    ~ShapeCalcThread();

    /** Returns true if the thread was successfully started, false if there was an error starting the thread */
    int StartThread()
    {
	return pthread_create(&_thread, NULL, InternalThreadEntryFunc, this);
    }

    /** Will not return until the internal thread has exited. */
    int WaitForThread()
    {
	return pthread_join(_thread, NULL);
    }
    
    /** Pointer to thread **/
    pthread_t* GetThread(){return &_thread;}
    
    /** the function argument **/
    void* argument;
    
    /** Pointer to ShapeCalculator **/
    ShapeCalculator* sc;
    
    /** Pointer to ShapeCalcThreadHandler **/
    ShapeCalcThreadHandler* sch;
    
    /** Theta-Bin **/
    int thetaBin;
    
    int GetTheta(){return thetaBin;};

    /** Mutexe **/
    std::mutex *mtx_thread;	//mutex protecting the management of threads
    std::mutex *mtx_cout;		//mutex protecting the output to console
    
    /** Implement this method in your subclass with the code you want your thread to run. */
    void ThreadFunc();

  private:
    static void * InternalThreadEntryFunc(void * This) {((ShapeCalcThread *)This)->ThreadFunc(); return NULL;}

    pthread_t _thread;
};

/// ////////////////////////////////////
/// ShapeCalculator organizing the projections
/// ////////////////////////////////////

class ShapeCalculator{

public:
    //cstr
    ShapeCalculator(Int_t nT);
    //dstr
    ~ShapeCalculator();
    
    //calculate lineshape
    void CalcShapes(const Double_t* par);
    
    //calculate the decay functions
    void CalcDecays(ShapeInfo* SI);
    
    //update Background
    void UpdateBG(const Double_t* par);
    
    // calculate Background for theta-bin i and region j
    void CalcBG(int i, int j, const Double_t* par, gammaSpec* spec, int TargetThetaBin);
    void CalcBG(int i, int j, const Double_t* par){CalcBG(i, j, par, BGspec, -1);};
    
    // calculate Background for all angles and all regions
    void CalcFullBG(const Double_t* par);
    
    //collect information on Feeders
    void GetFeeders();
    
    //collect information on Contaminants
    void GetContaminants();
    
    //process Feeder for one shapeCalculator
    void ImportFeeders(ShapeInfo* SI, vector<FeederStruct> *FeederVec);
    
    //force complete calculation of the lineshapes at the next call
    void ForceFullUpdate(){FullUpdate=true;};
    
    //get set of spectra of the components of a lineshape
    //whichShape = 0 -> LOI
    //whichShape = i -> i-th contaminant
    void GetComponentSpecs(vector<vector<TH1F*> >* SpecVec, int whichShape);
    
    //calculate angular distribution
    void CalcAngDist(AngDistStruct *AngDist);
    
    //set number of threads
    void SetNThreads(int n){nThreads=n;};
    
    void Submit();
    
    void GetLOIpeakAreas();
    
    void PrintPars(ShapeInfo *SI);
   
    char msg[256];
    
    int nThreads;		//number of threads
    int nThetaBins;
    int CalcWhichShape;		//flag stating which shapes have to be calculated:
				//-1: all shapes (LOI + contaminants)
				//0:  only LOI
				//i:  only contaminant #i
				
    bool *NeedCalcAngle;		//array of bool indicating whether all shapes have to be calculated for particular angle bins
    
    ShapeInfo *ShapeInfoLOI;
    vector<ShapeInfo*> ShapeInfoContaminants;
    
    /// Getter
    DopplerShiftDist* GetLOIsDist(int i);
    gammaSpec* GetLOIspec();
    gammaSpec* GetContSpec(int i);
    gammaSpec* GetBGspec();
    Double_t* GetLastPars();
    bool NeedFullUpdate(){return FullUpdate;};
    
private:
  
    void UpdateShapeInfo(ShapeInfo* SI, const Double_t* par, int ParOffset);
    
    void SubmitSpectra();
    
    void UpdateBG(vector<vector<int> >* list, const Double_t* par);
  
    FitManager3D* fManager3D;
    DecayHandler* dHandler;
    MatrixReader* mReader;
    
    gammaSpec *BGspec, *tempSpec;
    
    Double_t *LastParList;
    
    bool FullUpdate;	//if flag is set true, no check for new pars is perfomed for next shape calculation (calc everything)
};

#endif