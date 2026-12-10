/// ****************************************************************
/// ** FILE: decayhandler.h
/// ** Provides decay functions for excited nuclear states
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#ifndef decayhandler_h
#define decayhandler_h 1

// Root classes
#ifndef rootclasses
#define rootclasses
#include <TROOT.h>
#include <TTree.h>
#include <TFile.h>
#include <TH2F.h>
#include <TH1F.h>
#include <TF1.h>
#include <TF2.h>
#include <TBranch.h>
#include <TApplication.h>
#endif

using std::ios;
using namespace std;

struct d_data{
  Double_t t;
  Double_t A;
};

class MatrixReader;

class DecayHandler
{
public:
  
  static DecayHandler* getInstance();
  //return pointer to singleton object
  
  ~DecayHandler();
  //default constructor
  
  void NoFeeder(Double_t t, Double_t N0, d_data* func);
  //adds funtion for decay of N0 excited nuclei with lifetime t without feeder to decay function 'func'
  
  inline d_data* NoFeeder(Double_t t, Double_t N0){d_data* func = GetEmptyFunction(); NoFeeder(t, N0, func); return func;};
  //returns decay funtion for decay of N0 excited nuclei with lifetime t without feeder
  
  void FeedLongLived(Double_t N, d_data* func);
  //adds N events from a long-lived feeder to decay function in 'func'
  
  void AddFeedDecay(Double_t N, Double_t tau_feeder, Double_t tau_state, d_data* func);
  //adds N events from a feeder with lifetime 'tau_feeder' decaying into the state of interest with lifetime 'tau_state' to the decay function 'func'
  
  void FeedDecay(Double_t N, Double_t tau_feeder, Double_t tau_state, d_data* func);
  //N events from a feeder with lifetime 'tau_feeder' decaying into the state of interest with lifetime 'tau_state' to the decay function 'func'. overwrite former content of the decay func
  
  d_data* GetEmptyFunction(bool radio=false);
  //return an empty decay Function
  
  void ClearFunc(d_data* func);
  //clears decay functions
  
  void PrintFunc(d_data* func);
  //console print of decay funtion 'func' content
  
  void PlotFunc(d_data* func);
  //Plot of decay funtion 'func' content using gnuplot
    
  void WriteFile(char name[], d_data* func);
  //writes decay funtion 'func'  to file with filename 'name'
  
  static DecayHandler* fDecayer;
  
private:
  
  DecayHandler();
  //default constructor
  
  MatrixReader* reader;
  
};

#endif