/// ****************************************************************
/// ** FILE: NormArr.cxx
/// ** selects ion traces in order to match experimental particle hit patterns
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#include "NormArr.h"

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

NormArr::NormArr(std::vector<std::vector<std::vector<int> > > *StartVec, TH2F* GoalHist, std::vector<int> *DroppedVec, float PL){
  if(StartVec->size() ==0 ){
    std::cerr << "Start vector empty" << std::endl;
    return;
  }
  if((int) StartVec->size() != GoalHist->GetNbinsX() || (int) (*StartVec)[0].size() != GoalHist->GetNbinsY()){
    std::cerr << "incompatible vector sizes!" <<std::endl;
    return;
  }
  
  counter=0;
  
  //Desired Precision in percent
  PrecLimit = PL/100.;
  
  //pointer to start vector
  StartVector = StartVec;
  
  //pointer to vector with dropped indices
  DroppedIndexVec = DroppedVec;
  
  //size of vectors
  sizeX=(int) (*StartVector).size();
  sizeY=(int) (*StartVector)[0].size();
  
  //vector of relative size of goal vector entries
  GoalProb = std::vector<std::vector<float> >(sizeX, std::vector<float>(sizeY, 0.));
  GoalProbErr = std::vector<std::vector<float> >(sizeX, std::vector<float>(sizeY, 0.));
  float GoalSum=0;
  for(int x=1; x<=sizeX; x++){
    for(int y=1; y<=sizeY; y++){
      GoalSum+=(float) GoalHist->GetBinContent(x,y);
    }
  }
  
  for(int x=1; x<=sizeX; x++){
    for(int y=1; y<=sizeY; y++){
      GoalProb[x-1][y-1]+=((float) GoalHist->GetBinContent(x,y))/GoalSum;
      if(GoalHist->GetBinError(x,y)) GoalProbErr[x-1][y-1]+=((float) GoalHist->GetBinError(x,y))/GoalSum;
      else GoalProbErr[x-1][y-1]+=(sqrt((float) GoalHist->GetBinContent(x,y)))/GoalSum;
    }
  }
  
  //vector of entry sizes of start vector
  Start = std::vector<std::vector<int> >(sizeX,  std::vector<int>(sizeY, 0.));
  
  //erase entries in bins where the goal histo is empty
  for(int x=0; x<sizeX; x++){
    for(int y=0; y<sizeY; y++){
	  if(GoalProb[x][y]==0.) while((*StartVector)[x][y].size()) EraseEntry(x,y);
	  Start[x][y] = (int) (*StartVector)[x][y].size();
    }
  }
  
  GetArrSum();
  
  NormalizeToSecond();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

NormArr::~NormArr(){
  
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void NormArr::GetArrSum(){
  StartSum=0;
  for(int x=0; x<sizeX; x++){
    for(int y=0; y<sizeY; y++){
      StartSum+=Start[x][y];
    }
  }
  StepSize=1./StartSum;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

bool NormArr::CheckContinue(){
  float dev;
  for(int x=0; x<sizeX; x++){
    for(int y=0; y<sizeY; y++){
	dev = Start[x][y]/StartSum - GoalProb[x][y];
	
	if(Start[x][y] && fabs(dev/GoalProbErr[x][y]) > 1 && (fabs(dev) > 1.5*StepSize)){
	  counter++;
	  return true;
	}
    }
  }
  return false;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void NormArr::Iterate(){
  MaxDev=0;
  int MaxDevIndX=-1;
  int MaxDevIndY=-1;
  for(int x=0; x<sizeX; x++){
    for(int y=0; y<sizeY; y++){
      if(!Start[x][y]) continue;
      if((Start[x][y]/StartSum - GoalProb[x][y])/GoalProbErr[x][y] > MaxDev){
	MaxDev = (Start[x][y]/StartSum - GoalProb[x][y])/GoalProbErr[x][y];
	MaxDevIndX = x;
	MaxDevIndY = y;
      }
    }
  }
  if(MaxDevIndX!=-1){
    EraseEntry(MaxDevIndX, MaxDevIndY);
  }
  
  GetArrSum();
  
  for(int x=0; x<sizeX; x++){
    for(int y=0; y<sizeY; y++){
      if((Start[x][y]/StartSum - GoalProb[x][y]) > MaxDev) MaxDev = Start[x][y]/StartSum - GoalProb[x][y];
    }
  }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void NormArr::EraseEntry(int x, int y){
//remove random entry from vector (*StartVector)[x][y]

int RndInt = rand() % (*StartVector)[x][y].size();

  DroppedIndexVec->push_back((*StartVector)[x][y][RndInt]);
  (*StartVector)[x][y].erase((*StartVector)[x][y].begin() + RndInt); 
  Start[x][y]--;
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void NormArr::Print(){
  
  std::cout << std::endl << "  sum=" << StartSum <<std::endl << "GOAL:  " << std::endl << "\t";
  
  for(int x=0; x<sizeX; x++) std::cout << x << "\t";
  std::cout << std::endl;
  
  
  for(int y=sizeY-1; y>=0; y--){
    std::cout << y << "\t";
      for(int x=0; x<sizeX; x++){
      std::cout << GoalProb[x][y]*StartSum << "\t";
    }
    std::cout << std::endl;
  }
  
  
  
  
  std::cout << std::endl<< "START:  " << std::endl << "\t";
  
  for(int x=0; x<sizeX; x++) std::cout << x << "\t";
  std::cout << std::endl;
  
  for(int y=sizeY-1; y>=0; y--){
    std::cout << y << "\t";
      for(int x=0; x<sizeX; x++){
      std::cout << Start[x][y] << "\t";
    }
    std::cout << std::endl;
  }
  std::cout << std::endl;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void NormArr::NormalizeToSecond(){
  
  while(CheckContinue()){
      Iterate();
      GetArrSum();
  }
  
} 