/// ****************************************************************
/// ** FILE: NormArr.h
/// ** selects ion traces in order to match experimental particle hit patterns
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#ifndef NormArr_h
#define NormArr_h 1

#include <TH2F.h>
#include <iostream>
#include <iomanip>
#include <stdlib.h>
#include <vector>
#include <math.h>

class NormArr{
  public:
    
    NormArr(std::vector<std::vector<std::vector<int> > > *StartVec, TH2F* GoalHist, std::vector<int> *DroppedVec, float PL);
    
    ~NormArr();

  private:
    
    void GetArrSum();

    bool CheckContinue();

    void Iterate();

    void EraseEntry(int x, int y);

    void Print();
    
    void NormalizeToSecond();

    std::vector<std::vector<std::vector<int> > > *StartVector;
    std::vector<int> *DroppedIndexVec;
    
    std::vector<std::vector<float> > GoalProb;
    std::vector<std::vector<float> > GoalProbErr;
    std::vector<std::vector<int> > Start;
    float StartSum;
    float MaxDev;
    float StepSize;
    int sizeX, sizeY;
    float PrecLimit;
    
    int counter;
};

#endif