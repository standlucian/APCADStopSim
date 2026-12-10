/// ****************************************************************
/// ** FILE: GUIprojectionOptions.cxx
/// ** provides GUI for setting options for ion trace projections
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#include "GUIprojectionOptions.h"
#include "uiscale.h"

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

ProjectOptionsFrame::ProjectOptionsFrame(TGCompositeFrame* cont) : TGVerticalFrame(cont){
    
  InitFriends();
  
  BetaMeasured=mReader->GetProposedBetaMeasured();
  DopplerCorr=mReader->GetProposedExitVelDopplerCorr();
  
  TotalTraces = mReader->GetNumAccpetedTraces();
  
  cont->AddFrame(this, new TGLayoutHints(kLHintsExpandX | kLHintsExpandY | kLHintsFillY | kLHintsFillX, 0,0,0,0));
  
	TGGroupFrame *TrackTimeGFrame = new TGGroupFrame(this,"Ion Tracking after Ions are stopped / escaped from target");
	TrackTimeGFrame->SetLayoutManager(new TGVerticalLayout(TrackTimeGFrame));
	this->AddFrame(TrackTimeGFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsExpandX,UIS(5),UIS(5),UIS(5),0));
	
		TGHorizontalFrame* tMax_hf = new TGHorizontalFrame(TrackTimeGFrame, UIS(220), UIS(20), kFixedSize);
		TrackTimeGFrame->AddFrame(tMax_hf, new TGLayoutHints(kLHintsCenterX | kLHintsExpandX | kLHintsTop , UIS(25),0,UIS(10),0));
			
			TGLabel* tMaxLabel = new TGLabel(tMax_hf, (char*) "Keep tracking for ");
			tMax_hf->AddFrame(tMaxLabel, new TGLayoutHints(kLHintsLeft|kLHintsTop,0,UIS(5),UIS(2),0));
		
			tMaxNumber = new TGNumberEntryField(tMax_hf, -1,mReader->GetProposedExtTime(), TGNumberFormat::kNESReal,TGNumberFormat::kNEANonNegative);
			tMax_hf->AddFrame(tMaxNumber, new TGLayoutHints(kLHintsLeft|kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
			tMaxNumber->Resize(UIS(60), UIS(20));
			tMaxNumber->SetAlignment(kTextLeft);
			
			TGLabel* tMaxLabel2 = new TGLabel(tMax_hf, (char*) "ps");
			tMax_hf->AddFrame(tMaxLabel2, new TGLayoutHints(kLHintsLeft|kLHintsTop,0,0,UIS(2),0));
			
			TGLabel* tResLabel = new TGLabel(tMax_hf, (char*) "Time Resolution");
			tMax_hf->AddFrame(tResLabel, new TGLayoutHints(kLHintsLeft|kLHintsTop,UIS(50),UIS(5),UIS(2),0));
		
			tResNumber = new TGNumberEntryField(tMax_hf, -1,mReader->GetProposedExtTRes(), TGNumberFormat::kNESReal,TGNumberFormat::kNEANonNegative);
			tMax_hf->AddFrame(tResNumber, new TGLayoutHints(kLHintsLeft|kLHintsTop,UIS(12),UIS(2),UIS(2),UIS(2)));
			tResNumber->Resize(UIS(60), UIS(20));
			tResNumber->SetAlignment(kTextLeft);
			
			TGLabel* tResLabel2 = new TGLabel(tMax_hf, (char*) "ps");
			tMax_hf->AddFrame(tResLabel2, new TGLayoutHints(kLHintsLeft|kLHintsTop,0,0,UIS(2),0));
		
	TGGroupFrame *PosResGFrame = new TGGroupFrame(this,"Position Resolution");
	PosResGFrame->SetLayoutManager(new TGVerticalLayout(PosResGFrame));
	this->AddFrame(PosResGFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsExpandX,UIS(5),UIS(5),0,0));
	
		TGHorizontalFrame* PosRes_hf = new TGHorizontalFrame(PosResGFrame, UIS(220), UIS(20), kFixedSize);
		PosResGFrame->AddFrame(PosRes_hf, new TGLayoutHints(kLHintsCenterX | kLHintsExpandX | kLHintsTop , UIS(25),0,0,0));
		
			TGLabel* PosResLabel = new TGLabel(PosRes_hf, (char*) "Gamma-Detector Position Resolution (FWHM) ");
			PosRes_hf->AddFrame(PosResLabel, new TGLayoutHints(kLHintsLeft|kLHintsTop,0,UIS(5),UIS(5),0));
		
			PosResNumber = new TGNumberEntryField(PosRes_hf, -1,mReader->GetProposedPosRes()*2.35, TGNumberFormat::kNESReal,TGNumberFormat::kNEANonNegative);
			PosRes_hf->AddFrame(PosResNumber, new TGLayoutHints(kLHintsLeft|kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
			PosResNumber->Resize(UIS(60), UIS(20));
			PosResNumber->SetAlignment(kTextLeft);
			
			TGLabel* PosResLabel2 = new TGLabel(PosRes_hf, (char*) "mm");
			PosRes_hf->AddFrame(PosResLabel2, new TGLayoutHints(kLHintsLeft|kLHintsTop,UIS(5),0,UIS(5),0));
			
			if(mReader->GetGammaType()!=0){ //not an AGATA-Type detector
			  PosResNumber->SetEnabled(kFALSE);
			  PosResNumber->SetTextColor(gROOT->GetColor(15));
			  PosResLabel->SetTextColor(gROOT->GetColor(15));
			  PosResLabel2->SetTextColor(gROOT->GetColor(15));
			}
			
		VertexKnown_check = new TGCheckButton(PosResGFrame, "Transversal Ion position (x|y) is measured\n(otherwise, Target center is assumed as reaction and gamma vertex)");
		PosResGFrame->AddFrame(VertexKnown_check, new TGLayoutHints(kLHintsLeft | kLHintsBottom,UIS(25),0,UIS(5),0));
		if(mReader->GetProposedVertexKnown()) VertexKnown_check->SetState(kButtonDown, kTRUE);
		else VertexKnown_check->SetState(kButtonUp, kTRUE);
		
	TGGroupFrame *TargetPosGFrame = new TGGroupFrame(this,"Target Position");
	TargetPosGFrame->SetLayoutManager(new TGVerticalLayout(TargetPosGFrame));
	this->AddFrame(TargetPosGFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsExpandX,UIS(5),UIS(5),0,0));
	
	
		TGHorizontalFrame* BeamPos_hf = new TGHorizontalFrame(TargetPosGFrame, UIS(220), UIS(17), kFixedSize);
		TargetPosGFrame->AddFrame(BeamPos_hf, new TGLayoutHints(kLHintsCenterX | kLHintsExpandX | kLHintsTop, UIS(25),0,UIS(3),0));
		
			BeamPosLabel = new TGLabel(BeamPos_hf, (char*)"Transversal target position = beam center (x|y): ");
			BeamPos_hf->AddFrame(BeamPosLabel, new TGLayoutHints(kLHintsLeft|kLHintsTop,0,0,UIS(2),0)); 
			
			BeamPosXNumber = new TGNumberEntryField(BeamPos_hf, -1,mReader->GetProposedBeamXPos(), TGNumberFormat::kNESReal,TGNumberFormat::kNEAAnyNumber);
			BeamPos_hf->AddFrame(BeamPosXNumber, new TGLayoutHints(kLHintsLeft|kLHintsTop,UIS(12),UIS(2),0,UIS(2)));
			BeamPosXNumber->Resize(UIS(50), UIS(20));
			BeamPosXNumber->SetAlignment(kTextLeft);
			
			BeamPosYNumber = new TGNumberEntryField(BeamPos_hf, -1,mReader->GetProposedBeamYPos(), TGNumberFormat::kNESReal,TGNumberFormat::kNEAAnyNumber);
			BeamPos_hf->AddFrame(BeamPosYNumber, new TGLayoutHints(kLHintsLeft|kLHintsTop,UIS(12),UIS(2),0,UIS(2)));
			BeamPosYNumber->Resize(UIS(50), UIS(20));
			BeamPosYNumber->SetAlignment(kTextLeft);
			
			BeamPosLabel2 = new TGLabel(BeamPos_hf, (char*)"mm");
			BeamPos_hf->AddFrame(BeamPosLabel2, new TGLayoutHints(kLHintsLeft|kLHintsTop,UIS(2),0,UIS(2),0)); 
	
		TGHorizontalFrame* TargetLongPos_hf = new TGHorizontalFrame(TargetPosGFrame, UIS(220), UIS(20), kFixedSize);
		TargetPosGFrame->AddFrame(TargetLongPos_hf, new TGLayoutHints(kLHintsCenterX | kLHintsExpandX | kLHintsTop, UIS(25),0,UIS(6),0));
		
			TargetLongPosLabel = new TGLabel(TargetLongPos_hf, (char*)"Longitudinal target position: ");
			TargetLongPos_hf->AddFrame(TargetLongPosLabel, new TGLayoutHints(kLHintsLeft|kLHintsTop,0,0,UIS(2),0)); 
			
			TargetLongPosNumber = new TGNumberEntryField(TargetLongPos_hf, -1,mReader->GetProposedTargetLongPos(), TGNumberFormat::kNESReal,TGNumberFormat::kNEAAnyNumber);
			TargetLongPos_hf->AddFrame(TargetLongPosNumber, new TGLayoutHints(kLHintsLeft|kLHintsTop,UIS(12),UIS(2),0,UIS(2)));
			TargetLongPosNumber->Resize(UIS(50), UIS(20));
			TargetLongPosNumber->SetAlignment(kTextLeft);
			
			TargetLongPosLabel2 = new TGLabel(TargetLongPos_hf, (char*)"mm (0 = centered at origin, (+) = downstream)");
			TargetLongPos_hf->AddFrame(TargetLongPosLabel2, new TGLayoutHints(kLHintsLeft|kLHintsTop,UIS(2),0,UIS(2),0)); 
		    
	TGGroupFrame *DopplerCorrGFrame = new TGGroupFrame(this,"Doppler Correction");
	DopplerCorrGFrame->SetLayoutManager(new TGVerticalLayout(DopplerCorrGFrame));
	this->AddFrame(DopplerCorrGFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsExpandX,UIS(5),UIS(5),0,0));
  
		ExitVelDopplerCorrButton = new TGCheckButton(DopplerCorrGFrame,"Apply Doppler-Correction");
		ExitVelDopplerCorrButton->Connect("Clicked()","ProjectOptionsFrame",this,"ToggleExitVelDopplerCorr()");
		DopplerCorrGFrame->AddFrame(ExitVelDopplerCorrButton, new TGLayoutHints(kLHintsLeft|kLHintsTop,UIS(3),0,UIS(6),0));
		if(DopplerCorr){
		ExitVelDopplerCorrButton->SetState(kButtonDown);
		}
		else{
		ExitVelDopplerCorrButton->SetState(kButtonUp);
		}
		
		TGHorizontalFrame* ExitVel_hf = new TGHorizontalFrame(DopplerCorrGFrame, UIS(220), UIS(45), kFixedSize);
		DopplerCorrGFrame->AddFrame(ExitVel_hf, new TGLayoutHints(kLHintsCenterX | kLHintsExpandX | kLHintsTop, 0,0,UIS(3),0));
		
		  TGVerticalFrame* ExitVelMeasured_vf = new TGVerticalFrame(ExitVel_hf, UIS(300), UIS(45), kFixedSize);
		  ExitVel_hf->AddFrame(ExitVelMeasured_vf, new TGLayoutHints(kLHintsLeft | kLHintsTop, 0,0,0,0));
		  
			BetaMeasuredButton = new TGRadioButton(ExitVelMeasured_vf, "Exit velocity measured behind target");
			BetaMeasuredButton->Connect("Clicked()","ProjectOptionsFrame",this,"ToggleBetaMeasured(=1)");
			ExitVelMeasured_vf->AddFrame(BetaMeasuredButton, new TGLayoutHints(kLHintsLeft|kLHintsTop,UIS(25),0,0,0));
			
			TGHorizontalFrame* ExitVelError_hf = new TGHorizontalFrame(ExitVelMeasured_vf, UIS(220), UIS(20), kFixedSize);
			ExitVelMeasured_vf->AddFrame(ExitVelError_hf, new TGLayoutHints(kLHintsCenterX | kLHintsExpandX | kLHintsTop, UIS(25),0,UIS(6),0));
				  
				  ExitVelErrorLabel = new TGLabel(ExitVelError_hf, (char*)"Uncertainty: ");
				  ExitVelError_hf->AddFrame(ExitVelErrorLabel, new TGLayoutHints(kLHintsLeft|kLHintsTop,0,0,UIS(2),0));
						    
				  ExitVelErrorNumber = new TGNumberEntryField(ExitVelError_hf, -1,mReader->GetProposedExitVelError(), TGNumberFormat::kNESReal,TGNumberFormat::kNEANonNegative);
				  ExitVelError_hf->AddFrame(ExitVelErrorNumber, new TGLayoutHints(kLHintsLeft|kLHintsTop,UIS(12),UIS(2),0,UIS(2)));
				  ExitVelErrorNumber->Resize(UIS(50), UIS(20));
				  ExitVelErrorNumber->SetAlignment(kTextLeft);
				  
				  ExitVelErrorLabel2 = new TGLabel(ExitVelError_hf, (char*) "%   Offset:");
				  ExitVelError_hf->AddFrame(ExitVelErrorLabel2, new TGLayoutHints(kLHintsLeft|kLHintsTop,0,0,UIS(2),0));
						    
				  ExitVelOffsetNumber = new TGNumberEntryField(ExitVelError_hf, -1,mReader->GetProposedExitVelOffset(), TGNumberFormat::kNESReal,TGNumberFormat::kNEAAnyNumber, TGNumberFormat::kNELLimitMinMax, -1., 1.);
				  ExitVelError_hf->AddFrame(ExitVelOffsetNumber, new TGLayoutHints(kLHintsLeft|kLHintsTop,UIS(12),UIS(2),0,UIS(2)));
				  ExitVelOffsetNumber->Resize(UIS(50), UIS(20));
				  ExitVelOffsetNumber->SetAlignment(kTextLeft);
				  
				  ExitVelOffsetLabel = new TGLabel(ExitVelError_hf, (char*) "c");
				  ExitVelError_hf->AddFrame(ExitVelOffsetLabel, new TGLayoutHints(kLHintsLeft|kLHintsTop,0,0,UIS(2),0));
				  
		  TGVerticalFrame* ExitVelFixed_vf = new TGVerticalFrame(ExitVel_hf, UIS(170), UIS(45), kFixedSize);
		  ExitVel_hf->AddFrame(ExitVelFixed_vf, new TGLayoutHints(kLHintsCenterX | kLHintsExpandX | kLHintsTop, 0,0,0,0));
		
			BetaFixedButton = new TGRadioButton(ExitVelFixed_vf, "Exit velocity fixed");
			BetaFixedButton->Connect("Clicked()","ProjectOptionsFrame",this,"ToggleBetaMeasured(=2)");
			ExitVelFixed_vf->AddFrame(BetaFixedButton, new TGLayoutHints(kLHintsLeft|kLHintsTop,UIS(25),0,0,0));
			
			TGHorizontalFrame* ExitVelFixedVal_hf = new TGHorizontalFrame(ExitVelFixed_vf, UIS(170), UIS(20), kFixedSize);
			ExitVelFixed_vf->AddFrame(ExitVelFixedVal_hf, new TGLayoutHints(kLHintsLeft | kLHintsTop, UIS(25),0,UIS(6),0));
				  
				  ExitVelFixedValLabel = new TGLabel(ExitVelFixedVal_hf, (char*) "Value:");
				  ExitVelFixedVal_hf->AddFrame(ExitVelFixedValLabel, new TGLayoutHints(kLHintsLeft|kLHintsTop,0,0,UIS(2),0));
						    
				  ExitVelFixedValNumber = new TGNumberEntryField(ExitVelFixedVal_hf, -1,mReader->GetProposedBetaFixedVal(), TGNumberFormat::kNESReal,TGNumberFormat::kNEANonNegative, TGNumberFormat::kNELLimitMinMax, -1., 1.);
				  ExitVelFixedVal_hf->AddFrame(ExitVelFixedValNumber, new TGLayoutHints(kLHintsLeft|kLHintsTop,UIS(12),UIS(2),0,UIS(2)));
				  ExitVelFixedValNumber->Resize(UIS(50), UIS(20));
				  ExitVelFixedValNumber->SetAlignment(kTextLeft);
				  
				  ExitVelFixedValLabel2 = new TGLabel(ExitVelFixedVal_hf, (char*) "c");
				  ExitVelFixedVal_hf->AddFrame(ExitVelFixedValLabel2, new TGLayoutHints(kLHintsLeft|kLHintsTop,0,0,UIS(2),0));
		
		TGHorizontalFrame* DeExcPositionOffset_hf = new TGHorizontalFrame(DopplerCorrGFrame, UIS(220), UIS(20), kFixedSize);
		DopplerCorrGFrame->AddFrame(DeExcPositionOffset_hf, new TGLayoutHints(kLHintsCenterX | kLHintsExpandX | kLHintsTop, UIS(25),0,UIS(6),0));
			
			DeExcPositionOffsetLabel = new TGLabel(DeExcPositionOffset_hf, (char*)"De-excitation position offset: ");
			DeExcPositionOffset_hf->AddFrame(DeExcPositionOffsetLabel, new TGLayoutHints(kLHintsLeft|kLHintsTop,0,0,UIS(2),0));
					 
			DeExcPositionOffsetNumber = new TGNumberEntryField(DeExcPositionOffset_hf, -1,mReader->GetProposedDeExcPositionOffset(), TGNumberFormat::kNESReal,TGNumberFormat::kNEANonNegative);
			DeExcPositionOffset_hf->AddFrame(DeExcPositionOffsetNumber, new TGLayoutHints(kLHintsLeft|kLHintsTop,UIS(12),UIS(2),0,UIS(2)));
			DeExcPositionOffsetNumber->Resize(UIS(50), UIS(20));
			DeExcPositionOffsetNumber->SetAlignment(kTextLeft);
			
			DeExcPositionOffsetLabel2 = new TGLabel(DeExcPositionOffset_hf, (char*) "mm downstream (0 = center of target)");
			DeExcPositionOffset_hf->AddFrame(DeExcPositionOffsetLabel2, new TGLayoutHints(kLHintsLeft|kLHintsTop,0,0,UIS(2),0));
		
		IonVectorMeasuredButton = new TGCheckButton(DopplerCorrGFrame,"Ion exit direction measured (otherwise, assume beam-axis as direction)");
		DopplerCorrGFrame->AddFrame(IonVectorMeasuredButton, new TGLayoutHints(kLHintsLeft|kLHintsTop,UIS(25),0,UIS(3),0));
		if(mReader->GetProposedIonDirMeasured()){
		IonVectorMeasuredButton->SetState(kButtonDown);
		}
		else{
		IonVectorMeasuredButton->SetState(kButtonUp);
		}
			if(DopplerCorr){
			  
			  BetaMeasuredButton->SetEnabled(kTRUE);
			  BetaFixedButton->SetEnabled(kTRUE);
			  
			  DeExcPositionOffsetNumber->SetEnabled(kTRUE);
			  DeExcPositionOffsetLabel->SetTextColor(gROOT->GetColor(1));
			  DeExcPositionOffsetLabel2->SetTextColor(gROOT->GetColor(1));
			  
			  if(BetaMeasured){
			    BetaMeasuredButton->SetState(kButtonDown);
			    BetaFixedButton->SetState(kButtonUp);
				  
			    ExitVelFixedValNumber->SetEnabled(kFALSE);
			    ExitVelFixedValNumber->SetTextColor(gROOT->GetColor(15));
			    ExitVelFixedValLabel->SetTextColor(gROOT->GetColor(15));
			    ExitVelFixedValLabel2->SetTextColor(gROOT->GetColor(15));
			    
			    ExitVelErrorNumber->SetEnabled(kTRUE);
			    ExitVelErrorNumber->SetTextColor(gROOT->GetColor(1));
			    ExitVelErrorLabel->SetTextColor(gROOT->GetColor(1));
			    ExitVelErrorLabel2->SetTextColor(gROOT->GetColor(1));
			    
			    ExitVelOffsetNumber->SetEnabled(kTRUE);
			    ExitVelOffsetNumber->SetTextColor(gROOT->GetColor(1));
			    ExitVelOffsetLabel->SetTextColor(gROOT->GetColor(1));
			  }else{
			    BetaMeasuredButton->SetState(kButtonUp);
			    BetaFixedButton->SetState(kButtonDown);
						
			    
			    ExitVelFixedValNumber->SetEnabled(kTRUE);
			    ExitVelFixedValNumber->SetTextColor(gROOT->GetColor(1));
			    ExitVelFixedValLabel->SetTextColor(gROOT->GetColor(1));
			    ExitVelFixedValLabel2->SetTextColor(gROOT->GetColor(1));
			    
			    ExitVelErrorNumber->SetEnabled(kFALSE);
			    ExitVelErrorNumber->SetTextColor(gROOT->GetColor(15));
			    ExitVelErrorLabel->SetTextColor(gROOT->GetColor(15));
			    ExitVelErrorLabel2->SetTextColor(gROOT->GetColor(15));
			    
			    ExitVelOffsetNumber->SetEnabled(kFALSE);
			    ExitVelOffsetNumber->SetTextColor(gROOT->GetColor(15));
			    ExitVelOffsetLabel->SetTextColor(gROOT->GetColor(15));
			  }
			  
			  IonVectorMeasuredButton->SetEnabled(kTRUE);
			}
			else{
			  ExitVelErrorNumber->SetEnabled(kFALSE);
			  ExitVelErrorNumber->SetTextColor(gROOT->GetColor(15));
			  ExitVelErrorLabel->SetTextColor(gROOT->GetColor(15));
			  ExitVelErrorLabel2->SetTextColor(gROOT->GetColor(15));
			  
			  BetaMeasuredButton->SetEnabled(kFALSE);
			  BetaFixedButton->SetEnabled(kFALSE);
			  
			  ExitVelOffsetNumber->SetEnabled(kFALSE);
			  ExitVelOffsetNumber->SetTextColor(gROOT->GetColor(15));
			  ExitVelOffsetLabel->SetTextColor(gROOT->GetColor(15));
			  
			  ExitVelFixedValNumber->SetEnabled(kFALSE);
			  ExitVelFixedValNumber->SetTextColor(gROOT->GetColor(15));
			  ExitVelFixedValLabel->SetTextColor(gROOT->GetColor(15));
			  ExitVelFixedValLabel2->SetTextColor(gROOT->GetColor(15));
			  
			  DeExcPositionOffsetNumber->SetEnabled(kFALSE);
			  DeExcPositionOffsetNumber->SetTextColor(gROOT->GetColor(15));
			  DeExcPositionOffsetLabel->SetTextColor(gROOT->GetColor(15));
			  DeExcPositionOffsetLabel2->SetTextColor(gROOT->GetColor(15));
			  
			  IonVectorMeasuredButton->SetEnabled(kFALSE);
			}
		
	TGGroupFrame *NumThreadsGFrame = new TGGroupFrame(this,"Multi-Threading");
	NumThreadsGFrame->SetLayoutManager(new TGVerticalLayout(NumThreadsGFrame));
	this->AddFrame(NumThreadsGFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsExpandX,UIS(5),UIS(5),0,0));
	
		TGHorizontalFrame* NumThreads_hf = new TGHorizontalFrame(NumThreadsGFrame, UIS(220), UIS(20), kFixedSize);
		NumThreadsGFrame->AddFrame(NumThreads_hf, new TGLayoutHints(kLHintsCenterX | kLHintsExpandX | kLHintsTop, UIS(25),0,UIS(4),0));
		
			TGLabel* NumThreadsGFrameLabel1 = new TGLabel(NumThreads_hf, (char*)"Number of threads for projection: ");
			NumThreads_hf->AddFrame(NumThreadsGFrameLabel1, new TGLayoutHints(kLHintsLeft|kLHintsTop,0,0,UIS(2),0)); 
			
			NumThreads_combo = new TGComboBox(NumThreads_hf, -1,kHorizontalFrame | kSunkenFrame | kDoubleBorder | kOwnBackground);
			NumThreads_hf->AddFrame(NumThreads_combo, new TGLayoutHints(kLHintsLeft|kLHintsCenterY,0,0,0,0));
			
			char tmp[512];
			
			for (int i = 1; i<=mReader->getNumCores(); i++) {
			     sprintf(tmp, "%i", i);
			     NumThreads_combo->AddEntry(tmp, i);
			}
			NumThreads_combo->Resize(UIS(45), UIS(22));			
			NumThreads_combo->Select(mReader->GetNprojThreads());			
			NumThreads_combo->Connect("Selected(Int_t)", "ProjectOptionsFrame",this,"ApplyNumThreads(Int_t)");
			
		TGHorizontalFrame* NumThreads_hf2 = new TGHorizontalFrame(NumThreadsGFrame, UIS(220), UIS(20), kFixedSize);
		NumThreadsGFrame->AddFrame(NumThreads_hf2, new TGLayoutHints(kLHintsCenterX | kLHintsExpandX | kLHintsTop, UIS(25),0,UIS(4),0));
			
			
			float neededRAM=sizeof(stopmatentry)*mReader->GetNprojThreads()*mReader->GetProposedNProjections()*(mReader->GetTimesBins()+mReader->GetExtTimesBins())*mReader->GetShiftBins()*(FitManager3D::getInstance()->GetThetaBins()); //projections
			neededRAM += sizeof(float)*2*mReader->GetNprojThreads()*(mReader->GetTimesBins()+mReader->GetExtTimesBins())*(FitManager3D::getInstance()->GetThetaBins()); //polynome histograms
			neededRAM/=(1024.*1024); //byte to MB
			
			sprintf(tmp, "Projecting with %i threads will need %.1f MB of RAM", mReader->GetNprojThreads(), neededRAM);
			
			NumThreadsGFrameLabel2 = new TGLabel(NumThreads_hf2, tmp);
			NumThreads_hf2->AddFrame(NumThreadsGFrameLabel2, new TGLayoutHints(kLHintsLeft|kLHintsTop,0,0,0,0)); 
  
	TGGroupFrame *PGphiGFrame = new TGGroupFrame(this,"Sampling of particle-gamma azimuth-angle correlation");
	PGphiGFrame->SetLayoutManager(new TGVerticalLayout(PGphiGFrame));
	this->AddFrame(PGphiGFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsExpandX,UIS(5),UIS(5),0,UIS(5)));
	
		TGHorizontalFrame* PGphi_hf = new TGHorizontalFrame(PGphiGFrame, UIS(220), UIS(20), kFixedSize);
		PGphiGFrame->AddFrame(PGphi_hf, new TGLayoutHints(kLHintsCenterX | kLHintsExpandX | kLHintsTop, UIS(25),0,UIS(4),0));
		
			TGLabel* PGphiLabel1 = new TGLabel(PGphi_hf, (char*)"Maximum multipole order for sampling: ");
			PGphi_hf->AddFrame(PGphiLabel1, new TGLayoutHints(kLHintsLeft|kLHintsTop,0,0,UIS(2),0)); 
			
			PGphi_combo = new TGComboBox(PGphi_hf, -1,kHorizontalFrame | kSunkenFrame | kDoubleBorder | kOwnBackground);
			PGphi_hf->AddFrame(PGphi_combo, new TGLayoutHints(kLHintsLeft|kLHintsCenterY,0,0,0,0));
			
			if(fManager3D->GetPGphiOrder() == 0) PGphi_combo->AddEntry("No sampling", 1);//means only k=0 -> one projection
			if(fManager3D->GetPGphiOrder() <= 1) PGphi_combo->AddEntry("up to l=1", 3); //means up to k=2 -> three projections
			PGphi_combo->AddEntry("up to l=2", 7); //means up to k=4 -> seven projections		
			PGphi_combo->Connect("Selected(Int_t)", "ProjectOptionsFrame",this,"ApplyPGphi(Int_t)");
			
			PGphi_combo->Resize(UIS(95), UIS(22));
			PGphi_combo->Select(mReader->GetProposedNProjections());
  
	TGGroupFrame *NumTracesGFrame = new TGGroupFrame(this,"Number of ion traces used");
	NumTracesGFrame->SetLayoutManager(new TGVerticalLayout(NumTracesGFrame));
	this->AddFrame(NumTracesGFrame, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsExpandX,UIS(5),UIS(5),0,UIS(5)));
	
		TGHorizontalFrame* NumTraces_hf = new TGHorizontalFrame(NumTracesGFrame, UIS(220), UIS(20), kFixedSize);
		NumTracesGFrame->AddFrame(NumTraces_hf, new TGLayoutHints(kLHintsCenterX | kLHintsExpandX | kLHintsTop, UIS(20),0,UIS(4),0));
		
			//slider
			NumTracesSlider = new TGHSlider(NumTraces_hf, 400, kScaleNo);
			    NumTracesSlider->Connect("PositionChanged(Int_t)", "ProjectOptionsFrame", this, "NumTracesSliderMoved(Int_t)");
			    NumTracesSlider->SetRange(0,max(1,TotalTraces));
			    NumTracesSlider->SetPosition(mReader->GetNumTracesUsed());
			    
			NumTraces_hf->AddFrame(NumTracesSlider, new TGLayoutHints(kLHintsLeft|kLHintsCenterY,0,0,UIS(2),0));
			
			//text field
			char buff[256];
			sprintf(buff, "%i / %i", mReader->GetNumTracesUsed(), TotalTraces);
			NumTracesLabel = new TGLabel(NumTraces_hf, buff);
			NumTraces_hf->AddFrame(NumTracesLabel, new TGLayoutHints(kLHintsLeft|kLHintsCenterY,0,0,UIS(2),0)); 
			
	TGTextButton* apply_button = new TGTextButton(this, "Apply");
	AddFrame(apply_button, new TGLayoutHints(kLHintsLeft|kLHintsExpandX|kLHintsFillX|kLHintsBottom,UIS(3),UIS(3),UIS(3),UIS(3)));
	apply_button->Connect("Clicked()","ProjectOptionsFrame",this,"Apply()");
	apply_button->Resize(UIS(75), UIS(20));
	
	
	
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

