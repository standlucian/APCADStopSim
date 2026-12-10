/// ****************************************************************
/// ** FILE: decayhandler.cxx
/// ** Provides decay functions for excited nuclear states
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#include <iostream>
#include <string>
#include <fstream>
#include <cstdlib>
#include <cmath>
#include "readmatrix.h"

#include "decayhandler.h"

using std::ios;
using namespace std;

DecayHandler* DecayHandler::fDecayer = 0;

DecayHandler* DecayHandler::getInstance()
{
    if(!fDecayer) {
	fDecayer = new DecayHandler();
    }
    return fDecayer;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

DecayHandler::DecayHandler(){
    reader = MatrixReader::getInstance();
    
    if(!reader->GetTsRes() || !reader->GetTsMax() || !reader->GetTimesBins()){
	cout << "XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX" << endl;
	cout << "XXX DecayHandler: Time Resolution not available from class MatrixReader!           XXX"<<endl;
	cout << "XXX Please read Stopping Matrix before calling the DecayHandler!                   XXX" <<endl;
	cout << "XXX Now big bullshit is going to happen....                                        XXX" << endl;
	cout << "XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX" << endl;
    }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

DecayHandler::~DecayHandler(){
  fDecayer = 0;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void DecayHandler::NoFeeder(Double_t t, Double_t N0, d_data* func){
  //time resolution in the last time bin depending on wether 'extended tracking' of ions after they are stopped or leaving the target is used
  Double_t LastTRes=0.;  
  if(reader->GetExtTimesBins()>0) LastTRes=reader->GetExtTRes();
  else LastTRes=reader->GetTsRes();
  
  for(int i=0; i<reader->GetTimesBins() + reader->GetExtTimesBins() -1; i++){
 	func[i].A=N0*(exp((-1)*(func[i].t)/t) - exp((-1)*(func[i+1].t)/t));
  }
  func[reader->GetTimesBins() + reader->GetExtTimesBins() -1].A=N0*exp((-1)*(reader->GetTsMax() + reader->GetExtTime() - LastTRes)/t);	//everything that would decay later shall decay now - ion is stopped anyways.
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void DecayHandler::FeedLongLived(Double_t N, d_data* func){
  func[reader->GetTimesBins() + reader->GetExtTimesBins()-1].A+=N;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void DecayHandler::AddFeedDecay(Double_t N, Double_t tau_feeder, Double_t tau_state, d_data* func){
  
  //solution of Bateman-Equation for 2 subsequent states where state 1 decays to state 2 decays to final state:
  //
  //assume n2(t=0)=0 (no daugther at the beginning = pure feeding)
  //
  //n2(t)=n1(0) * {1/[(tau1/tau2)-1]} * {exp(-(t/tau1)) - exp(-(t/tau2))}	//number of excited nuclei in the state of interest at time t
  //A2(t)=1/tau2 * n2(t)	//number of de-excitations of the state of interest at time t
  //A2(t)=n1(0)/(tau1-tau2)*{ exp(-t/tau1)-exp(-t/tau2) }
  //
  // Have to integrate the activitity over each time bin width to get number of events in this time interval
  // do this numerically = value at bin center * bin width ---> should be improved!
  // 
  // here, for bin i t in the bin center is: func[i].t+0.5*reader->GetTsRes()
  //       tau1 is tau_feeder
  //	   tau2 is tau_state
  
  if(tau_feeder == tau_state){	//function diverges
    tau_feeder+=0.001;	//that doesn't make a difference to the result - but helps numerically
  }
  
  Double_t int_const = N/(tau_feeder-tau_state);	//a constant
  
  //time resolution in the last time bin depending on wether 'extended tracking' of ions after they are stopped or leaving the target is used
  Double_t LastTRes=0.;  
  if(reader->GetExtTimesBins()>0) LastTRes=reader->GetExtTRes();
  else LastTRes=reader->GetTsRes();
  
  if(tau_feeder==0){	// behaves like non-fed decay
    for(int i=0; i<reader->GetTimesBins() + reader->GetExtTimesBins() -1; i++){
	func[i].A+=N*(exp((-1)*(func[i].t)/tau_state) - exp((-1)*(func[i+1].t)/tau_state));
	/// Old numerical calculatoin: func[i].A+=exp(-(func[i].t+0.5*reader->GetTsRes())/tau_state)*reader->GetTsRes()*N/tau_state;	///might be done a bit more exact by adding the exact integral over the time bin
    }
    func[reader->GetTimesBins()-1].A+=N*exp((-1)*(reader->GetTsMax() + reader->GetExtTime() - LastTRes)/tau_state);
    return;
  }
  
  for(int i=0; i<reader->GetTimesBins() + reader->GetExtTimesBins() -1; i++){
	func[i].A+=int_const*((tau_feeder*(exp((-1)*(func[i].t)/tau_feeder) - exp((-1)*(func[i+1].t)/tau_feeder))) - (tau_state*(exp((-1)*(func[i].t)/tau_state) - exp((-1)*(func[i+1].t)/tau_state))));
	/// Old numerical calculation: func[i].A+=reader->GetTsRes()*int_const*(exp((-1)*((func[i].t+0.5*reader->GetTsRes())/tau_feeder)) - exp((-1)*((func[i].t+0.5*reader->GetTsRes())/tau_state)))	;		// plus primitive at upper limit of integration interval
  }
  func[reader->GetTimesBins() + reader->GetExtTimesBins()-1].A += int_const * (tau_feeder*exp((-1)*(reader->GetTsMax() + reader->GetExtTime() - LastTRes)/tau_feeder) - tau_state*exp((-1)*(reader->GetTsMax() + reader->GetExtTime() - LastTRes)/tau_state));	//everything that decay later goes to the last bin
 
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void DecayHandler::FeedDecay(Double_t N, Double_t tau_feeder, Double_t tau_state, d_data* func){
  
 //solution of Bateman-Equation for 2 subsequent states where state 1 decays to state 2 decays to final state:
  //
  //assume n2(t=0)=0 (no daugther at the beginning = pure feeding)
  //
  //n2(t)=n1(0) * {1/[(tau1/tau2)-1]} * {exp(-(t/tau1)) - exp(-(t/tau2))}	//number of excited nuclei in the state of interest at time t
  //A2(t)=1/tau2 * n2(t)	//number of de-excitations of the state of interest at time t
  //A2(t)=n1(0)/(tau1-tau2)*{ exp(-t/tau1)-exp(-t/tau2) }
  //
  // Have to integrate the activitity over each time bin width to get number of events in this time interval
  // do this numerically = value at bin center * bin width ---> should be improved!
  // 
  // here, for bin i t in the bin center is: func[i].t+0.5*reader->GetTsRes()
  //       tau1 is tau_feeder
  //	   tau2 is tau_state
  
  if(tau_feeder == tau_state){	//function diverges
    tau_feeder+=0.001;	//that doesn't make a difference to the result - but helps numerically
  }
  
  Double_t int_const = N/(tau_feeder-tau_state);	//a constant
 
  //time resolution in the last time bin depending on wether 'extended tracking' of ions after they are stopped or leaving the target is used
  Double_t LastTRes=0.;  
  if(reader->GetExtTimesBins()>0) LastTRes=reader->GetExtTRes();
  else LastTRes=reader->GetTsRes();
  
  if(tau_feeder==0){	// behaves like non-fed decay
    for(int i=0; i<reader->GetTimesBins() + reader->GetExtTimesBins()-1; i++){
	func[i].A=N*(exp((-1)*(func[i].t)/tau_state) - exp((-1)*(func[i+1].t)/tau_state));
	/// Old numerical calculatoin: func[i].A+=exp(-(func[i].t+0.5*reader->GetTsRes())/tau_state)*reader->GetTsRes()*N/tau_state;	///might be done a bit more exact by adding the exact integral over the time bin
    }
    func[reader->GetTimesBins() + reader->GetExtTimesBins()-1].A=N*exp((-1)*(reader->GetTsMax() + reader->GetExtTime() - LastTRes)/tau_state);
    return;
  }
  
  for(int i=0; i<reader->GetTimesBins() + reader->GetExtTimesBins()-1; i++){
	func[i].A=int_const*((tau_feeder*(exp((-1)*(func[i].t)/tau_feeder) - exp((-1)*(func[i+1].t)/tau_feeder))) - (tau_state*(exp((-1)*(func[i].t)/tau_state) - exp((-1)*(func[i+1].t)/tau_state))));
	/// Old numerical calculation: 	func[i].A=reader->GetTsRes()*int_const*(exp((-1)*((func[i].t+0.5*reader->GetTsRes())/tau_feeder)) - exp((-1)*((func[i].t+0.5*reader->GetTsRes())/tau_state)))	;		// plus primitive at upper limit of integration interval
  }
  func[reader->GetTimesBins() + reader->GetExtTimesBins()-1].A = int_const * (tau_feeder*exp((-1)*(reader->GetTsMax() + reader->GetExtTime() - LastTRes)/tau_feeder) - tau_state*exp((-1)*(reader->GetTsMax() + reader->GetExtTime() - LastTRes)/tau_state));	//everything that decay later goes to the last bin
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

d_data* DecayHandler::GetEmptyFunction(bool radio){
    if(radio) cout << "** Empty Decay Function created."<<endl;
    d_data* func = new d_data[reader->GetTimesBins()+reader->GetExtTimesBins()];
    
    for(int i=0; i<reader->GetTimesBins(); i++){
	func[i].t=i*reader->GetTsRes();
	func[i].A=0;
    } 
    
    Double_t TimeInTarget=reader->GetTsRes()*reader->GetTimesBins();
    
    for(int i=0; i<reader->GetExtTimesBins(); i++){
	func[reader->GetTimesBins()+i].t=TimeInTarget + i*reader->GetExtTRes();
	func[reader->GetTimesBins()+i].A=0;
    }
    
    return func;  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void DecayHandler::ClearFunc(d_data* spec){
    for(int i=0; i<(reader->GetTimesBins() + reader->GetExtTimesBins()); i++){
	spec[i].A=0;
    }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void DecayHandler::WriteFile(char name[], d_data* func){
  cout << "** writing decay function to file '" << name << "'" <<endl;
  ofstream of(name, ios::out); // output file
  
  for(int i=0; i<reader->GetTimesBins(); i++){
    of <<func[i].t <<"	"<<func[i].A<<endl;
  }
    
  of.close();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void DecayHandler::PrintFunc(d_data* func){
  cout << reader->GetTimesBins() << "** Time Bins from 0ps to "<< reader->GetTsMax() << "ps:"<<endl;
  for(int i=0; i<reader->GetTimesBins(); i++){
    cout << i << "	"<<func[i].t <<"ps	"<<func[i].A<<"Bq"<<endl;
  }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void DecayHandler::PlotFunc(d_data* func){
  this->WriteFile((char *)"tmp.spc", func);
  cout << "** PlotFunc: create plot command file"<<endl;
  ofstream of("plot.gnu", ios::out); // output file
  of << "set title 'DECAY FUNCTION'"<< endl;
  of << "set xlabel 't [ps]'" << endl;
  of << "set ylabel 'A [Bq]'" << endl;
  of << "set grid" << endl;
  of << "p 'tmp.spc' u 1:2 w histeps notitle"<<endl;    
  of.close();
  cout << "** PlotFunc: file closed. calling gnuplot"<<endl;
  if(system("gnuplot -persist plot.gnu")){};
  if(system("rm plot.gnu")){}; 
}
