/// ****************************************************************
/// ** FILE: GUIfitRegions.cxx
/// ** provides GUI for setting fit regions
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#include "GUIfitRegions.h"
#include "uiscale.h"

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

FitRegionsFrame::FitRegionsFrame(TGCompositeFrame* cont) : TGVerticalFrame(cont){
    
  InitFriends();
  
  datahist=NULL;
  
  X1=0;
  Y1=0.;
   
  cont->AddFrame(this, new TGLayoutHints(kLHintsExpandX | kLHintsExpandY | kLHintsFillY | kLHintsFillX, 0,0,0,0));
  
  
        FitRegions_embcanvas = new TRootEmbeddedCanvas("Data-Plot",this, UIS(200),UIS(400)); 
        AddFrame(FitRegions_embcanvas, new TGLayoutHints(kLHintsExpandX|kLHintsFillX|kLHintsExpandY|kLHintsTop,0,0,0,UIS(5)));//slider
       
        Hslider = new TGDoubleHSlider(this, 190, kDoubleScaleNo, -1,
                                       kHorizontalFrame);
                Hslider->Connect("PositionChanged()", "FitRegionsFrame", this, "SliderMoved()");
                Hslider->SetRange(0,fManager3D->GetEBins());
                Hslider->SetPosition(0,fManager3D->GetEBins());
          
        AddFrame(Hslider, new TGLayoutHints(kLHintsExpandX|kLHintsFillX|kLHintsTop,UIS(5),UIS(5),0,0));
        
        FitRegions_canvas = FitRegions_embcanvas->GetCanvas();
        FitRegions_canvas->SetBorderMode(0);
        FitRegions_canvas->cd();
//         FitRegions_canvas->Connect("RangeAxisChanged()", "FitRegionsFrame", this, "UpdateFitRegionLines(=kTRUE)");
        
        FitRegions_canvas->Connect("ProcessedEvent(Int_t,Int_t,Int_t,TObject*)", "FitRegionsFrame", this, "SetFitRegionsEvent(Int_t,Int_t,Int_t,TObject*)");
        gPad->Connect("RangeChanged()", "FitRegionsFrame", this, "UpdateFitRegionLines(=kTRUE)");
        
        if(datahist) delete datahist;
        datahist = fManager3D->GetData(0);
        datahist->SetTitle("Exp. Data, first angluar bin");
        datahist->SetStats(0);
        datahist->Draw(); 
    
           // horizontal frame
           TGHorizontalFrame *FitRegions_AngleSelect_hf = new TGHorizontalFrame(this,kHorizontalFrame);
                 
                 // one angle back button
                 GoThetaBack_button = new TGTextButton(FitRegions_AngleSelect_hf,"<");
                 GoThetaBack_button->SetTextJustify(36);
                 GoThetaBack_button->SetMargins(0,0,0,0);
                 GoThetaBack_button->SetWrapLength(-1);
                 GoThetaBack_button->Resize(UIS(15),UIS(22));
                 GoThetaBack_button->Connect("Clicked()","FitRegionsFrame",this,"FitRegionsSelectAngle(=-1)");
                 FitRegions_AngleSelect_hf->AddFrame(GoThetaBack_button, new TGLayoutHints(kLHintsCenterX | kLHintsTop,UIS(2),UIS(2),UIS(2),0));
              
                 // combo box
                 FitRegions_AngleSelect_Combo = new TGComboBox(FitRegions_AngleSelect_hf,-1,kHorizontalFrame | kSunkenFrame | kDoubleBorder | kOwnBackground);
                 FitRegions_AngleSelect_Combo->Resize(UIS(120),UIS(22));
                 for (int i = 0; i < fManager3D->GetThetaBins(); i++) {
                    char tmp[20];
                    sprintf(tmp, "%i) %.2f deg",i+1, fManager3D->GetTheta(i));
                    FitRegions_AngleSelect_Combo->AddEntry(tmp, i);
                 }         
                 FitRegions_AngleSelect_Combo->Select(0);
                 FitRegions_AngleSelect_Combo->Connect("Selected(Int_t)", "FitRegionsFrame", this, "FitRegionsSelectAngle(Int_t)");
                 FitRegions_AngleSelect_hf->AddFrame(FitRegions_AngleSelect_Combo, new TGLayoutHints(kLHintsCenterX | kLHintsTop,UIS(4),UIS(4),UIS(1),0));
                 
                 // one angle forward button
                 GoThetaForward_button = new TGTextButton(FitRegions_AngleSelect_hf,">");
                 GoThetaForward_button->SetTextJustify(36);
                 GoThetaForward_button->SetMargins(0,0,0,0);
                 GoThetaForward_button->SetWrapLength(-1);
                 GoThetaForward_button->Resize(UIS(15),UIS(22));
                 GoThetaForward_button->Connect("Clicked()","FitRegionsFrame",this,"FitRegionsSelectAngle(=-2)");
                 FitRegions_AngleSelect_hf->AddFrame(GoThetaForward_button, new TGLayoutHints(kLHintsLeft | kLHintsCenterX | kLHintsTop,UIS(1),0,UIS(1),0));
                                
                 FitRegions_SetForAll_button = new TGTextButton(FitRegions_AngleSelect_hf,"Set for all angles");
                 FitRegions_SetForAll_button->SetTextJustify(36);
                 FitRegions_SetForAll_button->SetMargins(0,0,0,0);
                 FitRegions_SetForAll_button->SetWrapLength(-1);
                 FitRegions_SetForAll_button->Resize(UIS(120),UIS(22));
                 FitRegions_SetForAll_button->Connect("Clicked()","FitRegionsFrame",this,"SetFitRegionsForAll()");
                 FitRegions_AngleSelect_hf->AddFrame(FitRegions_SetForAll_button, new TGLayoutHints(kLHintsLeft | kLHintsCenterX | kLHintsTop,UIS(5),UIS(2),UIS(2),0));
                 
                 FitRegions_AutoSet_button = new TGTextButton(FitRegions_AngleSelect_hf,"Auto");
                 FitRegions_AutoSet_button->SetTextJustify(36);
                 FitRegions_AutoSet_button->SetMargins(0,0,0,0);
                 FitRegions_AutoSet_button->SetWrapLength(-1);
                 FitRegions_AutoSet_button->Resize(UIS(120),UIS(22));
                 FitRegions_AutoSet_button->Connect("Clicked()","FitRegionsFrame",this,"SetFitRegionsAuto()");
                 FitRegions_AngleSelect_hf->AddFrame(FitRegions_AutoSet_button, new TGLayoutHints(kLHintsLeft | kLHintsCenterX | kLHintsTop,UIS(5),UIS(2),UIS(2),0));
                      
                 FitRegions_ClearThis_button = new TGTextButton(FitRegions_AngleSelect_hf,"Clear");
                 FitRegions_ClearThis_button->SetTextJustify(36);
                 FitRegions_ClearThis_button->SetMargins(0,0,0,0);
                 FitRegions_ClearThis_button->SetWrapLength(-1);
                 FitRegions_ClearThis_button->Resize(UIS(120),UIS(22));
                 FitRegions_ClearThis_button->Connect("Clicked()","FitRegionsFrame",this,"FitRegionsClear(=false)");
                 FitRegions_AngleSelect_hf->AddFrame(FitRegions_ClearThis_button, new TGLayoutHints(kLHintsLeft | kLHintsCenterX | kLHintsTop,UIS(5),UIS(2),UIS(2),0));
                      
                 FitRegions_ClearAll_button = new TGTextButton(FitRegions_AngleSelect_hf,"Clear All");
                 FitRegions_ClearAll_button->SetTextJustify(36);
                 FitRegions_ClearAll_button->SetMargins(0,0,0,0);
                 FitRegions_ClearAll_button->SetWrapLength(-1);
                 FitRegions_ClearAll_button->Resize(UIS(120),UIS(22));
                 FitRegions_ClearAll_button->Connect("Clicked()","FitRegionsFrame",this,"FitRegionsClear(=true)");
                 FitRegions_AngleSelect_hf->AddFrame(FitRegions_ClearAll_button, new TGLayoutHints(kLHintsLeft | kLHintsCenterX | kLHintsTop,UIS(5),UIS(2),UIS(2),0));
        
           AddFrame(FitRegions_AngleSelect_hf, new TGLayoutHints(kLHintsCenterX,UIS(2),UIS(2),UIS(2),UIS(5)));
   
  MapSubwindows();    
  Layout();
  MapWindow();  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

FitRegionsFrame::~FitRegionsFrame(){
    
    fManager3D->CountNFitBins();
    
    SetCleanup(kDeepCleanup);
    Cleanup();
    if(datahist) delete datahist;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitRegionsFrame::InitFriends(){
  fManager3D = FitManager3D::getInstance();
  sHandler = SessionHandler::getInstance();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitRegionsFrame::FitRegionsSelectAngle(int i){

  int sel=FitRegions_AngleSelect_Combo->GetSelected();
  if(i==-1){   //go back one angle
      if(sel>0){
          FitRegions_AngleSelect_Combo->Select(sel-1);
          return; //this calls this funtion again
      }
  }
  else if(i==-2){  //go forward one angle
      if(sel<fManager3D->GetThetaBins()-1){
          FitRegions_AngleSelect_Combo->Select(sel+1);
          return; //this calls this funtion again
      }
  }
  
  FitRegions_canvas->cd();
  if(datahist) delete datahist;
  datahist = fManager3D->GetData(sel);
  datahist->SetStats(0);
  datahist->Draw();
  
  //Draw fit regions
  UpdateFitRegionLines(false);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitRegionsFrame::SetFitRegionsForAll(){
  for(int i=0; i<fManager3D->GetThetaBins(); i++){
    if(i!=FitRegions_AngleSelect_Combo->GetSelected()) (*(fManager3D->GetFitRegions()))[i] = (*(fManager3D->GetFitRegions()))[FitRegions_AngleSelect_Combo->GetSelected()];
  }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitRegionsFrame::SetFitRegionsAuto(){
  FitRegionsClear(true);
  fManager3D->AutoSetFitRegions();
  UpdateFitRegionLines(false);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitRegionsFrame::FitRegionsClear(bool all){
  if(all){
    for(int i=0; i<fManager3D->GetThetaBins(); i++){
      (*(fManager3D->GetFitRegions()))[i].clear();
    }
  }else (*(fManager3D->GetFitRegions()))[FitRegions_AngleSelect_Combo->GetSelected()].clear();
 
  //Re-Draw fit regions
  UpdateFitRegionLines(false);
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitRegionsFrame::SetFitRegionsEvent(Int_t event, Int_t px, Int_t py, TObject *){
    
  bool change = false;
  
  if (event == kKeyPress) {
      if(py==4114){	// 'left' arrow on the keyboard
	FitRegionsSelectAngle(-1);
      }else if(py==4116){	//'right' arrow on the keyboard
	FitRegionsSelectAngle(-2);
      }
      return;
   }
  
  gPad->GetFrame()->SetBit(TBox::kCannotMove);
  
  //  print event type and current cursor position
//   cout << "event:" << event << " px:" << px << " py:" << py << endl;


  TObject *select = gPad->GetSelected();
    if (!select) return;
    
    //get yrange
    float uymin = datahist->GetMinimum();
    float uymax = datahist->GetMaximum();
    
    if (select->InheritsFrom("TFrame") || select->InheritsFrom("TH1F")) {
        gPad->SetCursor(kCross);
        if (event == 1) {       //click to add border of a fit region = line
                SFR_moving = false;
                int x = gPad->GetEventX();
                Double_t pdx = gPad->PixeltoX(x);
                
                
                //create the line object
                TLine *w1 = new TLine(pdx,uymin,pdx,uymax-0.05*(uymax-uymin));
                w1->SetLineColor(2);
                w1->SetLineStyle(1);
                w1->SetLineWidth(2);
                
                //draw the line object
                FitRegions_canvas->cd();
                w1->Draw("same");
                FitRegions_canvas->Modified();
                FitRegions_canvas->Update();
                
                //add the position to the vector in FitManager3D's array FitRegions_vector_array
                (*(fManager3D->GetFitRegions()))[FitRegions_AngleSelect_Combo->GetSelected()].push_back(pdx);
                // sort the elements of the vector in ascending order
                sort ((*(fManager3D->GetFitRegions()))[FitRegions_AngleSelect_Combo->GetSelected()].begin(), (*(fManager3D->GetFitRegions()))[FitRegions_AngleSelect_Combo->GetSelected()].end());
                
                //flag that there was a change
                change = true;
        }
    }else if(select->InheritsFrom("TLine")){
        if (event ==3){ //right click -> erase a border
                //find position of this element in FitManager3D's array FitRegions_vector_array
                TLine* thisLine = dynamic_cast<TLine*>(select);
                vector<Double_t>::iterator it = find ((*(fManager3D->GetFitRegions()))[FitRegions_AngleSelect_Combo->GetSelected()].begin(), (*(fManager3D->GetFitRegions()))[FitRegions_AngleSelect_Combo->GetSelected()].end(), thisLine->GetX1());
                if(it==(*(fManager3D->GetFitRegions()))[FitRegions_AngleSelect_Combo->GetSelected()].end()){
                  new ShowMessage(gClient->GetRoot(), this, (char*) "Border position not recognized");
                  return;
                }
                
                //erase the elemt with the line position from the vector
                (*(fManager3D->GetFitRegions()))[FitRegions_AngleSelect_Combo->GetSelected()].erase(it);

                //erase the line object from the plot
                select->Delete();
                FitRegions_canvas->Modified();
                FitRegions_canvas->Update();
                
                //flag that there was a change
                change = true;
        }else if (event == 1) {       //left-click on line
                //find out which line is beeing clicked on
                TLine* thisLine = dynamic_cast<TLine*>(select);
		SFR_moved_iter = find ((*(fManager3D->GetFitRegions()))[FitRegions_AngleSelect_Combo->GetSelected()].begin(), (*(fManager3D->GetFitRegions()))[FitRegions_AngleSelect_Combo->GetSelected()].end(), thisLine->GetX1());
	}else if(event ==21){    //moving while clicked
                SFR_moving = true;
        }else if(event == 11 && SFR_moving){    //Line was moved and now mouse button is released
                SFR_moving = false;
		
                //delete entry with old position of the line from the vector BGborders_vector
                (*(fManager3D->GetFitRegions()))[FitRegions_AngleSelect_Combo->GetSelected()].erase(SFR_moved_iter);
                
                TLine* thisLine = dynamic_cast<TLine*>(select);
		
		//keep the Y position of the line
		thisLine->SetY1(uymin);
		thisLine->SetY2(uymax-0.05*(uymax-uymin));
		
                //make an entry with the new position
                (*(fManager3D->GetFitRegions()))[FitRegions_AngleSelect_Combo->GetSelected()].push_back(thisLine->GetX1());
		
                //re-sort the vector in ascending order
                sort ((*(fManager3D->GetFitRegions()))[FitRegions_AngleSelect_Combo->GetSelected()].begin(), (*(fManager3D->GetFitRegions()))[FitRegions_AngleSelect_Combo->GetSelected()].end());
                
                //flag that there was a change
                change = true;
        }
    }
    
    if(change){         // a change was made by this event
        FitRegions_canvas->cd();
          
        //erase "old" horizontal lines  
        TList* li = gPad->GetListOfPrimitives();
        TIter next(li);         
        TObject* aLine;
        
        while ((aLine = next())){
            if(aLine->InheritsFrom("TLine")){
                if((dynamic_cast<TLine*>(aLine))->IsHorizontal()) aLine->Delete();
            }
        }         
        
        //create new horizontal lines
        for(vector<Double_t>::iterator i=(*(fManager3D->GetFitRegions()))[FitRegions_AngleSelect_Combo->GetSelected()].begin(); i<(*(fManager3D->GetFitRegions()))[FitRegions_AngleSelect_Combo->GetSelected()].end()-1; i+=2){
            //cout <<"line from "<< *i << " to "<< *(i+1) << " line # " << int(i-BGborders_vector.begin())/2<< endl;      
            TLine* aLine = new TLine(*i,uymax-0.05*(uymax-uymin),*(i+1),uymax-0.05*(uymax-uymin));
            aLine->SetHorizontal(kTRUE);
            aLine->SetLineColor(2);
            aLine->SetLineStyle(1);
            aLine->SetLineWidth(5);
            aLine->Draw("same");
        }
        
        FitRegions_canvas->Modified();
        FitRegions_canvas->Update();
    }
    
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitRegionsFrame::SliderMoved(){
  datahist->GetXaxis()->SetRange(Hslider->GetMinPosition(), Hslider->GetMaxPosition());
  
  FitRegions_canvas->Modified();
  FitRegions_canvas->Update();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitRegionsFrame::GetSize(){
      X1=datahist->GetXaxis()->GetFirst();
      X2=datahist->GetXaxis()->GetLast();
      if(datahist->GetMinimumStored() == -1111) Y1=0;   //if view is zoomed out, MinimumStored is -1111
      else{
        Y1=datahist->GetMinimum();
        Y2=datahist->GetMaximum();
      }
      Hslider->SetPosition(X1, X2);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void FitRegionsFrame::UpdateFitRegionLines(bool resize){
  
  if(resize) GetSize();
 
  Double_t xMin=fManager3D->GetEMin();
  Double_t xMax=fManager3D->GetEMax();
  
  //re-set the plot zoom
  if(X1){
    datahist->GetXaxis()->SetRange(X1, X2);
    xMin=fManager3D->GetEMin() + X1*fManager3D->GetERes();
    xMax=fManager3D->GetEMin() + X2*fManager3D->GetERes();
  }if(Y1){
          datahist->SetMinimum(Y1);
          datahist->SetMaximum(Y2);
  }
  
  //get yrange
  float uymin = datahist->GetMinimum();
  float uymax = datahist->GetMaximum();
  
  FitRegions_canvas->cd();
  
  //erase "old" lines   
  TList* li = gPad->GetListOfPrimitives();
  TIter next(li);               
  TObject* aLine;
  while ((aLine = next())){
      if(aLine->InheritsFrom("TLine")) aLine->Delete();
  }       
  //create new verical lines
  //vertical lines:
  for(vector<Double_t>::iterator it=(*(fManager3D->GetFitRegions()))[FitRegions_AngleSelect_Combo->GetSelected()].begin(); it<(*(fManager3D->GetFitRegions()))[FitRegions_AngleSelect_Combo->GetSelected()].end(); it++){
      //create the line object
      if(xMin<*it && xMax>*it){ //line visible?
          TLine *w1;
          w1 = new TLine(*it,uymin,*it,uymax-0.05*(uymax-uymin));
          w1->SetLineColor(2);
          w1->SetLineStyle(1);
          w1->SetLineWidth(2);
          w1->Draw("same");
      }
  }  
  //create new horizontal lines
  if((*(fManager3D->GetFitRegions()))[FitRegions_AngleSelect_Combo->GetSelected()].size()>1){
      for(vector<Double_t>::iterator it=(*(fManager3D->GetFitRegions()))[FitRegions_AngleSelect_Combo->GetSelected()].begin(); it<(*(fManager3D->GetFitRegions()))[FitRegions_AngleSelect_Combo->GetSelected()].end()-1; it+=2){
          //cout <<"line from "<< *it << " to "<< *(it+1) <<" at " <<uymax-0.05*(uymax-uymin)<< " line # " << int(it-BGborders_vector.begin())/2<< endl;          

          if(xMin<*(it+1) && xMax>*it){ //line visible?
            TLine* aLine;
            aLine = new TLine(max(xMin,*it),uymax-0.05*(uymax-uymin),min(xMax,*(it+1)),uymax-0.05*(uymax-uymin));
            aLine->SetHorizontal(kTRUE);
            aLine->SetLineColor(2);
            aLine->SetLineStyle(1);
            aLine->SetLineWidth(5);
            aLine->Draw("same");
          }
      }
  }
  FitRegions_canvas->Modified();
  FitRegions_canvas->Update();
  
}
