/// ****************************************************************
/// ** FILE: histohandler.h
/// ** Handling of histograms: Create, add/subtract, save to file etc
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#ifndef histohandler_h
#define histohandler_h 1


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
#include "TGraphAsymmErrors.h"

#include <cmath>
#include <stdlib.h>
#include <fcntl.h>
#include <stddef.h>
#include <stdio.h>
#include <unistd.h>
// #include <sys/types.h>
#include <sys/stat.h>
#include <string.h>
#include <iostream>
#include <fstream>


struct d_data;
struct SpecEntry;
struct LegendrePolynome;
struct stopmat;
class gammaSpec;

using std::ios;
using namespace std;


class HistoHandler
{
public:
  static HistoHandler* getInstance();
  //return pointer to singleton object
  
  ~HistoHandler();
  
  void Save(const char name[], TH2F* histo, string title, bool overwrite);
  inline void Save(const char name[], TH2F* histo, string title){Save(name, histo, title, false);};
  
  void Save(const char name[], TH1F* histo, string title, bool overwrite);  
  inline void Save(const char name[], TH1F* histo, string title){Save(name, histo, title, false);};
  
  void Save(const char name[], TH1D* histo, string title, bool overwrite);  
  inline void Save(const char name[], TH1D* histo, string title){Save(name, histo, title, false);};
  
  void Save(const char name[], TF1* func, string title, bool overwrite);
  inline void Save(const char name[], TF1* func, string title){Save(name, func, title, false);};
  
  ///histogram operations
  void Add2First(TH1* first, TH1* second);
  //adds content of second histogram to first histogram
  
  TH2F* Transpose(TH2F* hist);
  //transpose a TH2 histogram (change x- and y-axis)
  
  ///routines to save histograms to file
  
  TH2D* exportStopmat(stopmat *mat, const char name[], const char desc[]);
  //create a 2D root histogram from a stopmat object
  
  TH1F* exportDecayFunc(d_data* dfunc);
  //create a root histogram from a decay function
  
  TH2F* export3DSpec(gammaSpec* spec3D, const char name[], const char desc[]);
  TH2F* export3DSpecAll(gammaSpec* spec3D, const char name[], const char desc[]);
  //create a 2D root histogram from a 3D gamma spectrum. Doesn't contain excluded polar angles (export3DSpec) / does contain them (export3DSpecAll)
  
  TH2F* export3DSpecErr(gammaSpec* spec3D, gammaSpec* spec3DErr, const char name[], const char desc[]);
  TH2F* export3DSpecAllErr(gammaSpec* spec3D, gammaSpec* spec3DErr, const char name[], const char desc[]);
  //create a 2D root histogram from a 3D gamma spectrum. Doesn't contain excluded polar angles (export3DSpec) / does contain them (export3DSpecAll) with bin Error specified in second array
  
  TH2F* export3DresidualSpec(gammaSpec* data, gammaSpec* dataErr, gammaSpec* fit, const char name[], const char desc[]);
  //create a 2D root histogram from a 3D gamma spectrum
  
  TH1F* exportSpec(gammaSpec* spec, const char name[], const char desc[], Int_t tbin);
  //create a 1D root histogram from a gamma spectrum
  
  TH1F* exportSpec(vector<SpecEntry> spec, const char name[], const char desc[]);
  //create a 1D root histogram from a gamma spectrum
  
  TH1F* exportSpecErr(gammaSpec* spec, gammaSpec* specErr, const char name[], const char desc[], Int_t tbin);
  //create a 1D root histogram from a gamma spectrum with bin error given by spectrum specErr
  
  TH1F* exportSpecErrRange(gammaSpec* spec, gammaSpec* specErr, const char name[], const char desc[], Int_t tbin);
  //create a 1D root histogram from a gamma spectrum with bin error given by spectrum specErr, data only in the fit regions
   
  TH1F* exportResidualSpec(gammaSpec* data, gammaSpec* dataErr, gammaSpec* fit, const char name[], const char desc[], Int_t tbin);
  TH1F* exportResidualSpecRange(gammaSpec* data, gammaSpec* dataErr, gammaSpec* fit, const char name[], const char desc[], Int_t tbin);
  TH1F* exportResidualDist(gammaSpec* data, gammaSpec* dataErr, gammaSpec* fit, const char name[], const char desc[], Int_t tbin, Double_t firstE=-1, Double_t lastE=-1);
  
  TH1* exportShiftDist(Int_t th);
  
  TH1F* exportLegendreP2hist(int theta_bin);
  TH1F* exportLegendreP4hist(int theta_bin);
  //create 1D histogram from a vector with the time evolution of the 2nd / 4th order legendre polynome of the angle between ion an detector
  
  void exportProjections(stopmat **proj, const char fname[]);
  
  int ReadSPE(char *fn, int *dim, float *sp);
  //read spectrum form .spe (tv - format) file

private:
  HistoHandler();
  
  TFile *f_file;
  static HistoHandler* fHisto;
};

#endif