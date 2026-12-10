/// ****************************************************************
/// ** FILE: GUIplotAngDist.cxx
/// ** provides GUI for plotting angular distribution functions
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#include "GUIplotAngDist.h"
#include "uiscale.h"
#include "shapeCalculator.h"

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

PlotAngDistFrame::PlotAngDistFrame(TGCompositeFrame* cont) : TGVerticalFrame(cont){
      
   InitFriends();
   AngDistGraph=NULL;
   AngDistGraphAll=NULL;
   AngDistGraphFull=NULL;
    
   TGFont *ufont;         // will reflect user font changes
   ufont = gClient->GetFont(UIFont("-*-helvetica-bold-r-*-*-14-*-*-*-*-*-*-*"));
   
   cont->AddFrame(this, new TGLayoutHints(kLHintsExpandX | kLHintsExpandY | kLHintsFillY | kLHintsFillX, 0,0,0,0));
        
   AngDist_chooseShape_hf = new TGHorizontalFrame(this,UIS(235),UIS(26),kHorizontalFrame);
                
                //Angular Distribution for what shape? (lineshape of interest / contaminant with own angular distribution)
                AngDist_chooseShape_combo = new TGComboBox(AngDist_chooseShape_hf, " Lineshape of Interest, unfed fraction");
                        
                char tmp_char[100];
                AngDist_chooseShape_combo->AddEntry(" Lineshape of Interest, unfed fraction", 1);
                AngDist_chooseShape_combo->Resize(UIS(235),UIS(22));
                
		Int_t LOIcount=0;
		for(unsigned int f=0; f<fManager3D->GetLOIFeeders()->size(); f++){
		    if((*(fManager3D->GetLOIFeeders()))[f].HasOwnAngDist){
		      sprintf(tmp_char, "   LOI fed by feeder %i", f+1);
		      AngDist_chooseShape_combo->AddEntry(tmp_char, LOIcount+2);
		      LOIcount++;
		    }
		  
		}
		for(unsigned int f=0; f<fManager3D->GetLOIFeeders()->size(); f++){
		    if((*(fManager3D->GetLOIFeeders()))[f].IsVisible){
		      sprintf(tmp_char, " LOI feeding transition %i", f+1);
		      AngDist_chooseShape_combo->AddEntry(tmp_char, LOIcount+2);
		      LOIcount++;
		    }
		}
		
                int contCount=0;
		int feederCount=0;
                for(vector<ContaminantsStruct>::iterator c=fManager3D->GetContVec()->begin(); c < fManager3D->GetContVec()->end(); c++){
			sprintf(tmp_char, " Cont. %i, unfed fraction", int(c-fManager3D->GetContVec()->begin())+1);
			AngDist_chooseShape_combo->AddEntry(tmp_char, 2+LOIcount + contCount +feederCount);  
			contCount++;
			
			for(unsigned int f=0; f<(*c).FeederVec.size(); f++){
			  if((*c).FeederVec[f].HasOwnAngDist){
			      sprintf(tmp_char, "   Cont. %i fed by feeder %i",int(c-fManager3D->GetContVec()->begin())+1, f+1);
                              AngDist_chooseShape_combo->AddEntry(tmp_char, 1+LOIcount + contCount + feederCount+1);
			      feederCount++;
			  }
			}
			for(unsigned int f=0; f<(*c).FeederVec.size(); f++){
			  if((*c).FeederVec[f].IsVisible){
			      sprintf(tmp_char, " Cont. %i feeding transition %i",int(c-fManager3D->GetContVec()->begin())+1, f+1);
                              AngDist_chooseShape_combo->AddEntry(tmp_char, 1+LOIcount + contCount + feederCount+1);
			      feederCount++;
			  }
			}
			
                }
                AngDist_chooseShape_combo->Select(1);              
                
                
                AngDist_chooseShape_combo->Connect("Selected(Int_t)", "PlotAngDistFrame", this, "UpdateAngDistPlot()");
                AngDist_chooseShape_hf->AddFrame(AngDist_chooseShape_combo, new TGLayoutHints(kLHintsTop|kLHintsCenterX,0,0,UIS(15),0));
		
		
		
                                 
        this->AddFrame(AngDist_chooseShape_hf, new TGLayoutHints(kLHintsFillX | kLHintsExpandX | kLHintsTop,0,0,0,0));
        // the Angular Distribution Formula
        AngDist_formula_label = new TGLabel(this,"W(t) = 1 + F2*P2(cos(t)) + F4*P4(cos(t))",ufont->GetFontStruct());
        AngDist_formula_label->SetTextJustify(36);
        AngDist_formula_label->SetMargins(0,0,0,0);
        AngDist_formula_label->SetWrapLength(-1);
        this->AddFrame(AngDist_formula_label, new TGLayoutHints(kLHintsLeft | kLHintsCenterX | kLHintsTop,UIS(2),UIS(2),UIS(14),UIS(2)));

        // F2, F4
	char buff[100];
        AngDist_F_hf = new TGHorizontalFrame(this,UIS(90),UIS(26),kHorizontalFrame);
		sprintf(buff, "F2=%.2f", fManager3D->GetSCalc()->ShapeInfoLOI->AngDist->A20);
                AngDist_F2_label = new TGLabel(AngDist_F_hf, buff);
                AngDist_F2_label->SetTextJustify(36);
                AngDist_F2_label->SetMargins(0,0,0,0);
                AngDist_F2_label->SetWrapLength(-1);
                AngDist_F_hf->AddFrame(AngDist_F2_label, new TGLayoutHints(kLHintsCenterX | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
                
		sprintf(buff, "F4=%.2f, distribution in the emitter rest frame", fManager3D->GetSCalc()->ShapeInfoLOI->AngDist->A40);
                AngDist_F4_label = new TGLabel(AngDist_F_hf, buff);
                AngDist_F4_label->SetTextJustify(36);
                AngDist_F4_label->SetMargins(0,0,0,0);
                AngDist_F4_label->SetWrapLength(-1);
                AngDist_F_hf->AddFrame(AngDist_F4_label, new TGLayoutHints(kLHintsCenterX | kLHintsCenterY,UIS(8),UIS(2),UIS(2),UIS(2)));
                
        this->AddFrame(AngDist_F_hf, new TGLayoutHints(kLHintsCenterX | kLHintsTop,0,0,UIS(20),0));

        
        //Plot angular distribution
        AngDist_embcanvas = new TRootEmbeddedCanvas("AngDist-Plot",this, UIS(200),UIS(300)); 
        this->AddFrame(AngDist_embcanvas, new TGLayoutHints(kLHintsExpandX|kLHintsFillX|kLHintsExpandY|kLHintsTop,0,0,UIS(8),0));
       
        AngDist_canvas = AngDist_embcanvas->GetCanvas();
        AngDist_canvas->SetBorderMode(0);
        AngDist_canvas->cd();
	
        UpdateAngDistPlot(); 
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

PlotAngDistFrame::~PlotAngDistFrame(){
    if(AngDistGraph) delete AngDistGraph;
    if(AngDistGraphAll) delete AngDistGraphAll;
    SetCleanup(kDeepCleanup);
    Cleanup();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void PlotAngDistFrame::InitFriends(){
    sHandler = SessionHandler::getInstance();
    fManager3D = FitManager3D::getInstance();
    sInfo = sHandler->GetSInfoPointer();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void PlotAngDistFrame::UpdateAngDistPlot(){
  
  //ang dist for what shape?
  int sel=AngDist_chooseShape_combo->GetSelected();
  
  char tmp_char[100];  
  
  Double_t F2=0, F4=0;
  Double_t *thetaActive, *rActive, *thetaAll, *rAll, *thetaFull, *rFull;
  int counter=0;
  Int_t nPoints=180; //divide 360degree into 180 points
  
  thetaActive=new Double_t[fManager3D->GetThetaBins()];
  rActive=new Double_t[fManager3D->GetThetaBins()];
  
  thetaAll=new Double_t[fManager3D->GetThetaBins()];
  rAll=new Double_t[fManager3D->GetThetaBins()];
  
  thetaFull=new Double_t[nPoints];
  rFull=new Double_t[nPoints];
  
  if(sel==1){
      F2=(fManager3D->GetFitParList()).start[3];
      F4=(fManager3D->GetFitParList()).start[4];
      sprintf(tmp_char, "Angular Distribution for Lineshape of Interest, unfed fraction");
  }
  else{   
      Int_t entrycount=1;
      for(unsigned int f=0; f<fManager3D->GetLOIFeeders()->size(); f++){
	  if((*(fManager3D->GetLOIFeeders()))[f].HasOwnAngDist){
	    entrycount++;
	    if(sel==entrycount){
		sprintf(tmp_char, "Angular Distribution for LOI fed by feeder %i", f+1);
		if((*(fManager3D->GetLOIFeeders()))[f].IsLongLived){
		    F2=(*(fManager3D->GetLOIFeeders()))[f].parlist.start[1];
		    F4=(*(fManager3D->GetLOIFeeders()))[f].parlist.start[2];
		}else{
		    F2=(*(fManager3D->GetLOIFeeders()))[f].parlist.start[2];
		    F4=(*(fManager3D->GetLOIFeeders()))[f].parlist.start[3];
		}
		break;
	    }
	  }	
      }
      for(unsigned int f=0; f<fManager3D->GetLOIFeeders()->size(); f++){
	  if((*(fManager3D->GetLOIFeeders()))[f].IsVisible){
	    entrycount++;
	    if(sel==entrycount){
		sprintf(tmp_char, "Angular Distribution for LOI feeding transition %i", f+1);
		F2=(*(fManager3D->GetLOIFeeders()))[f].parlist.start[(*(fManager3D->GetLOIFeeders()))[f].npars-2];
		F4=(*(fManager3D->GetLOIFeeders()))[f].parlist.start[(*(fManager3D->GetLOIFeeders()))[f].npars-1];
		break;
	    }
	  }	
      }

      for(vector<ContaminantsStruct>::iterator c=fManager3D->GetContVec()->begin(); c < fManager3D->GetContVec()->end(); c++){
        entrycount++;
	if(sel==entrycount){
	  sprintf(tmp_char, "Angular Distribution for contaminant %i, unfed fraction", int(c-fManager3D->GetContVec()->begin())+1);
	  if((*c).ShortLived){
	    F2=(*c).parlist.start[3];
	    F4=(*c).parlist.start[4];
	  }else{
	    F2=(*c).parlist.start[2];
	    F4=(*c).parlist.start[3];
	  }
	  break;
	}

	for(unsigned int f=0; f<(*c).FeederVec.size(); f++){
	  if((*c).FeederVec[f].HasOwnAngDist){
	    entrycount++;
	    if(sel==entrycount){
		sprintf(tmp_char, "Angular Distribution for contaminant %i fed by feeder %i", int(c-fManager3D->GetContVec()->begin())+1, f+1);
		if((*c).FeederVec[f].IsLongLived){
		    F2=(*c).FeederVec[f].parlist.start[1];
		    F4=(*c).FeederVec[f].parlist.start[2];
		}else{
		    F2=(*c).FeederVec[f].parlist.start[2];
		    F4=(*c).FeederVec[f].parlist.start[3];
		}
		break;
	    }
	  }
	}
	for(unsigned int f=0; f<(*c).FeederVec.size(); f++){
	  if((*c).FeederVec[f].IsVisible){
	    entrycount++;
	    if(sel==entrycount){
		sprintf(tmp_char, "Angular Distribution for contaminant %i fed by feeder %i", int(c-fManager3D->GetContVec()->begin())+1, f+1);
		F2=(*c).FeederVec[f].parlist.start[(*c).FeederVec[f].npars-2];
		F4=(*c).FeederVec[f].parlist.start[(*c).FeederVec[f].npars-1];
		break;
	    }
	  }
	}
      }
      
  }
  
  //update number in text fields
  char buff[100];
  sprintf(buff, "F2=%.2f", F2);
  AngDist_F2_label->SetText(buff);
  sprintf(buff, "F4=%.2f, distribution in the emitter rest frame", F4);
  AngDist_F4_label->SetText(buff); 

  //update plot
  Double_t cost;
  for (Int_t i=0;i<fManager3D->GetThetaBins();i++) {
	  thetaAll[i] = fManager3D->GetTheta(i) * TMath::DegToRad();
	  cost=cos(thetaAll[i]);
	  rAll[i]=(1+F2*(1.5*pow(cost,2)-0.5) + F4*(35*pow(cost,4) - 30*pow(cost,2) + 3)/8);
	  if(!(fManager3D->IsExcluded(i))){
	    thetaActive[counter] = fManager3D->GetTheta(i) * TMath::DegToRad();
            rActive[counter]=(1+F2*(1.5*pow(cost,2)-0.5) + F4*(35*pow(cost,4) - 30*pow(cost,2) + 3)/8);
	    counter++;
	  }
  }
  
  Double_t rMax=0.;
  for(int i=0; i<nPoints; i++){
      thetaFull[i]=i*360./(nPoints-1) * TMath::DegToRad();
      cost=cos(thetaFull[i]);
      rFull[i]=(1+F2*(1.5*pow(cost,2)-0.5) + F4*(35*pow(cost,4) - 30*pow(cost,2) + 3)/8);
      if(rFull[i]>rMax) rMax=rFull[i];
  }
  
  AngDist_canvas->cd();
  AngDist_canvas->Clear();
  
  if(AngDistGraph) delete AngDistGraph;
  AngDistGraph=NULL;
  if(AngDistGraphAll) delete AngDistGraphAll;
  if(AngDistGraphFull) delete AngDistGraphFull;
  
  if(counter>0) AngDistGraph = new TGraphPolar(counter,thetaActive,rActive);
  AngDistGraphAll = new TGraphPolar(fManager3D->GetThetaBins(),thetaAll,rAll);
  AngDistGraphFull = new TGraphPolar(nPoints,thetaFull,rFull);
  
  AngDistGraphFull->Draw("AC");   
  AngDistGraphFull->SetLineColor(2);
  AngDistGraphFull->SetLineWidth(3);
  
  AngDistGraphAll->Draw("P");   
  AngDistGraphAll->SetMarkerStyle(20); 
  AngDistGraphAll->SetMarkerSize(2.);
  AngDistGraphAll->SetMarkerColor(14);
  
  if(counter>0){
    AngDistGraph->SetMarkerStyle(20);
    AngDistGraph->SetMarkerSize(2.);
    AngDistGraph->SetMarkerColor(1);
    AngDistGraph->Draw("P");
  }
  
  AngDist_canvas->Update();
  
  AngDistGraphFull->GetPolargram()->SetRangePolar(0.,2*TMath::Pi());
  AngDistGraphFull->GetPolargram()->SetRangeRadial(0.,1.1*rMax);  
  AngDistGraphFull->GetPolargram()->SetToDegree();
  AngDistGraphFull->SetTitle(tmp_char);
  
  AngDist_canvas->Modified();
  AngDist_canvas->Update();
  
  delete thetaActive;
  delete rActive;
  delete thetaAll;
  delete rAll;
  delete thetaFull;
  delete rFull;
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....