ProjectOptionsFrame::~ProjectOptionsFrame(){
    SetCleanup(kDeepCleanup);
    Cleanup();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void ProjectOptionsFrame::InitFriends(){
  mReader=MatrixReader::getInstance();
  sHandler = SessionHandler::getInstance();
  fManager3D = FitManager3D::getInstance();
  
  //pointer to SessionHandler's SessionInfo
  sInfo = sHandler->GetSInfoPointer();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void ProjectOptionsFrame::ApplyNumThreads(Int_t nT){
  char tmp[512];
  
  mReader->SetNprojThreads(nT);
  
  float neededRAM=sizeof(stopmatentry)*mReader->GetNprojThreads()*mReader->GetProposedNProjections()*(mReader->GetTimesBins()+mReader->GetExtTimesBins())*mReader->GetShiftBins()*(FitManager3D::getInstance()->GetThetaBins()); //projections
  neededRAM += sizeof(float)*2*mReader->GetNprojThreads()*(mReader->GetTimesBins()+mReader->GetExtTimesBins())*(FitManager3D::getInstance()->GetThetaBins()); //polynome histograms
  neededRAM/=(1024.*1024); //byte to MB
  
  sprintf(tmp, "Projecting with %i threads will need %.1f MB of RAM", nT, neededRAM);  
  NumThreadsGFrameLabel2->SetText(tmp);
  NumThreadsGFrameLabel2->Resize();
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void ProjectOptionsFrame::ApplyPGphi(Int_t nP){
  char tmp[512];
  
  mReader->ProposeNProjections(nP);
  
  float neededRAM=sizeof(stopmatentry)*mReader->GetNprojThreads()*mReader->GetProposedNProjections()*(mReader->GetTimesBins()+mReader->GetExtTimesBins())*mReader->GetShiftBins()*(FitManager3D::getInstance()->GetThetaBins()); //projections
  neededRAM += sizeof(float)*2*mReader->GetNprojThreads()*(mReader->GetTimesBins()+mReader->GetExtTimesBins())*(FitManager3D::getInstance()->GetThetaBins()); //polynome histograms
  neededRAM/=(1024.*1024); //byte to MB
  
  sprintf(tmp, "Projecting with %i threads will need %.1f MB of RAM", mReader->GetNprojThreads(), neededRAM);
  
  NumThreadsGFrameLabel2->SetText(tmp);
  NumThreadsGFrameLabel2->Resize();
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void ProjectOptionsFrame::ToggleExitVelDopplerCorr(){
  if(ExitVelDopplerCorrButton->IsDown() && !DopplerCorr){
	
      BetaMeasuredButton->SetEnabled(kTRUE);
      BetaFixedButton->SetEnabled(kTRUE);
      
      if(BetaMeasured){
	  ExitVelOffsetNumber->SetEnabled(kTRUE);
	  ExitVelOffsetNumber->SetTextColor(gROOT->GetColor(1));
	  ExitVelOffsetLabel->SetTextColor(gROOT->GetColor(1));
	  
	  ExitVelErrorNumber->SetEnabled(kTRUE);
	  ExitVelErrorNumber->SetTextColor(gROOT->GetColor(1));
	  ExitVelErrorLabel->SetTextColor(gROOT->GetColor(1));
	  ExitVelErrorLabel2->SetTextColor(gROOT->GetColor(1));
	  	  
	  BetaMeasuredButton->SetState(kButtonDown);
	  BetaFixedButton->SetState(kButtonUp);
      }else{
	  ExitVelFixedValNumber->SetEnabled(kTRUE);
	  ExitVelFixedValNumber->SetTextColor(gROOT->GetColor(1));
	  ExitVelFixedValLabel->SetTextColor(gROOT->GetColor(1));
	  ExitVelFixedValLabel2->SetTextColor(gROOT->GetColor(1));
	  	  
	  BetaMeasuredButton->SetState(kButtonUp);
	  BetaFixedButton->SetState(kButtonDown);
      }
      
      DeExcPositionOffsetNumber->SetEnabled(kTRUE);
      IonVectorMeasuredButton->SetEnabled(kTRUE);
      DeExcPositionOffsetNumber->SetTextColor(gROOT->GetColor(1));
      DeExcPositionOffsetLabel->SetTextColor(gROOT->GetColor(1));
      DeExcPositionOffsetLabel2->SetTextColor(gROOT->GetColor(1));
      
      DopplerCorr=true;
  }else if(!(ExitVelDopplerCorrButton->IsDown()) && DopplerCorr){
      
      ExitVelErrorNumber->SetEnabled(kFALSE);
      ExitVelErrorNumber->SetTextColor(gROOT->GetColor(15));
      ExitVelErrorLabel->SetTextColor(gROOT->GetColor(15));
      ExitVelErrorLabel2->SetTextColor(gROOT->GetColor(15));
	
      BetaMeasuredButton->SetEnabled(kFALSE);
      BetaFixedButton->SetEnabled(kFALSE);
    
      ExitVelOffsetNumber->SetEnabled(kFALSE);
      ExitVelOffsetNumber->SetTextColor(gROOT->GetColor(15));
      ExitVelOffsetLabel->SetTextColor(gROOT->GetColor(15));
			  
      ExitVelFixedValNumber->SetEnabled(kFALSE);
      ExitVelFixedValNumber->SetTextColor(gROOT->GetColor(15));
      ExitVelFixedValLabel->SetTextColor(gROOT->GetColor(15));
      ExitVelFixedValLabel2->SetTextColor(gROOT->GetColor(15));
      
      DeExcPositionOffsetNumber->SetEnabled(kFALSE);
      IonVectorMeasuredButton->SetEnabled(kFALSE);
      DeExcPositionOffsetNumber->SetTextColor(gROOT->GetColor(15));
      DeExcPositionOffsetLabel->SetTextColor(gROOT->GetColor(15));
      DeExcPositionOffsetLabel2->SetTextColor(gROOT->GetColor(15));
      
      DopplerCorr=false;
  }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void ProjectOptionsFrame::ToggleBetaMeasured(Int_t ind){
  if(ind==2 && BetaMeasured){
    BetaMeasuredButton->SetState(kButtonUp);
    BetaFixedButton->SetState(kButtonDown);
    
    ExitVelFixedValNumber->SetEnabled(kTRUE);
    ExitVelFixedValNumber->SetTextColor(gROOT->GetColor(1));
    ExitVelFixedValLabel->SetTextColor(gROOT->GetColor(1));
    ExitVelFixedValLabel2->SetTextColor(gROOT->GetColor(1));
    
    ExitVelErrorNumber->SetEnabled(kFALSE);
    ExitVelErrorNumber->SetTextColor(gROOT->GetColor(15));
    ExitVelErrorLabel->SetTextColor(gROOT->GetColor(15));
    ExitVelErrorLabel2->SetTextColor(gROOT->GetColor(15));
    
    ExitVelOffsetNumber->SetEnabled(kFALSE);
    ExitVelOffsetNumber->SetTextColor(gROOT->GetColor(15));
    ExitVelOffsetLabel->SetTextColor(gROOT->GetColor(15));
    
    BetaMeasured=false;
  }else if(ind==1 && !BetaMeasured){
    BetaMeasuredButton->SetState(kButtonDown);
    BetaFixedButton->SetState(kButtonUp);
			  
    ExitVelFixedValNumber->SetEnabled(kFALSE);
    ExitVelFixedValNumber->SetTextColor(gROOT->GetColor(15));
    ExitVelFixedValLabel->SetTextColor(gROOT->GetColor(15));
    ExitVelFixedValLabel2->SetTextColor(gROOT->GetColor(15));
    
    ExitVelErrorNumber->SetEnabled(kTRUE);
    ExitVelErrorNumber->SetTextColor(gROOT->GetColor(1));
    ExitVelErrorLabel->SetTextColor(gROOT->GetColor(1));
    ExitVelErrorLabel2->SetTextColor(gROOT->GetColor(1));
    
    ExitVelOffsetNumber->SetEnabled(kTRUE);
    ExitVelOffsetNumber->SetTextColor(gROOT->GetColor(1));
    ExitVelOffsetLabel->SetTextColor(gROOT->GetColor(1));
    
    BetaMeasured=true;
  }  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void ProjectOptionsFrame::NumTracesSliderMoved(Int_t np){
  
  char buff[256];
  sprintf(buff, "%i / %i", np, TotalTraces);
  
  NumTracesLabel->SetText(buff);
  NumTracesLabel->Resize();  
  
  mReader->SetNumTracesUsed(np);
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void ProjectOptionsFrame::Apply(){
  
  //tracking time
  Double_t TrackTime = tMaxNumber->GetNumber();
  Double_t TrackRes = tResNumber->GetNumber();
  if((TrackTime != mReader->GetProposedExtTime()) || (TrackRes != mReader->GetProposedExtTRes())){ //something chaning?
      mReader->ProposeExtTime(TrackTime);
      mReader->ProposeExtTRes(TrackRes);  
      mReader->SetNeedNewProjections();
  }

  //Doppler-correction
  mReader->ProposeExitVelDopplerCorr(DopplerCorr);
  mReader->ProposeBetaMeasured(BetaMeasured);

  //exit vel, error & offset
  if(BetaMeasured){
    mReader->ProposeExitVelError(ExitVelErrorNumber->GetNumber());
    mReader->ProposeExitVelOffset(ExitVelOffsetNumber->GetNumber());
  }else{
    mReader->ProposeBetaFixedVal(ExitVelFixedValNumber->GetNumber());
  }
  
  //decay position offset
  mReader->ProposeDeExcPositionOffset(DeExcPositionOffsetNumber->GetNumber());
  
  //ion exit direction measured
  mReader->ProposeIonDirMeasured(IonVectorMeasuredButton->IsDown());
  
  //target position
  mReader->ProposeTargetLongPos(TargetLongPosNumber->GetNumber());
  mReader->ProposeBeamPos(BeamPosXNumber->GetNumber(), BeamPosYNumber->GetNumber());
  
  //detector position resolution
  mReader->ProposePosRes(PosResNumber->GetNumber()/2.35);
  
  //Vertex known
  mReader->ProposeVertexKnown(VertexKnown_check->IsDown());
  
  mReader->SetNeedNewProjections();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....
