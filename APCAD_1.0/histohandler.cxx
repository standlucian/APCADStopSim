/// ****************************************************************
/// ** FILE: histohandler.cxx
/// ** Handling of histograms: Create, add/subtract, save to file etc
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#include "readmatrix.h"
#include "decayhandler.h"
#include "histohandler.h"
#include "fitmanager3D.h"
#include "shapeCalculator.h"
#include "gammaSpec.h"

HistoHandler* HistoHandler::fHisto = 0;

HistoHandler* HistoHandler::getInstance()
{
    if(!fHisto) {
	fHisto = new HistoHandler();
    }
    return fHisto;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

HistoHandler::HistoHandler(){
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

HistoHandler::~HistoHandler(){
    fHisto=0;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void  HistoHandler::Add2First(TH1* first, TH1* second){
  for(int x=1; x<=first->GetNbinsX(); x++){
    first->SetBinContent(x, first->GetBinContent(x) + second->GetBinContent(x));
    first->SetBinError(x, sqrt(first->GetBinError(x)*first->GetBinError(x) + second->GetBinError(x)*second->GetBinError(x)));
  }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

TH2F* HistoHandler::Transpose(TH2F* hist){
  
  Double_t* x_lowEdges = new Double_t[hist->GetNbinsY()+1];
  Double_t* y_lowEdges = new Double_t[hist->GetNbinsX()+1];
  
  for(int x=1; x<=hist->GetNbinsX(); x++) y_lowEdges[x-1] = hist->GetXaxis()->GetBinLowEdge(x);
  y_lowEdges[hist->GetNbinsX()] = hist->GetXaxis()->GetBinUpEdge(hist->GetNbinsX());
  
  for(int y=1; y<=hist->GetNbinsY(); y++) x_lowEdges[y-1] = hist->GetYaxis()->GetBinLowEdge(y);
  x_lowEdges[hist->GetNbinsY()] = hist->GetYaxis()->GetBinUpEdge(hist->GetNbinsY());
  
  TH2F* tmpHist = new TH2F(hist->GetName(), hist->GetTitle(), 
			 hist->GetNbinsY(), x_lowEdges,
			 hist->GetNbinsX(), y_lowEdges);
  
  for(int x=1; x<=hist->GetNbinsX()+1; x++){
    for(int y=1; y<=hist->GetNbinsY()+1; y++){
      tmpHist->SetBinContent(y,x,hist->GetBinContent(x,y));
      tmpHist->SetBinError(y,x,hist->GetBinError(x,y));
    }
  }
  
  //axis titles
  tmpHist->GetXaxis()->SetTitle(hist->GetYaxis()->GetTitle());
  tmpHist->GetYaxis()->SetTitle(hist->GetXaxis()->GetTitle());
  
  //copy under/overflow
  tmpHist->SetBinContent(0, hist->GetBinContent(0));
  tmpHist->SetBinContent(tmpHist->GetNbinsX()*tmpHist->GetNbinsY()+1, hist->GetBinContent(hist->GetNbinsX()*hist->GetNbinsY()+1));
  
  return tmpHist;
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void HistoHandler::Save(const char name[], TH2F* histo, string title, bool overwrite){
    cout << "** Saving histogram '"<< title <<"' in file '" << name <<"'"<<endl;
    
    TH2F* trans= Transpose(histo);
    TFile *f_file;
    
     if(overwrite){
      f_file = new TFile(name,"RECREATE","ROOT file");  
    }else{
      f_file = new TFile(name,"UPDATE","ROOT file");  
    }
    
    
    TH2F temp = TH2F(*trans);	//copy histo
    temp.SetOption("LEGO");
    temp.Write();
    
    f_file->Write();
    f_file->Close();
    delete f_file;
    delete trans;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void HistoHandler::Save(const char name[], TH1F* histo, string title, bool overwrite){
    cout << "** Saving TH1F histogram '"<< title <<"' in file '" << name <<"'"<<endl;
    
    TFile *f_file;
    
    if(overwrite){
      f_file = new TFile(name,"RECREATE","ROOT file for projected stopping matrix");        
    }else{
      f_file = new TFile(name,"UPDATE","ROOT file for projected stopping matrix");  
    }
    
    histo->Write();
    
    f_file->Write();
    f_file->Close();
    delete f_file;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void HistoHandler::Save(const char name[], TH1D* histo, string title, bool overwrite){
    cout << "** Saving TH1D histogram '"<< title <<"' in file '" << name <<"'"<<endl;
    
    TFile *f_file;
    
    if(overwrite){
      f_file = new TFile(name,"RECREATE","ROOT file for projected stopping matrix");        
    }else{
      f_file = new TFile(name,"UPDATE","ROOT file for projected stopping matrix");  
    }
    
    histo->Write();
    
    f_file->Write();
    f_file->Close();
    delete f_file;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void HistoHandler::Save(const char name[], TF1* func, string title, bool overwrite){
    cout << "** Saving TF1 '"<< title <<"' in file '" << name <<"'"<<endl;
    
    TFile *f_file;
    
    if(overwrite){
      f_file = new TFile(name,"RECREATE","ROOT file");  
    }else{
      f_file = new TFile(name,"UPDATE","ROOT file");  
    }
  
    
    func->Write();
    
    f_file->Write();
    f_file->Close();
    delete f_file;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

TH1F* HistoHandler::exportDecayFunc(d_data* dfunc){
  MatrixReader* reader = MatrixReader::getInstance();
  
  int TotalTBins = reader->GetTimesBins() + reader->GetExtTimesBins();
  
  //create array of time bin low-edges
  Double_t TimeLowEdges[TotalTBins+1];
  
  //time bins with ions in the target
  for(int i=0; i<=reader->GetTimesBins(); i++){
    TimeLowEdges[i]=i*reader->GetTsRes();
  }
  
  //time bins for extended tracking
  for(int i=reader->GetTimesBins()+1; i<=TotalTBins; i++){
    TimeLowEdges[i]=reader->GetTsMax()+((i-reader->GetTimesBins())*reader->GetExtTRes());
  }
  
  TH1F* rootHist = new TH1F("decayFunc", "Decay Function", TotalTBins, TimeLowEdges);
  
  for(int i=0; i<TotalTBins; i++){
	    rootHist->SetBinContent(i+1, dfunc[i].A);
  }

  rootHist->SetXTitle("time after excitation [ps]");
  rootHist->SetYTitle("De-excitation Events per time-bin");
  
  return rootHist; 
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

TH1F* HistoHandler::exportLegendreP2hist(int theta_bin){
  MatrixReader* reader = MatrixReader::getInstance();
  
  int TotalTBins = reader->GetTimesBins() + reader->GetExtTimesBins();
  
   //create array of time bin low-edges
  Double_t TimeLowEdges[TotalTBins+1];
  
  //time bins with ions in the target
  for(int i=0; i<=reader->GetTimesBins(); i++){
    TimeLowEdges[i]=i*reader->GetTsRes();
  }
  
  //time bins for extended tracking
  for(int i=reader->GetTimesBins()+1; i<=TotalTBins; i++){
    TimeLowEdges[i]=reader->GetTsMax()+((i-reader->GetTimesBins())*reader->GetExtTRes());
  }
  
  char name[500];
  char desc[500];  
  sprintf(name, "P2_%i", theta_bin);
  sprintf(desc, "P2hist_%i", theta_bin);
  
  TH1F* P2Hist = new TH1F(name, desc, TotalTBins, TimeLowEdges);
  
  for(int i=0; i<TotalTBins; i++){
	    P2Hist->SetBinContent(i+1, reader->GetLegendreP2(theta_bin, i));
  }
  P2Hist->SetXTitle("time after excitation [ps]");
  P2Hist->SetYTitle("Value of P2 per time-bin");
  
  return P2Hist;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

TH1F* HistoHandler::exportLegendreP4hist(int theta_bin){
  MatrixReader* reader = MatrixReader::getInstance();
  
  int TotalTBins = reader->GetTimesBins() + reader->GetExtTimesBins();
  
   //create array of time bin low-edges
  Double_t TimeLowEdges[TotalTBins+1];
  
  //time bins with ions in the target
  for(int i=0; i<=reader->GetTimesBins(); i++){
    TimeLowEdges[i]=i*reader->GetTsRes();
  }
  
  //time bins for extended tracking
  for(int i=reader->GetTimesBins()+1; i<=TotalTBins; i++){
    TimeLowEdges[i]=reader->GetTsMax()+((i-reader->GetTimesBins())*reader->GetExtTRes());
  }
  
  char name[500];
  char desc[500];
    sprintf(name, "P4_%i", theta_bin);
  sprintf(desc, "P4hist_%i", theta_bin);
  
  TH1F* P4Hist = new TH1F(name, desc, TotalTBins, TimeLowEdges);
  
  for(int i=0; i<TotalTBins; i++){
	    P4Hist->SetBinContent(i+1, reader->GetLegendreP4(theta_bin, i));
  }
  P4Hist->SetXTitle("time after excitation [ps]");
  P4Hist->SetYTitle("Value of P4 per time-bin");
  
  return P4Hist;
}


//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

TH2F* HistoHandler::export3DSpec(gammaSpec* spec3D, const char name[], const char desc[]){
  
  FitManager3D* fManager3D = FitManager3D::getInstance();
  
  int theta_bins=fManager3D->GetThetaBins();
  int E_bins=spec3D->GetNEbins();
  Double_t EMin=spec3D->GetEMin();
  Double_t EMax=spec3D->GetEMax();  
  Double_t ERes=spec3D->GetERes();  
  
  //create array of theta bin low-edges
  Double_t ThetaLowEdges[theta_bins+1];
  if(theta_bins==0) return new TH2F("EmptySpec", "empty spectrum - no angle bins", 0,0,0,0,0,0);  
  for(int j=0; j<=theta_bins; j++){
      ThetaLowEdges[j] = fManager3D->GetThetaLowEdge(j);
  }
    
  TH2F* rootMat = new TH2F(name, desc, theta_bins, ThetaLowEdges, E_bins, EMin, EMax);
  
  for(int j=0; j<theta_bins; j++){
        if(!(fManager3D->IsExcluded(j))){
            for(int i=0; i<E_bins; i++){
                rootMat->Fill(spec3D->theta[j], spec3D->E[i]+(0.5*ERes), spec3D->N[j][i]);
            }
        }
  }
  
  rootMat->SetXTitle("Polar Angle [deg]");
  rootMat->SetYTitle("Gamma Energy [keV]");
  rootMat->SetZTitle("Events");
  
  return rootMat; 
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

TH2F* HistoHandler::export3DSpecAll(gammaSpec* spec3D, const char name[], const char desc[]){
  
  FitManager3D* fManager3D = FitManager3D::getInstance();
  
  int theta_bins=fManager3D->GetThetaBins();
  int E_bins=spec3D->GetNEbins();
  Double_t EMin=spec3D->GetEMin();
  Double_t EMax=spec3D->GetEMax();  
  Double_t ERes=spec3D->GetERes();  
  
  //create array of theta bin low-edges
  Double_t ThetaLowEdges[theta_bins+1];
  if(theta_bins==0) return new TH2F("EmptySpec", "empty spectrum - no angle bins", 0,0,0,0,0,0);  
  for(int j=0; j<=theta_bins; j++){
      ThetaLowEdges[j] = fManager3D->GetThetaLowEdge(j);
  }
    
  TH2F* rootMat = new TH2F(name, desc, theta_bins, ThetaLowEdges, E_bins, EMin, EMax);
  
  for(int j=0; j<theta_bins; j++){
            for(int i=0; i<E_bins; i++){
                rootMat->Fill(spec3D->theta[j], spec3D->E[i]+(0.5*ERes), spec3D->N[j][i]);/*
                if(ShowError)  rootMat->SetBinError(j+1, i+1, spec3D[j].spec[i].errorUP);     
		else rootMat->SetBinError(j+1, i+1, 0);   */
            }
  }
  
  rootMat->SetXTitle("Polar Angle [deg]");
  rootMat->SetYTitle("Gamma Energy [keV]");
  rootMat->SetZTitle("Events");
  
  return rootMat; 
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

TH2F* HistoHandler::export3DSpecErr(gammaSpec* spec3D, gammaSpec* spec3DErr, const char name[], const char desc[]){
  
  FitManager3D* fManager3D = FitManager3D::getInstance();
  
  int theta_bins=fManager3D->GetThetaBins();
  int E_bins=spec3D->GetNEbins();
  Double_t EMin=spec3D->GetEMin();
  Double_t EMax=spec3D->GetEMax();  
  Double_t ERes=spec3D->GetERes();  
  
  //create array of theta bin low-edges
  Double_t ThetaLowEdges[theta_bins+1];
  if(theta_bins==0) return new TH2F("EmptySpec", "empty spectrum - no angle bins", 0,0,0,0,0,0);
  
  for(int j=0; j<=theta_bins; j++){
      ThetaLowEdges[j] = fManager3D->GetThetaLowEdge(j);
  }
    
  TH2F* rootMat = new TH2F(name, desc, theta_bins, ThetaLowEdges, E_bins, EMin, EMax);
  
  for(int j=0; j<theta_bins; j++){
        if(!(fManager3D->IsExcluded(j))){
            for(int i=0; i<E_bins; i++){
		rootMat->Fill(spec3D->theta[j], spec3D->E[i]+(0.5*ERes), spec3D->N[j][i]);
		rootMat->SetBinError(j+1, i+1, spec3DErr->N[j][i]);  
            }
        }
  }
  
  rootMat->SetXTitle("Polar Angle [deg]");
  rootMat->SetYTitle("Gamma Energy [keV]");
  rootMat->SetZTitle("Events");
  
  return rootMat; 
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

TH2F* HistoHandler::export3DSpecAllErr(gammaSpec* spec3D, gammaSpec* spec3DErr, const char name[], const char desc[]){
  
  FitManager3D* fManager3D = FitManager3D::getInstance();
  
  int theta_bins=fManager3D->GetThetaBins();
  int E_bins=spec3D->GetNEbins();
  Double_t EMin=spec3D->GetEMin();
  Double_t EMax=spec3D->GetEMax();  
  Double_t ERes=spec3D->GetERes(); 
  
  //create array of theta bin low-edges
  Double_t ThetaLowEdges[theta_bins+1];
  if(theta_bins==0) return new TH2F("EmptySpec", "empty spectrum - no angle bins", 0,0,0,0,0,0);
  
  for(int j=0; j<=theta_bins; j++){
      ThetaLowEdges[j] = fManager3D->GetThetaLowEdge(j);
  }
    
  TH2F* rootMat = new TH2F(name, desc, theta_bins, ThetaLowEdges, E_bins, EMin, EMax);
  
  for(int j=0; j<theta_bins; j++){
            for(int i=0; i<E_bins; i++){
		rootMat->Fill(spec3D->theta[j], spec3D->E[i]+(0.5*ERes), spec3D->N[j][i]);
		rootMat->SetBinError(j+1, i+1, spec3DErr->N[j][i]);  
            }
  }
  
  rootMat->SetXTitle("Polar Angle [deg]");
  rootMat->SetYTitle("Gamma Energy [keV]");
  rootMat->SetZTitle("Events");
  
  return rootMat; 
}


//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

TH2F* HistoHandler::export3DresidualSpec(gammaSpec* data, gammaSpec* dataErr, gammaSpec* fit, const char name[], const char desc[]){
  
  FitManager3D* fManager3D = FitManager3D::getInstance();
  
  int theta_bins=fManager3D->GetThetaBins();
  int E_bins=data->GetNEbins();
  Double_t EMin=data->GetEMin();
  Double_t EMax=data->GetEMax();  
  Double_t ERes=data->GetERes(); 
  
  //create array of theta bin low-edges
  Double_t ThetaLowEdges[theta_bins+1];
  if(theta_bins==0) return new TH2F("EmptySpec", "empty spectrum - no angle bins", 0,0,0,0,0,0);
  
  for(int j=0; j<=theta_bins; j++){
      ThetaLowEdges[j] = fManager3D->GetThetaLowEdge(j);
  }
    
  TH2F* rootMat = new TH2F(name, desc, theta_bins, ThetaLowEdges, E_bins, EMin, EMax);
  
  for(int j=0; j<theta_bins; j++){
        if(!(fManager3D->IsExcluded(j))){
            for(int i=0; i<E_bins; i++){
                rootMat->Fill(data->theta[j], data->E[i]+(0.5*ERes), (data->N[j][i]-fit->N[j][i])/(sqrt(dataErr->N[j][i]*dataErr->N[j][i])));
                rootMat->SetBinError(j+1, i+1, 0);       
            }
        }
  }
  
  rootMat->SetXTitle("Polar Angle [deg]");
  rootMat->SetYTitle("Gamma Energy [keV]");
  rootMat->SetZTitle("Fit Residual [sigma]");
  
  return rootMat; 
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

TH1F* HistoHandler::exportSpec(gammaSpec* spec, const char name[], const char desc[], Int_t tbin){
  int E_bins=spec->GetNEbins();
  
  TH1F* rootHist = new TH1F(name, desc, E_bins, spec->GetEMin(), spec->GetEMax());
  for(int i=0; i<E_bins; i++){
	    rootHist->Fill(spec->E[i]+(0.5*spec->GetERes()), spec->N[tbin][i]);
	    rootHist->SetBinError(i+1, 0);
  }
  rootHist->SetXTitle("Gamma Energy [keV]");
  rootHist->SetYTitle("Events");

  return rootHist; 
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

TH1F* HistoHandler::exportSpecErr(gammaSpec* spec, gammaSpec* specErr, const char name[], const char desc[], Int_t tbin){
  int E_bins=spec->GetNEbins();
  Double_t EMin=spec->GetEMin();
  Double_t EMax=spec->GetEMax(); 
  Double_t ERes=spec->GetERes(); 
  
  TH1F* rootHist = new TH1F(name, desc, E_bins, EMin, EMax);
  for(int i=0; i<E_bins; i++){
	    rootHist->Fill(spec->E[i]+(0.5*ERes), spec->N[tbin][i]);
            rootHist->SetBinError(i+1, specErr->N[tbin][i]);
  }

  rootHist->SetXTitle("Gamma Energy [keV]");
  rootHist->SetYTitle("Events");
  
  return rootHist; 
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

TH1F* HistoHandler::exportSpecErrRange(gammaSpec* spec, gammaSpec* specErr, const char name[], const char desc[], Int_t tbin){
  int E_bins=spec->GetNEbins();
  Double_t EMin=spec->GetEMin();
  Double_t EMax=spec->GetEMax();  
  Double_t ERes=spec->GetERes(); 
  
  TH1F* rootHist = new TH1F(name, desc, E_bins, EMin, EMax);
    
  vector<vector<Double_t > >* regions=FitManager3D::getInstance()->GetFitRegions();
  Double_t emin, emax;
  
  for(unsigned int k=0; k<(*regions)[tbin].size(); k+=2){      //stay inside fit (*regions) (energy limits)
      emin=(*regions)[tbin][k];
      emax=(*regions)[tbin][k+1];
      for(int j=int((emin-EMin)/ERes); j<int((emax-EMin)/ERes); j++){
	    rootHist->Fill(spec->E[j]+(0.5*ERes), spec->N[tbin][j]);
            rootHist->SetBinError(j+1, specErr->N[tbin][j]);
      }
  }

  rootHist->SetXTitle("Gamma Energy [keV]");
  rootHist->SetYTitle("Events");
  
  return rootHist; 
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

TH1F* HistoHandler::exportSpec(vector<SpecEntry> spec, const char name[], const char desc[]){
  
  SessionHandler* sHandler = SessionHandler::getInstance();
  
  if(spec.size()<2) new ShowMessage(sHandler->GetClRoot(), sHandler->GetRWin(),const_cast<char*>("Can't export spectrum: Only 1 or 0 entries!"));
      
  int E_bins=int(spec.size());
  Double_t EMin = spec[0].E;
  Double_t EMax = spec.back().E;
  Double_t ERes = (EMax-EMin)/E_bins;
  
  TH1F* rootHist = new TH1F(name, desc, E_bins, EMin, EMax+ERes);
  
  for(unsigned int k=0; k<spec.size(); k++){
	    rootHist->Fill(spec[k].E+(0.5*ERes), spec[k].N);
            rootHist->SetBinError(k+1, spec[k].dN);
  }

  rootHist->SetXTitle("Gamma Energy [keV]");
  rootHist->SetYTitle("Events");
  
  return rootHist; 
  
}
//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

TH1F* HistoHandler::exportResidualSpec(gammaSpec* data, gammaSpec* dataErr, gammaSpec* fit, const char name[], const char desc[], Int_t tbin){
   int E_bins=data->GetNEbins();
  
  TH1F* rootHist = new TH1F(name, desc, E_bins, data->GetEMin(), data->GetEMax());
  for(int i=0; i<E_bins; i++){
	    if(dataErr->N[tbin][i]>0) rootHist->Fill(data->E[i]+(0.5*data->GetERes()), (data->N[tbin][i]-fit->N[tbin][i])/(sqrt(dataErr->N[tbin][i]*dataErr->N[tbin][i])));
	    else{
	      rootHist->Fill(data->E[i]+(0.5*data->GetERes()), (data->N[tbin][i]-fit->N[tbin][i]));
	    }
            rootHist->SetBinError(i+1, 0);
	    
  }
  
  rootHist->SetXTitle("Gamma Energy [keV]");
  rootHist->SetYTitle("Fit Residual [sigma]");
  
  return rootHist; 
}
//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

TH1F* HistoHandler::exportResidualSpecRange(gammaSpec* data, gammaSpec* dataErr, gammaSpec* fit, const char name[], const char desc[], Int_t tbin){
  int E_bins=data->GetNEbins();
  
  TH1F* rootHist = new TH1F(name, desc, E_bins, data->GetEMin(), data->GetEMax());
     
  vector<vector<Double_t > >* regions=FitManager3D::getInstance()->GetFitRegions();
  Double_t emin, emax;
  
  for(unsigned int k=0; k<(*regions)[tbin].size(); k+=2){      //stay inside fit (*regions) (energy limits)
      emin=(*regions)[tbin][k];
      emax=(*regions)[tbin][k+1];
      for(int i=int((emin-data->GetEMin())/data->GetERes()); i<int((emax-data->GetEMin())/data->GetERes()); i++){
	    if(dataErr->N[tbin][i]>0) rootHist->Fill(data->E[i]+(0.5*data->GetERes()), (data->N[tbin][i]-fit->N[tbin][i])/(sqrt(dataErr->N[tbin][i]*dataErr->N[tbin][i])));
	    else{
	      rootHist->Fill(data->E[i]+(0.5*data->GetERes()), (data->N[tbin][i]-fit->N[tbin][i]));
	    }
            rootHist->SetBinError(i+1, 0);
      }
	    
  }
  
  rootHist->SetXTitle("Gamma Energy [keV]");
  rootHist->SetYTitle("Fit Residual [sigma]");
  
  return rootHist; 
}
//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

TH1F* HistoHandler::exportResidualDist(gammaSpec* data, gammaSpec* dataErr, gammaSpec* fit, const char name[], const char desc[], Int_t tbin, Double_t firstE, Double_t lastE){
  TH1F* rootHist = new TH1F(name, desc, 40, -5,5);
     
  vector<vector<Double_t > >* regions=FitManager3D::getInstance()->GetFitRegions();
  Double_t emin, emax;
  
  for(unsigned int k=0; k<(*regions)[tbin].size(); k+=2){      //stay inside fit (*regions) (energy limits)
      if(firstE>=0 && lastE>=0){
	  emin=max(firstE, (*regions)[tbin][k]);
	  emax=min(lastE, (*regions)[tbin][k+1]);
      }else{
	  emin=(*regions)[tbin][k];
	  emax=(*regions)[tbin][k+1];
      }
      for(int i=int((emin-data->GetEMin())/data->GetERes()); i<int((emax-data->GetEMin())/data->GetERes()); i++){
	    if(dataErr->N[tbin][i]>0) rootHist->Fill((data->N[tbin][i]-fit->N[tbin][i])/(sqrt(dataErr->N[tbin][i]*dataErr->N[tbin][i])));
	    else{
	      rootHist->Fill(data->N[tbin][i]-fit->N[tbin][i]);
	    }
      }
	    
  }
  
  rootHist->SetXTitle("Fit Residual [sigma]");
  rootHist->SetYTitle("N");
  
  return rootHist; 
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

TH1* HistoHandler::exportShiftDist(Int_t th){    
    MatrixReader* mReader = MatrixReader::getInstance();
    FitManager3D* fManager3D = FitManager3D::getInstance();
        
    int ShiftBins=mReader->GetShiftBins();
    
    //trigger lineshape calculation
    fManager3D->CheckForNewPars(fManager3D->GetStartPars());
    
    ShiftDist sDist = fManager3D->GetSCalc()->GetLOIsDist(th);
    
    TH1F* rootHist = new TH1F("ShiftDist", "rel. Doppler shift distribution", ShiftBins,(-1)*mReader->GetShiftMax()*100, mReader->GetShiftMax()*100);
    for(int i=0; i<ShiftBins; i++){
	      rootHist->Fill(sDist[i].shift*100, sDist[i].p);
    }
    rootHist->SetXTitle("relative Doppler Shift E'/E -1 [percent]");
    rootHist->SetYTitle("Events");
        
    return rootHist;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

TH2D* HistoHandler::exportStopmat(stopmat *mat, const char name[], const char desc[]){
  MatrixReader* reader = MatrixReader::getInstance();
  
  int TotalTBins = reader->GetTimesBins() + reader->GetExtTimesBins();
  
  //create array of time bin low-edges
  Double_t TimeLowEdges[TotalTBins+1];
  
  //time bins with ions in the target
  for(int i=0; i<reader->GetTimesBins()+1; i++){
    TimeLowEdges[i]=(i-0.5)*reader->GetTsRes();
  }
  
  //time bins for extended tracking
  for(int i=reader->GetTimesBins()+1; i<=TotalTBins; i++){
    TimeLowEdges[i]=reader->GetTsMax()+0.5*reader->GetTsRes()+((i-reader->GetTimesBins())*reader->GetExtTRes());
  }
    
  int v_bins=reader->GetShiftBins();
  Double_t vMax=reader->GetShiftMax();
  
  TH2D* rootMat = new TH2D(name, desc, TotalTBins, TimeLowEdges, v_bins, (-1)*vMax, vMax);
  for(int i=0; i<TotalTBins; i++){
    for(int j=0; j<v_bins; j++){
      rootMat->SetBinContent(i+1, j+1,(*mat).dat[i][j].N);
    }
  }
  
  rootMat->SetXTitle("time after exciation [ps]");
  rootMat->SetYTitle("relative Doppler-shift: E'/E - 1");
  rootMat->SetZTitle("probability");
  
  return rootMat;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void HistoHandler::exportProjections(stopmat **proj, const char fname[]){
  FitManager3D* fManager3D = FitManager3D::getInstance();
  MatrixReader* reader = MatrixReader::getInstance();
  
  TFile *f_file;
  f_file = new TFile(fname,"RECREATE","ROOT file");
  
  TH2D* projMat;
  TH1F* p2hist;
  TH1F* p4hist;

  char name[100];
  char desc[100];
  
  cout << "** Exporting Projections: [";
  flush(cout);
  
  for(int th=0; th<fManager3D->GetThetaBins(); th++){
    for(int phi=0; phi<reader->GetNprojections(); phi++){
	sprintf(desc, "Theta Bin %i, phi-component %i, Projection", th, phi);
	sprintf(name, "Proj_Phi_%i_theta_%i", phi, th);
	projMat = exportStopmat(&(proj[phi][th]), name, desc);
	
	
	projMat->Write();
	f_file->Write();
	
	delete projMat;
    }
 	p2hist = HistoHandler::exportLegendreP2hist(th);
	p4hist = HistoHandler::exportLegendreP4hist(th);
	
	p2hist->Write();
	p4hist->Write();
	
	f_file->Write();
	
	delete p2hist;
	delete p4hist;
	
    cout << "." ;
    flush(cout);
  }
  
  //Ion statistics
  Int_t thetaBins=fManager3D->GetThetaBins();
  Int_t phiComponents=reader->GetNprojections();
  
  Int_t timeBinsCut=reader->GetTimesBins();
  Int_t timeBinsExt=reader->GetExtTimesBins();
  Double_t sMax = reader->GetShiftMax();
  Double_t TimeRes = reader->GetTsRes();
  Double_t TimeResExt = reader->GetExtTRes();
  Bool_t ExitVelDopplerCorr = reader->GetExitVelDopplerCorr();
  Double_t BetaError = reader->GetExitVelError();
  Double_t BetaOffset = reader->GetExitVelOffset();
  Double_t DeExcPosOffset = reader->GetDeExcPositionOffset();
  Double_t TLongPos = reader->GetTargetLongPos();
  Double_t BxPos = reader->GetBeamXPos();
  Double_t ByPos = reader->GetBeamYPos();
  Double_t PosRes = reader->GetPosRes();
  Bool_t VertexKnown = reader->GetVertexKnown();
  Bool_t BetaMeasured = reader->GetBetaMeasured();
  Double_t BetaFixedVal = reader->GetBetaFixedVal();
  Bool_t IonDirMeasured = reader->GetIonDirMeasured();
  
  /// OBSOLETE, BUT KEPT FOR COMPATIBILITY WITH VERSION 0.300
  Bool_t SmearTheta = true;
  /// ////////////
  
  TTree *tree = new TTree("IonStats","Ion Statistics");
  tree->Branch("theta_bins", &thetaBins, "thetaBins/I");
  tree->Branch("phi components", &phiComponents, "phiComponents/I");
  tree->Branch("timeBinsCut", &timeBinsCut, "timeBinsCut/I");
  tree->Branch("timeBinsExt", &timeBinsExt, "timeBinsExt/I");
  tree->Branch("Max Doppler Shift", &sMax, "shiftMax/D");
  tree->Branch("Time Resolution", &TimeRes, "TimeRes/D");
  tree->Branch("Time Resolution Extended", &TimeResExt, "TimeResExt/D");
  tree->Branch("Smear Detector Theta", &SmearTheta, "SmearTheta/O");
  tree->Branch("Doppler Correction on Ion Exit Velocity", &ExitVelDopplerCorr, "ExitVelDopplerCorr/O");
  tree->Branch("Ion Exit Velocity uncertainty", &BetaError, "ExitVelError/D");
  tree->Branch("Ion Exit Velocity offset", &BetaOffset, "ExitVelOffset/D");
  tree->Branch("de-excitation position offset", &DeExcPosOffset, "DeExcPosOffset/D");
  tree->Branch("target longitudinal position", &TLongPos, "TLongPos/D");
  tree->Branch("beam x position", &BxPos, "BxPos/D");
  tree->Branch("beam y position", &ByPos, "ByPos/D");
  tree->Branch("position resolution", &PosRes, "PosRes/D");
  tree->Branch("vertex known", &VertexKnown, "VertexKnown/O");
  tree->Branch("beta measured", &BetaMeasured, "BetaMeasured/O");
  tree->Branch("fixed exit beta", &BetaFixedVal, "BetaFixedVal/D");
  tree->Branch("ion direction measured", &IonDirMeasured, "IonDirMeasured/O");
  
  tree->Fill();
  
  f_file->Write();
  f_file->Close();
  delete f_file;
  cout << "]" << endl;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

int HistoHandler::ReadSPE(char *fn, int *dim, float *sp){  

  /* declarations */

  int             i1;
  int             rec1, rec2;
  int             exa;
  int             siz;
  char            namesp[8];
  int             idim1, idim2, ired1, ired2;
  int             numch;

  /* trim filename */

  i1 = strlen(fn);
  i1--;
  while (fn[i1] == 32 && i1 > 0)
    i1--;
  i1++;
  fn[i1] = 0;

#if(0)

  for (i = 0; i < i1; i++)
    printf("- %3i,%c,%i\n", i, fn[i], fn[i]);
  i = 0;
#endif

  /* open file */

  exa = open(fn, O_RDONLY, 0);
  if (exa <= 0)
  {
    /* printf("could not open spe file <%s>\n", fn); */
    return (-1);
  };

  /* read fortran rec1 */

  siz = read(exa, &rec1, 4);
  if (siz != 4)
  {
    close(exa);
    return (-1);
  };

  /* read spectrum name */

  siz = read(exa, namesp, 8);

  /* read dim variable */

  siz = read(exa, &idim1, 4);
  siz = read(exa, &idim2, 4);
  siz = read(exa, &ired1, 4);
  siz = read(exa, &ired2, 4);

  /* read fortran rec2 */

  siz = read(exa, &rec2, 4);

  /* find size of spectrum */

  numch = idim1 * idim2;
  if (numch > *dim)
    numch = *dim;

  /* read fortran rec1 */

  siz = read(exa, &rec1, 4);

  /* read spectrum */

  i1 = numch * 4;
  siz = read(exa, sp, i1);
  if (i1 != siz)
  {
    close(exa);
    return (-1);
  };
  *dim = siz / 4;

  /* read fortran rec2 */

  siz = read(exa, &rec2, 4);

  /* done */

  close(exa);
  return (0);
}