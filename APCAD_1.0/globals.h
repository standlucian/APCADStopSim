/// ****************************************************************
/// ** FILE: gloabls.h
/// ** defines globally accessible functions and variable
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// ** created 11-3-2010
/// *****************************************************************
/// ****************************************************************
/// ** FILE: globals.h
/// ** provides global functions for fitting, file-path handling etc.
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#ifndef globals_h
#define globals_h 1

#include <iostream>
#include <stdexcept>
#include <sstream>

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
#include <TBranch.h>
#include <TApplication.h>
#endif

#include "TGRedirectOutputGuard.h"

#define handle_error_en(en, msg) do { errno = en; perror(msg); exit(EXIT_FAILURE); } while (0)

class gammaSpec;

class BadConversion : public std::runtime_error {
 public:
   BadConversion(std::string const& s)
     : std::runtime_error(s)
     { }
};

template<typename T>

inline string stringify(T const& x)
{
  ostringstream o;
  if (!(o << x))
   throw BadConversion(string("stringify(")
                         + typeid(x).name() + ")");
  return o.str();
} 


/// Global Function Prototypes

string RelPath(string instring, string cwd);
string AbsPath(string instring, string cwd);

void ReplaceStringInPlace(std::string& subject, const std::string& search, const std::string& replace);

Double_t pBGFunc_from3D(Double_t *x, Double_t *par);
void pFitFCN(Int_t &npar, Double_t *gin, Double_t &f, Double_t *par, Int_t iflag);

float pGetGaussRND(float sigma);
double pRandomSinus(double ThetaLow, double ThetaHigh);

#endif