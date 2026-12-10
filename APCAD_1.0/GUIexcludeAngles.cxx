/// ****************************************************************
/// ** FILE: GUIexcludeAngles.cxx
/// ** provides GUI for excluding polar angles from fit
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#include "GUIexcludeAngles.h"

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

ExcludeAnglesFrame::ExcludeAnglesFrame(TGCompositeFrame* cont) : TGVerticalFrame(cont){
    
  InitFriends();
   
  cont->AddFrame(this, new TGLayoutHints(kLHintsExpandX | kLHintsExpandY | kLHintsFillY | kLHintsFillX, 0,0,0,0));
  
        // horizontal frame
        exclude_hf = new TGHorizontalFrame(this,260,26,kHorizontalFrame);
        AddFrame(exclude_hf, new TGLayoutHints(kLHintsCenterX | kLHintsExpandY | kLHintsFillY | kLHintsExpandX | kLHintsFillX,25,25,25,2));

	TGGroupFrame *active_gf = new TGGroupFrame(exclude_hf,"Active Bins");

	    // list box
	    active_list = new TGListBox(active_gf);
	    active_list->Connect("Selected(Int_t)", "ExcludeAnglesFrame", this, "SetState(Int_t)");
	    active_gf->AddFrame(active_list, new TGLayoutHints(kLHintsExpandX | kLHintsFillX | kLHintsExpandY | kLHintsFillY,0,0,2,2));

	    active_gf->SetLayoutManager(new TGVerticalLayout(active_gf));
// 	    active_gf->Resize(250,500);
	    exclude_hf->AddFrame(active_gf, new TGLayoutHints(kLHintsExpandX | kLHintsFillX | kLHintsExpandY | kLHintsFillY,2,2,2,2));

	// "fGroupFrame741" group frame
	TGGroupFrame *inactive_gf = new TGGroupFrame(exclude_hf,"Inactive Bins");

	    // list box
	    inactive_list = new TGListBox(inactive_gf);
	    inactive_list->Connect("Selected(Int_t)", "ExcludeAnglesFrame", this, "SetState(Int_t)");
	    inactive_gf->AddFrame(inactive_list, new TGLayoutHints(kLHintsExpandX | kLHintsFillX | kLHintsExpandY | kLHintsFillY,0,0,2,2));

	    inactive_gf->SetLayoutManager(new TGVerticalLayout(inactive_gf));
// 	    inactive_gf->Resize(250,500);
	    exclude_hf->AddFrame(inactive_gf, new TGLayoutHints(kLHintsExpandX | kLHintsFillX | kLHintsExpandY | kLHintsFillY,2,2,2,2));
	
        // horizontal frame
         ExclAng_ActOnAll_hf = new TGHorizontalFrame(this,260,26,kHorizontalFrame|kFixedWidth);
         AddFrame(ExclAng_ActOnAll_hf, new TGLayoutHints(kLHintsCenterX | kLHintsTop,2,2,35,35));
         
                   includeAll_button = new TGTextButton(ExclAng_ActOnAll_hf,"Include All");
                   includeAll_button->SetTextJustify(36);
                   includeAll_button->SetMargins(0,0,0,0);
                   includeAll_button->SetWrapLength(-1);
                   includeAll_button->Resize(53,22);
                   includeAll_button->Connect("Clicked()","ExcludeAnglesFrame",this,"InclAll()");
                   ExclAng_ActOnAll_hf->AddFrame(includeAll_button, new TGLayoutHints(kLHintsExpandX | kLHintsFillX  | kLHintsTop,2,5,2,2));
                   
                   excludeAll_button = new TGTextButton(ExclAng_ActOnAll_hf,"Exclude All");
                   excludeAll_button->SetTextJustify(36);
                   excludeAll_button->SetMargins(0,0,0,0);
                   excludeAll_button->SetWrapLength(-1);
                   excludeAll_button->Resize(52,22);
                   excludeAll_button->Connect("Clicked()","ExcludeAnglesFrame",this,"ExclAll()");
                   ExclAng_ActOnAll_hf->AddFrame(excludeAll_button, new TGLayoutHints(kLHintsExpandX | kLHintsFillX  | kLHintsTop,5,2,2,2));

	  Update();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

ExcludeAnglesFrame::~ExcludeAnglesFrame(){
    SetCleanup(kDeepCleanup);
    Cleanup();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void ExcludeAnglesFrame::InitFriends(){
    fManager3D = FitManager3D::getInstance();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void ExcludeAnglesFrame::InclAll(){
    active_list->RemoveAll();
    inactive_list->RemoveAll();
    for (int k = 0; k < fManager3D->GetThetaBins(); k++) {
                (fManager3D->GetExcludedAngles())[k]=false;
                char tmp[20];
                sprintf(tmp, "%i) %.2f deg",k+1, fManager3D->GetTheta(k));
                active_list->AddEntry(tmp, k);
    }
    MapSubwindows();    
    Layout();
    MapWindow();  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void ExcludeAnglesFrame::ExclAll(){
    active_list->RemoveAll();
    inactive_list->RemoveAll();
    for (int k = 0; k < fManager3D->GetThetaBins(); k++) {
                (fManager3D->GetExcludedAngles())[k]=true;
                char tmp[20];
                sprintf(tmp, "%i) %.2f deg",k+1,  fManager3D->GetTheta(k));
                inactive_list->AddEntry(tmp, k);
    }
    
    //fix parameters for energy alignment, response functions and background
    for(int i=0; i<fManager3D->GetNParsAlignment() + fManager3D->GetNParsDet() + fManager3D->GetNParsBG(); i++) fManager3D->FixPar(i);
    
    MapSubwindows();    
    Layout();
    MapWindow();  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void ExcludeAnglesFrame::Update(){
    active_list->RemoveAll();
    inactive_list->RemoveAll();
    for (int k = 0; k < fManager3D->GetThetaBins(); k++) {
                char tmp[20];
                sprintf(tmp, "%i) %.2f deg",k+1, fManager3D->GetTheta(k));
                if((fManager3D->GetExcludedAngles())[k]) inactive_list->AddEntry(tmp, k);
		else active_list->AddEntry(tmp, k);
    }
    MapSubwindows();    
    Layout();
    MapWindow();  

    fManager3D->CountNFitBins();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void ExcludeAnglesFrame::SetState(int sel){
    if((fManager3D->GetExcludedAngles())[sel]) (fManager3D->GetExcludedAngles())[sel]=false;
    else{ //exclude angle
      (fManager3D->GetExcludedAngles())[sel]=true;
      //fix all parameters depending only on the data for that excluded angle
      int offset=fManager3D->GetNParsAlignment();
      
      //energy alignment
      if(offset) fManager3D->FixPar(sel);
      
      //response parameters
      for(int i=sel*fManager3D->GetNParsResp() + offset; i<(sel+1)*fManager3D->GetNParsResp() + offset; i++) fManager3D->FixPar(i);
      
      //background parameters
      int nParsThisBG=0;
      for(unsigned int i=1; i<=(*(fManager3D->GetBGRegions()))[sel].size()+1; i++){
	nParsThisBG+=fManager3D->GetBGorder(sel, i)+1;
      }
      
      for(int i=fManager3D->GetBGfirstPar(sel,0); i<fManager3D->GetBGfirstPar(sel, 0)+nParsThisBG; i++) fManager3D->FixPar(i);
    }
    Update();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....
