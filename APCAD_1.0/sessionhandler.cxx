/// ****************************************************************
/// ** FILE: sessionhandler.cxx
/// ** Saving and loading sessions, handles root application
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#include <fstream>
#include <string>
#include <iomanip>
#include <sstream>
#include <sys/stat.h> 


#include "fitmanager3D.h"
#include "readmatrix.h"
#include "sessionhandler.h"
#include "uiscale.h"
#include "rootapp.h"
#include "decayhandler.h"
#include "TApplication.h"
#include "shapeCalculator.h"

SessionHandler* SessionHandler::fSession = 0;

SessionHandler* SessionHandler::getInstance()
{
    if(!fSession) {
	fSession = new SessionHandler();
    }
    return fSession;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

SessionHandler::SessionHandler(){
//   cout << "** Singleton Instance of SessionHandler created"<<endl;
  fSession = this;
  rApp = NULL;
  mReader = NULL;
  fManager3D = NULL;
  
  //manage ownership of root histograms
  TH1::AddDirectory(kFALSE);
    
  sInfo.respFtype = 0;
  
  sInfo.bgtype=0;
  
  s_file = NULL;
  s_tree = NULL;
  
  RecoilHitPatList=NULL;
  
   sInfo.fit_startpars =NULL;
   sInfo.fit_lastpars = NULL;
   sInfo.fixed = NULL;
   sInfo.range = NULL;
   sInfo.fixval = NULL;
   sInfo.rangeHI = NULL;
   sInfo.rangeLO = NULL;
   sInfo.excluded = NULL;
   sprintf(sInfo.stop_file, "---");
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

SessionHandler::~SessionHandler(){
  if(s_file){
    s_file->Write();
    s_file->Close();
    delete s_file;
  }
  
  if(sInfo.fit_startpars) delete sInfo.fit_startpars;
  if(sInfo.fit_lastpars) delete sInfo.fit_lastpars;
  if(sInfo.fixed) delete sInfo.fixed;
  if(sInfo.range) delete sInfo.range;
  if(sInfo.fixval) delete sInfo.fixval;
  if(sInfo.rangeHI) delete sInfo.rangeHI;
  if(sInfo.rangeLO) delete sInfo.rangeLO;
  if(sInfo.excluded) delete sInfo.excluded;
  if(RecoilHitPatList) delete RecoilHitPatList;
  fSession=0;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void SessionHandler::StartGUISession(int argc, char** argv){
  
    sprintf(cwd, "%s",getcwd(cwd, 1024)); 
    sprintf(autosaveloc, "%s/autosave.dsam",getcwd(cwd, 1024)); 
    
    //remember argc and, if existing, the first extra argument
    //argc and argv are overwritten by TApplication for unknown reason
    int origArgc = argc;
    string argString;
    if(argc > 1) argString = argv[1];
    
    //create TApplication object and my application
    // zoom the GUI (fonts here, sizes via UIS()); factor from APCAD_SCALE, default 2
    ApplyUIScaleToRootFonts();
    TApplication theApp("App", &argc, argv);
    rApp = new RootApp(gClient->GetRoot());
	  
    //make sure autosave file exists
    checkAutoSave(autosaveloc, false);
    
    //load file given in argument
    if(origArgc > 1){
      if(argString == "last"){	//load last autosave
	if(Load(GetAutosaveLoc(),0, true)){
	  rApp->OpenSesWin();
	}
      }else if(argString.substr(argString.length()-5, 5) == ".dsam"){ //specific .dsam file
	rApp->OpenSession( const_cast<char*>(AbsPath(argString, string(cwd)).c_str()) );
      }
    }
    
    theApp.Run();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....


TGWindow* SessionHandler::GetSWin(){
  return rApp->GetSesWin();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....


void SessionHandler::NewSession(char datfile[]){
  
  cout << "NEW SESSION with data file '" << datfile << "'" << endl;
  
  if(MatrixReader::fReader) delete MatrixReader::getInstance();
  if(FitManager3D::fFitter) delete FitManager3D::getInstance();
  if(DecayHandler::fDecayer) delete DecayHandler::getInstance();
  
  mReader = MatrixReader::getInstance();
  
  sprintf(sInfo.data_file, "%s", datfile);
  sInfo.bgtype=0;		//0 -> same BG for all angles, 1 -> individual backgrounds
  sInfo.npars=4;	
  sInfo.SimFitBG=false;
  sInfo.SimFitAlignment=false;
  sInfo.FeedingInPercent=true;
  sInfo.MINUITprec=0.0000000001;
  sInfo.MINUITerrDef=1.;
  sInfo.TrackFit=false;
  sInfo.TrackPar=-1;
  
  mReader->CreateDummyStopFile();
  
  fManager3D=FitManager3D::getInstance();
  
  fManager3D->ReadData3DFromText(datfile); 
  
  //update number of fit parameters:
  fManager3D->InitDetPars();
  
  fManager3D->ConstructCommonParList();
  
  //init projected matrices
  mReader->InitProjections();
  
  //make dummy projections
  mReader->ProjectDummy();
  
  sInfo.tbins=fManager3D->GetThetaBins();
//   Update(); done via SetFuncType
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void SessionHandler::SetBranches(TTree* tree){
    tree->Branch("Number of Fit parameters", &sInfo.npars, "npars/I");
    tree->Branch("Simultaneously fit the background", &sInfo.SimFitBG, "SimFitBG/O");
    tree->Branch("Simultaneously fit the energy alignment", &sInfo.SimFitAlignment, "SimFitAlignment/O");
    tree->Branch("Fit start parameters", sInfo.fit_startpars, "fit_startpars[npars]/D");  
    tree->Branch("Fixed Fit parameters", sInfo.fixed, "fixed[npars]/O");
    tree->Branch("parameter range limited", sInfo.range, "range[npars]/O");
    tree->Branch("Fit parameters upper limit", sInfo.rangeHI, "rangeHI[npars]/D");
    tree->Branch("Fit parameters lower limit", sInfo.rangeLO, "rangeLO[npars]/D");
    tree->Branch("data source file", &(sInfo.data_file), "data_file/C");
    tree->Branch("stopping matrix file", &(sInfo.stop_file), "stop_file/C"); 
    tree->Branch("projected stopping matrix file", &(sInfo.proj_file), "proj_file/C"); 
    tree->Branch("projected stopping matrix exported", &(sInfo.proj_exported), "proj_exported/O"); 
    tree->Branch("Number of polar angle bins", &(sInfo.tbins), "tbins/I");
    tree->Branch("Use Gamma Det. Solid Angle For  Ang. Dist", &(sInfo.UseSolidAngleForDist), "UseSolidAngleForDist/O");   
    tree->Branch("Type of Gamma Detector", &(sInfo.GammaType), "GammaType/I");
    tree->Branch("Gamma Detector Grid Spacing", &(sInfo.GammaGridSpacing), "GammaGrid/D");  
    tree->Branch("Type of background - same for all angles or individual", &(sInfo.bgtype), "bgtype/I");
    tree->Branch("Polar Angle bins excluded from fit", sInfo.excluded, "excluded[tbins]/O");
    tree->Branch("Gamma Detectors azimuthal angle coverage", &GammaSolidAngle); 
    tree->Branch("Background Regions Function Polynome order Vector", &BGregionsOrderVec);   
    tree->Branch("Background Regions Vector", &BGregionsVec);  
    tree->Branch("Background fit regions vector", &BGFitRegions);     
    tree->Branch("Lineshape fit regions vector", &FitRegions);     
    tree->Branch("Contaminants", &Contaminants);  
    tree->Branch("Recoil Conditions", &RecoilCondInfoVec);
    
    tree->Branch("Recoil Hit-Pattern histos", &RecoilHitPatList);
    tree->Branch("Recoil Hit-Pattern used axes", &RecoilHitPatUseWhichAxis);
    
    tree->Branch("Spectra Alignment", &AlignVec);
    tree->Branch("Response Function Type", &sInfo.respFtype, "respFtype/I");
    tree->Branch("LOI feeders", &LOIfeeder);
    tree->Branch("Contaminant feeders", &ContFeeder);
    tree->Branch("Feeder Contributions in percent", &(sInfo.FeedingInPercent), "FeedingInPercent/O"); 
    tree->Branch("MINUIT machine precision", &sInfo.MINUITprec, "MINUITprec/D"); 
    tree->Branch("MINUIT error definition", &sInfo.MINUITerrDef, "MINUITerrDef/D"); 
    tree->Branch("Track Fit - Flag", &sInfo.TrackFit, "TrackFit/O"); 
    tree->Branch("Track Fit - Par", &sInfo.TrackPar, "TrackPar/I"); 
    
    tree->Branch("pg phi-correlation order", &sInfo.PGphiOrder, "PGphiOrder/I");
    
}
//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void SessionHandler::RegisterBranches(TTree* SessionTree, sessionInfo* Info){
    SessionTree->SetMakeClass(1);
    SessionTree->SetBranchAddress("Number of Fit parameters", &((*Info).npars), &b_npars);
    SessionTree->SetBranchAddress("Simultaneously fit the background", &((*Info).SimFitBG), &b_SimFitBG);
    SessionTree->SetBranchAddress("Fit start parameters", (*Info).fit_startpars, &b_fit_startpars);  
    SessionTree->SetBranchAddress("Fixed Fit parameters", (*Info).fixed, &b_fixed);
    SessionTree->SetBranchAddress("parameter range limited", (*Info).range, &b_range);
    SessionTree->SetBranchAddress("Fit parameters upper limit", (*Info).rangeHI, &b_rangeHI);
    SessionTree->SetBranchAddress("Fit parameters lower limit", (*Info).rangeLO, &b_rangeLO);
    SessionTree->SetBranchAddress("data source file", &((*Info).data_file), &b_data_file);
    SessionTree->SetBranchAddress("stopping matrix file", &((*Info).stop_file), &b_stop_file);
    SessionTree->SetBranchAddress("projected stopping matrix file", &((*Info).proj_file), &b_proj_file); 
    SessionTree->SetBranchAddress("projected stopping matrix exported",&((*Info).proj_exported), &b_proj_exported); 
    SessionTree->SetBranchAddress("Number of polar angle bins", &((*Info).tbins), &b_tbins);
    SessionTree->SetBranchAddress("Use Gamma Det. Solid Angle For  Ang. Dist", &((*Info).UseSolidAngleForDist), &b_UseSolidAngleForDist);    
    SessionTree->SetBranchAddress("Type of Gamma Detector", &((*Info).GammaType), &b_GammaType);
    SessionTree->SetBranchAddress("Gamma Detector Grid Spacing", &((*Info).GammaGridSpacing), &b_GammaGrid);
    SessionTree->SetBranchAddress("Type of background - same for all angles or individual", &((*Info).bgtype), &b_bgtype);  
    SessionTree->SetBranchAddress("Polar Angle bins excluded from fit", (*Info).excluded, &b_excluded);    
    SessionTree->SetBranchAddress("Gamma Detectors azimuthal angle coverage", &GammaSolidAnglePointer, &b_GammaSolidAngle);
    SessionTree->SetBranchAddress("Background Regions Function Polynome order Vector", &BGregionsOrderVecPointer, &b_BGregionsOrderVec);
    SessionTree->SetBranchAddress("Background Regions Vector", &BGregionsVecPointer, &b_BGregionsVec);
    SessionTree->SetBranchAddress("Background fit regions vector", &BGFitRegionsPointer, &b_BGFitRegions);
    SessionTree->SetBranchAddress("Lineshape fit regions vector", &FitRegionsPointer, &b_FitRegions);
    SessionTree->SetBranchAddress("Contaminants", &ContaminantsPointer, &b_Contaminants);
    SessionTree->SetBranchAddress("Recoil Conditions", &RecoilCondInfoVecPointer, &b_RecoilCondInfo);
    
    if(SessionTree->FindBranch("Recoil Hit-Pattern histos")){
      SessionTree->SetBranchAddress("Recoil Hit-Pattern histos", &RecoilHitPatList, &b_RecoilHitPat);
    }
    if(SessionTree->FindBranch("Recoil Hit-Pattern used axes")){
      SessionTree->SetBranchAddress("Recoil Hit-Pattern used axes", &RecoilHitPatUseWhichAxisPointer, &b_RecoilHitPatAxes);
    }
    if(SessionTree->FindBranch("pg phi-correlation order")){
      SessionTree->SetBranchAddress("pg phi-correlation order", &((*Info).PGphiOrder), &b_PGphiOrder);
    }
    
    SessionTree->SetBranchAddress("Spectra Alignment", &AlignVecPointer, &b_Align);
    SessionTree->SetBranchAddress("Response Function Type", &((*Info).respFtype), &b_ResponseType);
    SessionTree->SetBranchAddress("LOI feeders", &LOIfeederPointer, &b_LOIfeeder);
    SessionTree->SetBranchAddress("Contaminant feeders", &ContFeederPointer, &b_ContFeeder);
    SessionTree->SetBranchAddress("Feeder Contributions in percent", &((*Info).FeedingInPercent), &b_FeedingInPercent); 
    SessionTree->SetBranchAddress("MINUIT machine precision",  &((*Info).MINUITprec), &b_MINUITprec); 
    SessionTree->SetBranchAddress("MINUIT error definition",  &((*Info).MINUITerrDef), &b_MINUITerrDef); 
    if(SessionTree->FindBranch("Track Fit - Flag")){
      SessionTree->SetBranchAddress("Track Fit - Flag",  &((*Info).TrackFit), &b_TrackFit); 
      SessionTree->SetBranchAddress("Track Fit - Par",  &((*Info).TrackPar), &b_TrackPar); 
    }
    if(SessionTree->FindBranch("Simultaneously fit the energy alignment")){
      SessionTree->SetBranchAddress("Simultaneously fit the energy alignment", &((*Info).SimFitAlignment), &b_SimFitAlignment);
    }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

bool SessionHandler::checkAutoSave(char name[], bool need_sessions){
    //aborts if existence and fitness of file is not given
    //check wether file exists
    struct stat stFileInfo; 
    bool exist;
    // Check the file attributes - if it's 0, the file exists.
    exist=(stat(name,&stFileInfo)==0);
    
    if(exist){
      s_file = new TFile(name, "READ"); 
      if(s_file->IsZombie()){  //file is a zombie
          new ShowMessage(gClient->GetRoot(), GetRWin(), (char*) "Autosave File is a zombie. Recreating it now.");
          rApp->SetButtonState(2, kFALSE);
      }else if(need_sessions){
	  s_tree = (TTree*)(s_file)->Get("SessionTree");
	  if(!(s_tree->GetEntries())){ //No sessions in the file
	      new ShowMessage(gClient->GetRoot(), GetRWin(),(char*) "File doesn't contain any sessions.");
	      return false;
	  }
      }
      
      //Close File
      s_file->Close();
      
      //release memory
      delete s_file;
      
      s_file=NULL;
      s_tree=NULL;   
      
    }else{  //File doesn't exist	
        new ShowMessage(gClient->GetRoot(), GetRWin(),(char*) "Autosave File doesn't exist. Creating it now.");
        rApp->SetButtonState(2, kFALSE);
	openfile(name, true, false);
        
	//Close File
	s_file->Close();
	
	//release memory
	delete s_file;
	
	s_file=NULL;
	s_tree=NULL;
	
        return true;
    } 
    
    return true;
}


//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

int SessionHandler::openfile(TFile** fname, TTree** tree, char name[], bool overwrite, bool ReadOnly, bool CreateTree=false){
    //aborts if existence and fitness of file is not given
    //return 0 - everything is fine
    //return 1 - file doesn't exist 
    //return 2 - file is a zombie
    //return 3 - file doesn't contain a session tree
    
    //check wether file exists
    struct stat stFileInfo; 
    bool exist;
    // Check the file attributes - if it's 0, the file exists.
    exist=(stat(name,&stFileInfo)==0);
    if(overwrite){
	  *fname = new TFile(name, "RECREATE"); 
	  *tree = new TTree("SessionTree","Session Tree");
	  SetBranches(*tree);
    }
    else{
	if(exist){
	  if(ReadOnly){
	    *fname = new TFile(name, "READ"); 
	  }
	  else{
	    *fname = new TFile(name, "UPDATE"); 
	  }
      
	  if((*fname)->IsZombie()){
	    return 2;
	  }else{
	    *tree = (TTree*)(*fname)->Get("SessionTree");
	    if(*tree){
	      RegisterBranches(*tree);
	    }else{
	      if(CreateTree){
		*tree = new TTree("SessionTree","Session Tree");
		SetBranches(*tree);
	      }else return 3;
	    }
	  }
	}
	else{  	
	  return 1;
	} 
    }
    
    return 0;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

bool SessionHandler::GetFileContentShortInfo(char name[], vector<sessionInfo>* desc){
  desc->clear();
  int err = openfile(&s_file, &s_tree, name, false, true);
  if(err){
    if(err==1) new ShowMessage(gClient->GetRoot(), GetRWin(), (char*) "File doesn't exist.");
    if(err==2) new ShowMessage(gClient->GetRoot(), GetRWin(), (char*) "File is a zombie.");
    if(err==3) new ShowMessage(gClient->GetRoot(), GetRWin(), (char*) "File doesn't contain a session tree");
    
    return false;
  }
  
  sessionInfo tmpInfo;
  RegisterBranches(s_tree, &tmpInfo);
  
  for(int i=0; i< s_tree->GetEntries(); i++){
    b_stop_file->GetEntry(i);
    b_data_file->GetEntry(i);
    desc->push_back(tmpInfo);
  }  

  s_file->Close();

  
  //release memory
  delete s_file;
  
  s_file=NULL;
  s_tree=NULL;
  
  return true;
}


//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void SessionHandler::Save(bool overwrite, char name[], bool verbose){

    if(verbose){
	cout << "** Saving session in file '" << name <<"'";   
	if(overwrite){
	  cout << ", overwriting any old file"<<endl;
	}else{
	  cout << ", appending to any old file"<<endl;
	}
    }
    
    openfile(&s_file, &s_tree, name, overwrite, false);

    UpdateSavePars();
    
    //register branches
    if(s_tree) RegisterBranches(s_tree);
    else{
      cout << "NO SESSION TREE! NOT SAVED! " << endl;
      return;
    }
        
    ///set directory of file as current working dir (cwd)
    string thisDir=string(name);
    thisDir=thisDir.substr(0, thisDir.find_last_of('/'));
    sprintf(cwd, "%s",const_cast<char*>(thisDir.c_str())); 
    
    //convert data-file, stop-file and location of projections to relative paths
    sprintf(sInfo.stop_file, const_cast<char*>(RelPath(string(sInfo.stop_file), string(cwd)).c_str()));
    sprintf(sInfo.data_file, const_cast<char*>(RelPath(string(sInfo.data_file), string(cwd)).c_str()));
    if(sInfo.proj_exported) sprintf(sInfo.proj_file, const_cast<char*>(RelPath(string(sInfo.proj_file), string(cwd)).c_str()));    
      
    s_tree->Fill();    
    s_file->Write();    
    s_file->Close();
    
    //release memory
    delete s_file;
    
    s_file=NULL;
    s_tree=NULL;
    
    //restoring abs. paths of files
    sprintf(sInfo.stop_file, const_cast<char*>(AbsPath(string(sInfo.stop_file), string(cwd)).c_str()));
    sprintf(sInfo.data_file, const_cast<char*>(AbsPath(string(sInfo.data_file), string(cwd)).c_str()));
    if(sInfo.proj_exported) sprintf(sInfo.proj_file, const_cast<char*>(AbsPath(string(sInfo.proj_file), string(cwd)).c_str()));  
    
    cout << "** Session saved" << endl;
    
    
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

bool SessionHandler::AutoSave(){   
    UpdateSavePars();    
    
    if(checkAutoSave(autosaveloc, false)) openfile(&s_file, &s_tree, autosaveloc, false, false, true);
    
    if(s_tree) RegisterBranches(s_tree);
    else{
	cout << "NO SESSION TREE! NOT SAVED! " << endl;
	return false;
    }
        
    ///set directory of autosave file as current working dir (cwd)
    string thisDir=string(autosaveloc);
    thisDir=thisDir.substr(0, thisDir.find_last_of('/'));
    sprintf(cwd, "%s",const_cast<char*>(thisDir.c_str())); 
    
    //convert data-file, stop-file and location of projections to relative paths
    sprintf(sInfo.stop_file, const_cast<char*>(RelPath(string(sInfo.stop_file), string(cwd)).c_str()));
    sprintf(sInfo.data_file, const_cast<char*>(RelPath(string(sInfo.data_file), string(cwd)).c_str()));
    if(sInfo.proj_exported) sprintf(sInfo.proj_file, const_cast<char*>(RelPath(string(sInfo.proj_file), string(cwd)).c_str()));   
    
    s_tree->Fill();
    s_file->Write();
    s_file->Close();
    
    //release memory
    delete s_file;
    
    s_file=NULL;
    s_tree=NULL;
    
    //restoring abs. paths of files
    sprintf(sInfo.stop_file, const_cast<char*>(AbsPath(string(sInfo.stop_file), string(cwd)).c_str()));
    sprintf(sInfo.data_file, const_cast<char*>(AbsPath(string(sInfo.data_file), string(cwd)).c_str()));
    if(sInfo.proj_exported) sprintf(sInfo.proj_file, const_cast<char*>(AbsPath(string(sInfo.proj_file), string(cwd)).c_str()));  
    
    cout << "** Autosave done"<<endl;
    
    return true;
} 

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

bool SessionHandler::UpdateSavePars(){  
    //update Common parlist
    fManager3D->ConstructCommonParList();
    
    sInfo.npars = fManager3D->GetNPars();
    
    if(sInfo.fit_startpars) delete sInfo.fit_startpars;
    if(sInfo.fixed) delete sInfo.fixed;
    if(sInfo.range) delete sInfo.range;
    if(sInfo.rangeHI) delete sInfo.rangeHI;
    if(sInfo.rangeLO) delete sInfo.rangeLO;
    
    sInfo.fit_startpars = new Double_t[sInfo.npars];
    sInfo.fixed = new Bool_t[sInfo.npars];
    sInfo.range = new Bool_t[sInfo.npars];
    sInfo.rangeHI = new Double_t[sInfo.npars];
    sInfo.rangeLO = new Double_t[sInfo.npars];
    
    parlist = fManager3D->GetParlistPointer();  
    for(int p=0; p<sInfo.npars; p++){
      sInfo.fit_startpars[p] = (*parlist).start[p];
      sInfo.fixed[p] = (*parlist).fixed[p];
      sInfo.range[p] = (*parlist).range[p];
      sInfo.rangeHI[p] = (*parlist).rangeHI[p];
      sInfo.rangeLO[p] = (*parlist).rangeLO[p];
    }
    
    sInfo.tbins = fManager3D->GetThetaBins();    
    sInfo.excluded = fManager3D->GetExcludedAngles();
    sInfo.GammaType = mReader->GetGammaType();
    sInfo.GammaGridSpacing = mReader->GetGammaGridSpacing();
    
    //update background polynomial parameters, Fit regions, Contaminants and Recoil Conditionsn and Alignment vectors
    if(BGregionsOrderVec.size()) BGregionsOrderVec.clear();
    if(BGregionsVec.size()) BGregionsVec.clear();
    if(BGFitRegions.size()) BGFitRegions.clear();
    if(FitRegions.size()) FitRegions.clear();
    if(GammaSolidAngle.size()) GammaSolidAngle.clear();
    if(Contaminants.size()) Contaminants.clear();
    if(RecoilCondInfoVec.size()) RecoilCondInfoVec.clear();
    if(AlignVec.size()) AlignVec.clear();
    if(LOIfeeder.size()) LOIfeeder.clear();
    if(ContFeeder.size()) ContFeeder.clear();
    if(RecoilHitPatUseWhichAxis.size()) RecoilHitPatUseWhichAxis.clear();
    
    BGregionsOrderVec=(*(fManager3D->GetBGparlistPointer())).bgo;
    BGregionsVec = *(fManager3D->GetBGRegions());
    FitRegions=*(fManager3D->GetFitRegions());
    BGFitRegions=*(fManager3D->GetBGFitRegions());
    
    GammaSolidAngle=mReader->GetGammaSolidInfo();
  
    vector<Double_t> aFeeder;
    for(unsigned int i=0; i<fManager3D->GetLOIFeeders()->size(); i++){
        aFeeder.clear();
	if((*(fManager3D->GetLOIFeeders()))[i].IsLongLived) aFeeder.push_back(1);
	else aFeeder.push_back(0);
	
	if((*(fManager3D->GetLOIFeeders()))[i].HasOwnAngDist) aFeeder.push_back(1);
	else aFeeder.push_back(0);
	
	if((*(fManager3D->GetLOIFeeders()))[i].IsVisible) aFeeder.push_back(1);
	else aFeeder.push_back(0);
	
	aFeeder.push_back((*(fManager3D->GetLOIFeeders()))[i].npars);
	LOIfeeder.push_back(aFeeder);
    }
    
    vector<vector<Double_t > > aFeederVec;
    for(unsigned int i=0; i<fManager3D->GetContVec()->size(); i++){
	aFeederVec.clear();
	for(unsigned f=0; f<(*(fManager3D->GetContVec()))[i].FeederVec.size(); f++){
	    aFeeder.clear();
	    if((*(fManager3D->GetContVec()))[i].FeederVec[f].IsLongLived) aFeeder.push_back(1);
	    else aFeeder.push_back(0);
	    
	    if((*(fManager3D->GetContVec()))[i].FeederVec[f].HasOwnAngDist) aFeeder.push_back(1);
	    else aFeeder.push_back(0);
	    
	    if((*(fManager3D->GetContVec()))[i].FeederVec[f].IsVisible) aFeeder.push_back(1);
	    else aFeeder.push_back(0);
	    
	    aFeeder.push_back((*(fManager3D->GetContVec()))[i].FeederVec[f].npars);
	    aFeederVec.push_back(aFeeder);	  
	}
	ContFeeder.push_back(aFeederVec);
    }
    
    BGregionsOrderVecPointer = &BGregionsOrderVec;
    BGregionsVecPointer = &BGregionsVec;
    BGFitRegionsPointer = &BGFitRegions;
    FitRegionsPointer = &FitRegions;
    GammaSolidAnglePointer = &GammaSolidAngle;
    LOIfeederPointer = &LOIfeeder;
    ContFeederPointer = &ContFeeder;
    
    //Recoil detector 
    if(RecoilHitPatList) delete RecoilHitPatList;
    RecoilHitPatList = new TList();
    
    TH2F* dummyTH2 = new TH2F("dummy", "dummy", 1,0,1, 1,0,1);
    dummyTH2->SetBinContent(0, -12345); //overflow bin at -12345 for recognition
    
    for(unsigned int i=0; i<mReader->GetRecoilHitPatHists()->size(); i++){
      if((*(mReader->GetRecoilHitPatHists()))[i]) RecoilHitPatList->Add((*(mReader->GetRecoilHitPatHists()))[i]->Clone());
      else RecoilHitPatList->Add(dummyTH2);
    }
    
    //maximum multipole order for fitting particle-gamma azimuth angle correlation
    sInfo.PGphiOrder = fManager3D->GetPGphiOrder ();
    
    //fucking root makes problems with the pre-defined std::vector<double> objects in trees.
    //I just use a vector<vector<double> > with one element in it. Fuck it.
    AlignVec.push_back(*(fManager3D->GetAlignPointer()));
    AlignVecPointer = &AlignVec;
    
    Contaminants = *(fManager3D->GetContaminantsPointer());
    ContaminantsPointer = &Contaminants;
     
    RecoilCondInfoVec = *(mReader->GetRecoilCondInfo());
    RecoilCondInfoVecPointer = &RecoilCondInfoVec;
    
    RecoilHitPatUseWhichAxis.push_back(*(mReader->GetRecoilHitPatUseWhichAxis()));
    RecoilHitPatUseWhichAxisPointer = &RecoilHitPatUseWhichAxis;
    
    return true;
}
  
//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

bool SessionHandler::Load(char name[], int entry_sel, bool last){
  //return false -> no sessions saved in the file
  //return true -> all fine
  
    int n_entries;
    if(FitManager3D::fFitter){	//a FitManager3D-Object exists already
	delete fManager3D;
    }       
    if(MatrixReader::fReader){  //a ReadMatrix - Object exists already
        delete mReader;        
    }
    if(DecayHandler::fDecayer){	//a FitManager3D-Object exists already
	delete DecayHandler::getInstance();
    }
    
    int err;
    if(last){
	err=openfile(&s_file, &s_tree, autosaveloc, false, true);
	if(err){
	  if(err==3) new ShowMessage(gClient->GetRoot(), GetSWin(), (char*) "Autosave file doesn't contain any sessions.");
	  else cout << "openfile for autosave returned " << err << endl;
	  return false;
	}
	n_entries = s_tree->GetEntries();
	if(!n_entries){
	  cout << "no entries in the tree" << endl;
	    return false;
	}
	entry_sel=n_entries-1;		//pick last entry
    }else{
	err=openfile(&s_file, &s_tree, name, false, true);
	if(err){
	    cout << "openfile for filname'" << s_file << "' returned " << err << endl;
	    return false;
	}
	n_entries = s_tree->GetEntries();
	if(!n_entries){
	  return false;
	}
    }
    
    ///set directory of file as current working dir (cwd)
    string thisDir=string(name);
    thisDir=thisDir.substr(0, thisDir.find_last_of('/'));
    sprintf(cwd, "%s",const_cast<char*>(thisDir.c_str())); 
    
    ///load data
    // dimension of dynamic arrays:
    b_npars->GetEntry(entry_sel);
    
    // read all branches except for the dynamic arrays of fit parameters
    b_stop_file->GetEntry(entry_sel);
    b_data_file->GetEntry(entry_sel);
    b_proj_exported->GetEntry(entry_sel);
    b_proj_file->GetEntry(entry_sel);
    b_bgtype->GetEntry(entry_sel);
    b_RecoilCondInfo->GetEntry(entry_sel);
    b_SimFitBG->GetEntry(entry_sel);
    b_UseSolidAngleForDist->GetEntry(entry_sel);
    b_FeedingInPercent->GetEntry(entry_sel);
    b_MINUITprec->GetEntry(entry_sel);
    b_MINUITerrDef->GetEntry(entry_sel);
    b_TrackFit->GetEntry(entry_sel);
    b_TrackPar->GetEntry(entry_sel);
    b_tbins->GetEntry(entry_sel);
    if(s_tree->FindBranch("Simultaneously fit the energy alignment")){
      b_SimFitAlignment->GetEntry(entry_sel);
    }
    
    cout << "** Expecting " << sInfo.tbins << " angular bins" << endl;
        
    ///process data
    mReader = MatrixReader::getInstance();
    
    //read & add conditions on recoils 
    RecoilCondInfoVec = (*RecoilCondInfoVecPointer);
    if(mReader->GetRecoilCondInfo()->size()) mReader->GetRecoilCondInfo()->clear();
    
    for(vector<vector<Double_t> >::iterator i=RecoilCondInfoVec.begin(); i<RecoilCondInfoVec.end(); i++){
	    mReader->GetRecoilCondInfo()->push_back(*i);
    }
    
    //Hit-Pattern histos
    for(unsigned int i=0; i<mReader->GetRecoilHitPatHists()->size(); i++) delete (*(mReader->GetRecoilHitPatHists()))[i];
    mReader->GetRecoilHitPatHists()->clear();
    mReader->GetRecoilHitPatUseWhichAxis()->clear();
    
    //vector with key for used HitPattern-Axes
    if(s_tree->FindBranch("Recoil Hit-Pattern used axes")){
	b_RecoilHitPatAxes->GetEntry(entry_sel);
	RecoilHitPatUseWhichAxis=(*RecoilHitPatUseWhichAxisPointer);
    }
    
    if(s_tree->FindBranch("Recoil Hit-Pattern histos")){
      b_RecoilHitPat->GetEntry(entry_sel);
      TH2* thisHist;
      for(int i=0; i<RecoilHitPatList->GetSize(); i++){
	thisHist=(TH2*) RecoilHitPatList->At(i);
	if(thisHist->GetBinContent(0) == -12345){	//empty dummy histogram (can't save NULL pointers in a TList...)
	  mReader->GetRecoilHitPatHists()->push_back(NULL);
	  mReader->GetRecoilHitPatUseWhichAxis()->push_back(1); //vector with key for used HitPattern-Axes
	}else{
	  mReader->GetRecoilHitPatHists()->push_back((TH2*) thisHist->Clone());
	  //vector with key for used HitPattern-Axes
	  if(s_tree->FindBranch("Recoil Hit-Pattern used axes")){
	      mReader->GetRecoilHitPatUseWhichAxis()->push_back(RecoilHitPatUseWhichAxis[0][i]);
	  }
	  else{
	    mReader->GetRecoilHitPatUseWhichAxis()->push_back(1);
	  }
	}	
      }
    }else{
      cout << "No Recoil hit pattern hist found" << endl;
      for(vector<vector<Double_t> >::iterator i=RecoilCondInfoVec.begin(); i<RecoilCondInfoVec.end(); i++){
	    /// FAKE HitPatterns
	    mReader->GetRecoilHitPatHists()->push_back(NULL);
	    mReader->GetRecoilHitPatUseWhichAxis()->push_back(1); //vector with key for used HitPattern-Axes
      }
    }
    
    //read stopping matrix
    if(stringify(sInfo.stop_file)=="---"){  //No stop file specified
        mReader->CreateDummyStopFile();
    }else{
      
	//read stop-file
        //save file contains relaitve path, convert to absolute path, directory of safe file is stored in 'cwd'
	sprintf(sInfo.stop_file, const_cast<char*>(AbsPath(string(sInfo.stop_file), string(cwd)).c_str()));
	mReader->read(sInfo.stop_file);
	
	//if projection was exported: read it
	if(sInfo.proj_exported){
	      //save file contains relaitve path, convert to absolute path, directory of safe file is stored in 'cwd'
	      sprintf(sInfo.proj_file, const_cast<char*>(AbsPath(string(sInfo.proj_file), string(cwd)).c_str()));
	      mReader->ImportProjections(sInfo.proj_file);
	}
    }
     
    fManager3D=FitManager3D::getInstance();
    
    //Read Data
    //save file contains relaitve path, convert to absolute path, directory of safe file is stored in 'cwd'
    sprintf(sInfo.data_file, const_cast<char*>(AbsPath(string(sInfo.data_file), string(cwd)).c_str()));
    fManager3D->ReadData3DFromText(sInfo.data_file);
    
    if(sInfo.SimFitAlignment){
      fManager3D->AddNPars(fManager3D->GetThetaBins());
      fManager3D->InitParList(fManager3D->GetAlignmentParListPointer(), fManager3D->GetThetaBins());
      fManager3D->SetNParsAlignment(fManager3D->GetThetaBins());
    }
    
    //init projected matrices
    if(!(sInfo.proj_exported)) mReader->InitProjections();
    
    b_ResponseType->GetEntry(entry_sel);
    // Initialize detector response parameters
    fManager3D->InitDetPars();    
      
    //alignment branch: read and apply it
    b_Align->GetEntry(entry_sel);
    AlignVec=(*AlignVecPointer);
    for(int i=0; i<fManager3D->GetThetaBins(); i++){
	fManager3D->SetAlignment(i, AlignVec[0][i]);
    }
    
    //specify type of Gamma Detector
    b_GammaType->GetEntry(entry_sel);
    mReader->SetGammaType(sInfo.GammaType);
    
    //set the grid spacing for integration over the detector solid angle
    b_GammaGrid->GetEntry(entry_sel);
    mReader->SetGammaGridSpacing(sInfo.GammaGridSpacing);
        
    //Set the the lineshape and background fit regions and the azimuth angle coverage of the Gamma detectors
    b_FitRegions->GetEntry(entry_sel);
    FitRegions=(*FitRegionsPointer);
    
    b_BGFitRegions->GetEntry(entry_sel);
    BGFitRegions=(*BGFitRegionsPointer);
    
    (*(mReader->GetGammaSolidInfoAdd())).clear();
    b_GammaSolidAngle->GetEntry(entry_sel);    
    GammaSolidAngle = (*GammaSolidAnglePointer);
    
    *(fManager3D->GetFitRegions()) = FitRegions;
    *(fManager3D->GetBGFitRegions()) = BGFitRegions;
    
    for(int i=0; i<fManager3D->GetThetaBins(); i++){
	(*(mReader->GetGammaSolidInfoAdd())).push_back(GammaSolidAngle[i]);
    }
    
    fManager3D->CountNFitBins();
    
    //calculate solid angle covered in each polar angle bin
    mReader->UpdateSolidAngles();
    
    //Set maximum multipole order for fitting particle-gamma azimuth angle correlation
    if(s_tree->FindBranch("pg phi-correlation order")){
      b_PGphiOrder->GetEntry(entry_sel);
    }else{
      sInfo.PGphiOrder=0;
    }
    fManager3D->SetPGphiOrder(sInfo.PGphiOrder);
    
    //construct the common parameter list
    fManager3D->ConstructCommonParList();
           
    //Add LOI feeders
    cout << "********************   Feeders for the Lineshape of Interest   ***********************" << endl;
    s_tree->SetBranchAddress("LOI feeders", &LOIfeederPointer, &b_LOIfeeder);
    b_LOIfeeder->GetEntry(entry_sel);
    LOIfeeder = (*LOIfeederPointer);
    if(LOIfeeder.size()) cout << "** Adding " << LOIfeeder.size() << " Feeders to the Lineshape of interest:" << endl;
    else cout << "** Lineshape of Interest has no feeders" << endl;
    for(unsigned int i=0; i<LOIfeeder.size(); i++){
	char **name;
	name = new char*[2*fManager3D->GetNParsAngDist()];
	for(int a=0; a<2*fManager3D->GetNParsAngDist(); a++) name[a] = new char[256];
      
	FeederStruct NewFeeder;
	cout << "   #" << i+1 << ": ";
	NewFeeder.IsLongLived = ((*LOIfeederPointer)[i][0] == 1.);
	if(NewFeeder.IsLongLived) cout << "long lived, ";
	else cout << "short lived, ";
	NewFeeder.HasOwnAngDist = ((*LOIfeederPointer)[i][1] == 1.);
	if(NewFeeder.HasOwnAngDist) cout << "with own angular distribution, ";
	else cout << "without own angular distribution, ";
	NewFeeder.IsVisible = ((*LOIfeederPointer)[i][2] == 1.);
	if(NewFeeder.IsVisible) cout << "visible"<<endl;
	else cout << "not visible"<<endl;
	NewFeeder.npars = (*LOIfeederPointer)[i][3];
	if(sInfo.FeedingInPercent) NewFeeder.parDesc.push_back(string("contribution [percent]"));
	else NewFeeder.parDesc.push_back(string("contribution [counts]"));
	if(!(NewFeeder.IsLongLived))  NewFeeder.parDesc.push_back((char*) "lifetime [ps]");
	if(NewFeeder.HasOwnAngDist){
	  for(int a=0; a<fManager3D->GetNParsAngDist(); a++){
	    sprintf(name[a], "fed fraction %s", fManager3D->GetParDescriptionAngDist(a));
	    NewFeeder.parDesc.push_back(name[a]);
	  }
	}
	if(NewFeeder.IsVisible){
	  NewFeeder.parDesc.push_back((char*) "feeder peak E_gamma [keV]");
	  for(int a=0; a<fManager3D->GetNParsAngDist(); a++){
	    sprintf(name[fManager3D->GetNParsAngDist()+a], "feeder peak %s", fManager3D->GetParDescriptionAngDist(a));
	    NewFeeder.parDesc.push_back(name[fManager3D->GetNParsAngDist()+a]);
	  }
	}
	
	fManager3D->InitParList(&(NewFeeder.parlist), NewFeeder.npars);
	
	fManager3D->AddLOIFeeder(NewFeeder);
	fManager3D->AddNPars(NewFeeder.npars);
	
	for(int a=0; a<2*fManager3D->GetNParsAngDist(); a++) delete[] name[a];
	delete[] name;
    }
    
    //Add contaminants
    
    cout << "********************************   Contaminants   ***********************************" << endl;
    s_tree->SetBranchAddress("Contaminants", &ContaminantsPointer, &b_Contaminants);
    b_Contaminants->GetEntry(entry_sel);
    Contaminants=(*ContaminantsPointer);
    if(fManager3D->GetContaminantsPointer()->size()){
	  fManager3D->GetContaminantsPointer()->clear();
    }
    if(Contaminants.size()){
	  cout << "** Adding " << Contaminants.size() << " Contaminants:" << endl;
	  for(vector<vector<Double_t> >::iterator i=Contaminants.begin() ; i<Contaminants.end(); i++){
	      fManager3D->AddContaminant((*i));
	  }
    }else cout << "** No contaminants to add" << endl;
    
    //Add Contaminant feeders
    s_tree->SetBranchAddress("Contaminant feeders", &ContFeederPointer, &b_ContFeeder);
    b_ContFeeder->GetEntry(entry_sel);
    ContFeeder = (*ContFeederPointer);
    
    for(unsigned int c=0; c<ContFeeder.size(); c++){
	if(ContFeeder[c].size()) cout << "** Adding " << ContFeeder[c].size() << " Feeders to Contaminant " << c+1 <<":" << endl;
	else cout << "** Contaminant " << c+1 << " has no Feeders" << endl;
	for(unsigned int f=0; f<ContFeeder[c].size(); f++){
		char **name;
		name = new char*[2*fManager3D->GetNParsAngDist()];
		for(int a=0; a<2*fManager3D->GetNParsAngDist(); a++) name[a] = new char[256];
	
		FeederStruct NewFeeder;
		cout << "   #" << f+1 << ": ";
		NewFeeder.IsLongLived = (ContFeeder[c][f][0] == 1.);
		if(NewFeeder.IsLongLived) cout << "long lived, ";
		else cout << "short lived, ";
		NewFeeder.HasOwnAngDist = (ContFeeder[c][f][1] == 1.);
		if(NewFeeder.HasOwnAngDist) cout << "with own angular distribution, ";
		else cout << "without own angular distribution, ";
		NewFeeder.IsVisible = (ContFeeder[c][f][2] == 1.);
		if(NewFeeder.IsVisible) cout << "visible"<<endl;
		else cout << "not visible"<<endl;
		NewFeeder.npars = ContFeeder[c][f][3];
		NewFeeder.parDesc.push_back(string("contribution [percent]"));
		if(!(NewFeeder.IsLongLived))  NewFeeder.parDesc.push_back((char*) "lifetime [ps]");
		if(NewFeeder.HasOwnAngDist){
		  for(int a=0; a<fManager3D->GetNParsAngDist(); a++){
		    sprintf(name[a], "fed fraction %s", fManager3D->GetParDescriptionAngDist(a));
		    NewFeeder.parDesc.push_back(name[a]);
		  }
		}
		if(NewFeeder.IsVisible){
		    NewFeeder.parDesc.push_back((char*) "feeder peak E_gamma [keV]");
		    for(int a=0; a<fManager3D->GetNParsAngDist(); a++){
		      sprintf(name[fManager3D->GetNParsAngDist()+a], "feeder peak %s", fManager3D->GetParDescriptionAngDist(a));
		      NewFeeder.parDesc.push_back(name[fManager3D->GetNParsAngDist()+a]);
		    }
		}
		
		fManager3D->InitParList(&(NewFeeder.parlist), NewFeeder.npars);
			
		fManager3D->AddContFeeder(c, NewFeeder);
		fManager3D->AddNPars(NewFeeder.npars);
	}
    }
    
    s_tree->SetBranchAddress("Background Regions Function Polynome order Vector", &BGregionsOrderVecPointer, &b_BGregionsOrderVec);
    s_tree->SetBranchAddress("Background Regions Vector", &BGregionsVecPointer, &b_BGregionsVec);

    b_BGregionsOrderVec->GetEntry(entry_sel);
    BGregionsOrderVec = (*BGregionsOrderVecPointer);

    b_BGregionsVec->GetEntry(entry_sel);
    BGregionsVec = (*BGregionsVecPointer);

    if(BGregionsOrderVec.size() != static_cast<unsigned int>(fManager3D->GetThetaBins())){
      if(GetRApp()->GetSesWin()) new ShowMessage(gClient->GetRoot(), GetSWin(), (char*) "Size of BG regions vector is NOT the number of angular bins!");
      else new ShowMessage(gClient->GetRoot(), GetRWin(), (char*) "Size of BG regions vector is NOT the number of angular bins!");
    }

    for(unsigned int i=0; i<BGregionsOrderVec.size(); i++){
      for(unsigned int r=0; r<BGregionsOrderVec[i].size(); r++){
	  if(r==0) fManager3D->InitBGPars(i, 1, BGregionsOrderVec[i][0]);
	  else{
	    fManager3D->AddBGRegion(i);
	    fManager3D->InitBGPars(i, r+1, BGregionsOrderVec[i][r]);
	  }
      }
    }

    *(fManager3D->GetBGRegions()) = BGregionsVec;
    
    fManager3D->ConstructCommonParList();
    
    //provide a 'target' for the fit paramters
    if(sInfo.fit_startpars) delete sInfo.fit_startpars;
    if(sInfo.fixed) delete sInfo.fixed;
    if(sInfo.range) delete sInfo.range;
    if(sInfo.rangeHI) delete sInfo.rangeHI;
    if(sInfo.rangeLO) delete sInfo.rangeLO;
    
    sInfo.fit_startpars = new Double_t[sInfo.npars];
    sInfo.fixed = new Bool_t[sInfo.npars];
    sInfo.range = new Bool_t[sInfo.npars];
    sInfo.rangeHI = new Double_t[sInfo.npars];
    sInfo.rangeLO = new Double_t[sInfo.npars];
    
    sInfo.tbins = fManager3D->GetThetaBins();    
    sInfo.excluded = fManager3D->GetExcludedAngles();
    sInfo.GammaType = mReader->GetGammaType();
    
    // re-set branch-ads, read fit parameters
    s_tree->SetBranchAddress("Fit start parameters", sInfo.fit_startpars, &b_fit_startpars); 
    s_tree->SetBranchAddress("Fixed Fit parameters", sInfo.fixed, &b_fixed);
    s_tree->SetBranchAddress("parameter range limited", sInfo.range, &b_range);
    s_tree->SetBranchAddress("Fit parameters upper limit", sInfo.rangeHI, &b_rangeHI);
    s_tree->SetBranchAddress("Fit parameters lower limit", sInfo.rangeLO, &b_rangeLO); 
    s_tree->SetBranchAddress("Polar Angle bins excluded from fit", sInfo.excluded, &b_excluded);    
    b_fit_startpars->GetEntry(entry_sel);
    
    //read excluded polar angle bins
    b_excluded->GetEntry(entry_sel);
    // set parameters in FitManager-object
    fManager3D->SetStartPars(sInfo.fit_startpars);      
    fManager3D->SetExcludedAngles(sInfo.excluded);
     
    // count number of bins used for the fit (after fit regions are set and polar angles are excluded)
    fManager3D->CountNFitBins();
    
    //distribute the common parameter list
    fManager3D->DistributeCommonParList();
    
    /// Background    
    // apply background parameters
    if(sInfo.bgtype==0){  //same BG for all angles
	for(unsigned int r=1; r<=(*(fManager3D->GetBGRegions()))[0].size()+1; r++){
	    fManager3D->SetBGoneforall(fManager3D->GetBGstartpars(0,r),r);
	}
    }else{  //individual BG for every angle
	for(int t=0; t<fManager3D->GetThetaBins(); t++){
	    for(unsigned int r=1; r<=(*(fManager3D->GetBGRegions()))[t].size()+1; r++){
		fManager3D->SetBGoneTheta(fManager3D->GetBGstartpars(t,r), t, r);
	    }
	}
    }
    
    //fix and range paramters
    b_fixed->GetEntry(entry_sel);
    b_range->GetEntry(entry_sel);
    b_rangeHI->GetEntry(entry_sel);
    b_rangeLO->GetEntry(entry_sel);
    for(int i=0; i<sInfo.npars; i++){
      if(sInfo.fixed[i])fManager3D->FixPar(i, sInfo.fit_startpars[i]);
      else if(sInfo.range[i])fManager3D->RangePar(i, sInfo.rangeLO[i], sInfo.rangeHI[i]);
      else fManager3D->FreePar(i);
    }
    
    //give the parameters to the fit function
    fManager3D->ApplyPars();  
    
    if(stringify(sInfo.stop_file)=="---"){  //No stop file specified
        //make dummy projections
        mReader->ProjectDummy();
    }else{
        //check if projected stopping matrix was exported
        if(!(sInfo.proj_exported)){    //project ion traces now?
//             bool dec;
// 	    
// 	    if(GetRApp()->GetSesWin()) new ShowYesNo(gClient->GetRoot(), GetSWin(),(char*) "Project the stopping matrix now?", dec);
// 	    else new ShowYesNo(gClient->GetRoot(), GetRWin(),(char*) "Project the stopping matrix now?", dec);
//             
//             if(dec){
//               mReader->DoAllProjections();
//             }else{
	      //make dummy projections
	      mReader->ProjectDummy();
// 	    }
        }
    }
    
    //update ShapeCalculator object
    fManager3D->GetSCalc()->GetContaminants();
    fManager3D->GetSCalc()->GetFeeders();
    
    
    //release memory
    delete s_file;
    
    s_file=NULL;
    s_tree=NULL;
    
    cout << "**************************************************************************************" << endl;
    cout << "**************************** LOADING FILE COMPLETE ***********************************" << endl;
    cout << "**************************************************************************************" << endl;
//      fManager3D->PrintPars();
    return true;   
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

int SessionHandler::GetDataDimension(char fname[]){
    ifstream fi; 
    fi.open(fname); // data file
    
    //check wether file is open
    if(!fi){
      cout << "XXX DATA FROM TEXTFILE: file '"<<fname<<"' not found!"<<endl;
      return 0;
    }
    istringstream isst;// (stringstream::in | stringstream::out); 
    string OneLine;
    Double_t dummy;
    int dim=0;  
    getline(fi, OneLine);
    while(OneLine.empty())getline(fi, OneLine); //drop empty lines at the beginning
    isst.str(OneLine);
    
    //count number if colums in the file
    while(isst >> dummy) dim++;
    
    cout << "** Dimension of Data is "<<dim<<endl;
    
    if(dim==2 || dim==3)return dim;
    else return 0;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void SessionHandler::RefreshFitMan3D(){
  fManager3D = FitManager3D::getInstance();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....
