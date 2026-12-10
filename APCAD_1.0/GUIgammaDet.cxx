/// ****************************************************************
/// ** FILE: GUIgammaDet.cxx
/// ** provides GUI for defining gamma-ray detectors
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#include "GUIgammaDet.h"
#include "uiscale.h"

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

GammaDetFrame::GammaDetFrame(TGCompositeFrame* cont) : TGVerticalFrame(cont){
    
  InitFriends();
  
  container=cont;
  GammaSolid_val1_label = NULL;
  GammaSolid_val2_label = NULL;
  GammaSolid_val3_label = NULL;
  GammaSolid_val1_number = NULL;
  GammaSolid_val2_number = NULL;
  GammaSolid_val3_number = NULL;
  GammaSolidHist = NULL;
   
  PI=4*atan2(1,1)/180; //to transform from degree to rad
   
  cont->AddFrame(this, new TGLayoutHints(kLHintsExpandX | kLHintsExpandY | kLHintsFillY | kLHintsFillX, 0,0,0,0));

       //Choose Detector Shape/Type
       GammaSolid_chooseType_hf = new TGHorizontalFrame(this,UIS(100),UIS(26),kHorizontalFrame);
       AddFrame(GammaSolid_chooseType_hf, new TGLayoutHints(kLHintsFillX | kLHintsExpandX | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
       
	      GammaSolid_CheckBox_vf = new TGVerticalFrame(GammaSolid_chooseType_hf,UIS(110),UIS(26),kVerticalFrame);
              GammaSolid_chooseType_hf->AddFrame(GammaSolid_CheckBox_vf, new TGLayoutHints(kLHintsCenterX | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
       
       
		      GammaSolid_chooseType_Bgroup = new TGVButtonGroup(GammaSolid_CheckBox_vf);
		      GammaSolid_CheckBox_vf->AddFrame(GammaSolid_chooseType_Bgroup, new TGLayoutHints(kLHintsLeft| kLHintsCenterY | kLHintsExpandY, 0,0,0,0));
			  
			    GammaSolid_chooseType_radio_fullGe = new TGRadioButton(GammaSolid_chooseType_Bgroup, "Full Germanium Array (AGATA, GRETA)", 1);
			    GammaSolid_chooseType_radio_fullGe->Associate(GammaSolid_chooseType_Bgroup);
			    
			    GammaSolid_chooseType_radio_cylinder = new TGRadioButton(GammaSolid_chooseType_Bgroup, "Cylindrical Detectors", 2);
			    GammaSolid_chooseType_radio_cylinder->Associate(GammaSolid_chooseType_Bgroup);
						
			    if(mReader->GetGammaType()==0){
			      GammaSolid_chooseType_radio_fullGe->SetState(kButtonDown);      
			    }else if(mReader->GetGammaType()==1){
			      GammaSolid_chooseType_radio_cylinder->SetState(kButtonDown);      
			    }
			    
		      //weight ang dist by gamma det solid angle?
		      AngDist_useGammaSolid_check = new TGCheckButton(GammaSolid_CheckBox_vf, "Weight ang. dist. by detector solid angles");
		      GammaSolid_CheckBox_vf->AddFrame(AngDist_useGammaSolid_check, new TGLayoutHints(kLHintsLeft | kLHintsBottom,UIS(15),0,UIS(10),0));
		      
		      if((*sInfo).UseSolidAngleForDist) AngDist_useGammaSolid_check->SetState(kButtonDown, kTRUE);      
		      else AngDist_useGammaSolid_check->SetState(kButtonUp, kTRUE);
		      
		      AngDist_useGammaSolid_check->Connect("Clicked()","GammaDetFrame",this,"WeightAngDist()");
                      
              GammaSolid_chooseType_button_vf = new TGVerticalFrame(GammaSolid_chooseType_hf,UIS(120),UIS(26),kVerticalFrame | kFixedWidth);
              GammaSolid_chooseType_hf->AddFrame(GammaSolid_chooseType_button_vf, new TGLayoutHints(kLHintsCenterX | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
              
                     GammaSolid_apply_button = new TGTextButton(GammaSolid_chooseType_button_vf,"Apply");
                     GammaSolid_apply_button->Resize(UIS(95),UIS(22));
                     GammaSolid_apply_button->Connect("Clicked()","GammaDetFrame",this,"ChooseGammaType(=1)");
                     GammaSolid_chooseType_button_vf->AddFrame(GammaSolid_apply_button, new TGLayoutHints(kLHintsFillX | kLHintsExpandX | kLHintsCenterY,UIS(8),UIS(8),UIS(2),0));
                     
                     GammaSolid_reset_button = new TGTextButton(GammaSolid_chooseType_button_vf,"Reset");
                     GammaSolid_reset_button->Resize(UIS(95),UIS(22));
                     GammaSolid_reset_button->Connect("Clicked()","GammaDetFrame",this,"ChooseGammaType(=0)");
                     GammaSolid_chooseType_button_vf->AddFrame(GammaSolid_reset_button, new TGLayoutHints(kLHintsFillX | kLHintsExpandX | kLHintsCenterY,UIS(8),UIS(8),UIS(2),0));
		     
	     GammaSolid_GridSpace_vf = new TGVerticalFrame(GammaSolid_chooseType_hf,UIS(160),UIS(26),kVerticalFrame | kFixedWidth);
             GammaSolid_chooseType_hf->AddFrame(GammaSolid_GridSpace_vf, new TGLayoutHints(kLHintsCenterX | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
		  
		GammaSolid_GridSpace_hf = new TGHorizontalFrame(GammaSolid_GridSpace_vf,UIS(160),UIS(26),kHorizontalFrame);
		GammaSolid_GridSpace_vf->AddFrame(GammaSolid_GridSpace_hf, new TGLayoutHints(kLHintsLeft | kLHintsCenterX | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
		  
			  GammaSolid_GridSpace_label = new TGLabel(GammaSolid_GridSpace_hf,"Grid spacing\nin x and y [mm]");
			  if(mReader->GetGammaType()==0) GammaSolid_GridSpace_label->SetText("Grid spacing\nin phi [deg]");
			  GammaSolid_GridSpace_hf->AddFrame(GammaSolid_GridSpace_label, new TGLayoutHints(kLHintsLeft | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
			  
			  GammaSolid_GridSpace_number = new TGNumberEntry(GammaSolid_GridSpace_hf, mReader->GetGammaGridSpacing(), 4, -1, TGNumberFormat::kNESReal, TGNumberFormat::kNEAPositive);
			  GammaSolid_GridSpace_hf->AddFrame(GammaSolid_GridSpace_number, new TGLayoutHints(kLHintsRight | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
		
		GammaSolid_GridSpace_button = new TGTextButton(GammaSolid_GridSpace_vf,"Set Grid Spacing");
                GammaSolid_GridSpace_button->Resize(UIS(160),UIS(22));
                GammaSolid_GridSpace_button->Connect("Clicked()","GammaDetFrame",this,"SetGridSpacing()");
                GammaSolid_GridSpace_vf->AddFrame(GammaSolid_GridSpace_button, new TGLayoutHints(kLHintsFillX | kLHintsExpandX | kLHintsCenterY,UIS(8),UIS(8),UIS(2),0));
			  
      GammaSolid_gf = new TGGroupFrame(this,"Gamma Detector Description", kVerticalFrame);
      AddFrame(GammaSolid_gf, new TGLayoutHints(kLHintsCenterX |kLHintsExpandX | kLHintsTop,UIS(10),UIS(10),UIS(5),UIS(2)));
      
//            // horizontal frame
//            GammaSolid_hf1 = new TGHorizontalFrame(GammaSolid_gf,UIS(200),UIS(64),kHorizontalFrame);  
//            GammaSolid_gf->AddFrame(GammaSolid_hf1, new TGLayoutHints(kLHintsFillX | kLHintsExpandX | kLHintsTop,UIS(5),0,0,0));
//            
//            GammaSolid_vf1 = new TGVerticalFrame(GammaSolid_hf1,UIS(100),UIS(60),kVerticalFrame);
//            GammaSolid_hf1->AddFrame(GammaSolid_vf1, new TGLayoutHints(kLHintsFillX |kLHintsExpandX | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
    
               // FRAME WITH LABELS AND NUMBER ENTRY FIELDS - TO BE FILLED IN THE CHOOSEGAMMATYPE() FUNCTION
               GammaSolid_set_hf = new TGHorizontalFrame(GammaSolid_gf,UIS(200),UIS(26),kHorizontalFrame);
               GammaSolid_gf->AddFrame(GammaSolid_set_hf, new TGLayoutHints(kLHintsCenterX | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
               GammaSolid_set_hf->SetCleanup(kDeepCleanup);
               
               GammaSolid_hf4 = new TGHorizontalFrame(GammaSolid_gf,UIS(200),UIS(26),kHorizontalFrame);
               GammaSolid_gf->AddFrame(GammaSolid_hf4, new TGLayoutHints(kLHintsExpandX | kLHintsFillX | kLHintsTop,0,UIS(2),UIS(2),UIS(2)));
                       
                       // select theta
                       GammaSolid_hf2 = new TGHorizontalFrame(GammaSolid_hf4,UIS(100),UIS(26),kHorizontalFrame);
                       GammaSolid_hf4->AddFrame(GammaSolid_hf2, new TGLayoutHints(kLHintsLeft | kLHintsBottom,0,UIS(2),UIS(2),UIS(2)));
               
                             // one angle back button
                             GammaSolid_GoThetaBack_button = new TGTextButton(GammaSolid_hf2,"<");
                             GammaSolid_GoThetaBack_button->SetTextJustify(36);
                             GammaSolid_GoThetaBack_button->SetMargins(0,0,0,0);
                             GammaSolid_GoThetaBack_button->SetWrapLength(-1);
                             GammaSolid_GoThetaBack_button->Resize(UIS(15),UIS(22));
                             GammaSolid_hf2->AddFrame(GammaSolid_GoThetaBack_button, new TGLayoutHints(kLHintsCenterX | kLHintsTop,0,0,UIS(2),0));
                           
                             // combo box
                             GammaSolid_theta_combo = new TGComboBox(GammaSolid_hf2,-1,kHorizontalFrame | kSunkenFrame | kDoubleBorder | kOwnBackground);
                             GammaSolid_theta_combo->Resize(UIS(90),UIS(22));
                             for (int i = 0; i < fManager3D->GetThetaBins(); i++) {
                                char tmp[20];
                                sprintf(tmp, "%.2f deg", fManager3D->GetTheta(i));
                                GammaSolid_theta_combo->AddEntry(tmp, i);
                             }         
                             GammaSolid_theta_combo->Select(0);
                             GammaSolid_hf2->AddFrame(GammaSolid_theta_combo, new TGLayoutHints(kLHintsCenterX | kLHintsTop,UIS(2),UIS(2),UIS(1),0));
                             
                             // one angle forward button
                             GammaSolid_GoThetaForward_button = new TGTextButton(GammaSolid_hf2,">");
                             GammaSolid_GoThetaForward_button->SetTextJustify(36);
                             GammaSolid_GoThetaForward_button->SetMargins(0,0,0,0);
                             GammaSolid_GoThetaForward_button->SetWrapLength(-1);
                             GammaSolid_GoThetaForward_button->Resize(UIS(15),UIS(22));
                             GammaSolid_hf2->AddFrame(GammaSolid_GoThetaForward_button, new TGLayoutHints(kLHintsCenterX | kLHintsTop,0,0,UIS(1),0));
                             
                             GammaSolid_GoThetaBack_button->Connect("Clicked()","GammaDetFrame",this,"ChooseGammaAngle(=-1)");
                             GammaSolid_theta_combo->Connect("Selected(Int_t)", "GammaDetFrame", this, "ChooseGammaAngle(Int_t)");
                             GammaSolid_GoThetaForward_button->Connect("Clicked()","GammaDetFrame",this,"ChooseGammaAngle(=-2)");
                       
                       // Detector Conditions combo box
                       GammaSolid_remove_combo = new TGComboBox(GammaSolid_hf4,-1,kHorizontalFrame | kSunkenFrame | kDoubleBorder | kOwnBackground);                       
                       GammaSolid_remove_combo->Resize(UIS(295),UIS(22));
                       GammaSolid_remove_combo->Select(-1);
                       GammaSolid_hf4->AddFrame(GammaSolid_remove_combo, new TGLayoutHints(kLHintsCenterX | kLHintsBottom,UIS(10),UIS(2),UIS(2),UIS(2)));
            
           GammaSolid_hf5 = new TGHorizontalFrame(GammaSolid_gf,UIS(70),UIS(60),kHorizontalFrame);
           GammaSolid_gf->AddFrame(GammaSolid_hf5, new TGLayoutHints(kLHintsFillX | kLHintsExpandX,UIS(2),UIS(2),UIS(2),UIS(2)));  
               
               GammaSolid_set_button = new TGTextButton(GammaSolid_hf5,"Set");
               GammaSolid_set_button->Resize(UIS(70),UIS(22));
               GammaSolid_hf5->AddFrame(GammaSolid_set_button, new TGLayoutHints(kLHintsFillX |kLHintsExpandX| kLHintsCenterX,UIS(2),UIS(2),UIS(2),UIS(2)));
                
               GammaSolid_remove_button = new TGTextButton(GammaSolid_hf5,"Remove");
               GammaSolid_remove_button->Resize(UIS(70),UIS(22));
               GammaSolid_hf5->AddFrame(GammaSolid_remove_button, new TGLayoutHints(kLHintsFillX|kLHintsExpandX | kLHintsCenterX,UIS(2),UIS(2),UIS(2),UIS(2)));
	       
	       GammaSolid_export_button = new TGTextButton(GammaSolid_hf5,"Export");
               GammaSolid_export_button->Resize(UIS(70),UIS(22));
	       GammaSolid_export_button->Connect("Clicked()","GammaDetFrame",this,"ExportDets()");
               GammaSolid_hf5->AddFrame(GammaSolid_export_button, new TGLayoutHints(kLHintsFillX|kLHintsExpandX | kLHintsCenterX,UIS(2),UIS(2),UIS(2),UIS(2)));
	       
	       GammaSolid_import_button = new TGTextButton(GammaSolid_hf5,"Import");
               GammaSolid_import_button->Resize(UIS(70),UIS(22));
	       GammaSolid_import_button->Connect("Clicked()","GammaDetFrame",this,"ImportDets()");
               GammaSolid_hf5->AddFrame(GammaSolid_import_button, new TGLayoutHints(kLHintsFillX|kLHintsExpandX | kLHintsCenterX,UIS(2),UIS(2),UIS(2),UIS(2)));
               
               
       // embedded canvas
       GammaSolid_embcanvas  = new TRootEmbeddedCanvas("Data-Plot",this, UIS(200),UIS(400)); 
       AddFrame(GammaSolid_embcanvas, new TGLayoutHints(kLHintsExpandX|kLHintsFillX|kLHintsExpandY|kLHintsTop,0,0,0,UIS(5)));
            
       GammaSolid_canvas = GammaSolid_embcanvas->GetCanvas();
       GammaSolid_canvas->SetBorderMode(0);
       GammaSolid_canvas->cd();
       
       ChooseGammaType(1);
   
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

GammaDetFrame::~GammaDetFrame(){
    SetCleanup(kDeepCleanup);
    Cleanup();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void GammaDetFrame::InitFriends(){
  mReader=MatrixReader::getInstance();
  sHandler = SessionHandler::getInstance();
  fManager3D = FitManager3D::getInstance();
  sInfo = sHandler->GetSInfoPointer();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....


//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void GammaDetFrame::ChooseGammaAngle(Int_t th){
   //argument "th" is coding the action:
//     -1 -> go one angle bin in theta backwards
//     -2 -> go one angle bin in theta forwards
//     >=0 -> select polar bin selected in theta angle combo box

int theta_sel=GammaSolid_theta_combo->GetSelected();

    switch(th){
                case -1:{   //go back one angle
                  if(theta_sel>0){
                      GammaSolid_theta_combo->Select(theta_sel-1);
                      return; //this calls this funtion again
                  }
                  break;
                }       
                case -2:{  //go forward one angle
                  if(theta_sel<fManager3D->GetThetaBins()-1){
                      GammaSolid_theta_combo->Select(theta_sel+1);
                      return; //this calls this funtion again
                  }
                  break;
                }
                default:{
                  return;
                }
     }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void GammaDetFrame::ChooseGammaType(Int_t action){
  if(action==0){
        if(mReader->GetGammaType()==0){
             GammaSolid_chooseType_radio_fullGe->SetState(kButtonDown);
             GammaSolid_chooseType_radio_cylinder->SetState(kButtonUp);  
        }else if(mReader->GetGammaType()==1){
             GammaSolid_chooseType_radio_fullGe->SetState(kButtonUp);
             GammaSolid_chooseType_radio_cylinder->SetState(kButtonDown);
        }
  }else{
        //check if GammaType changes..
        bool isnew=false;
        if((mReader->GetGammaType()!=0)&&(GammaSolid_chooseType_radio_fullGe->IsDown())){
              isnew=true;
        }else if((mReader->GetGammaType()!=1)&&(GammaSolid_chooseType_radio_cylinder->IsDown())){
              isnew=true;
        }
        
        //no need to worry if there's nothing set anyways..
        bool hasSettings=false;
        for(int i=0; i<fManager3D->GetThetaBins(); i++){
                  if((mReader->GetGammaSolidInfo())[i].size()!=0) hasSettings = true;
        }
        
        //if GammaType is about to change and there are settings that would get lost -- ask.
        if(isnew && hasSettings){
            bool dec;      
            new ShowYesNo(gClient->GetRoot(), this, (char*) "Really Change Detector Type? Any old Setup will be deleted!", dec);
            if(dec){
                for(int i=0; i<fManager3D->GetThetaBins(); i++){
                  mReader->GetGammaSolidInfoAdd(i)->clear();
                }
            }else return;
        }
        if(GammaSolid_chooseType_radio_fullGe->IsDown()){
             mReader->SetGammaType(0);   
        }else if(GammaSolid_chooseType_radio_cylinder->IsDown()){
             mReader->SetGammaType(1);     
        }
        
        mReader->UpdateSolidAngles();
        
        if(GammaSolid_val1_label) GammaSolid_set_hf->RemoveFrame(GammaSolid_val1_label);
        if(GammaSolid_val2_label) GammaSolid_set_hf->RemoveFrame(GammaSolid_val2_label);
        if(GammaSolid_val3_label) GammaSolid_set_hf->RemoveFrame(GammaSolid_val3_label);
	if(GammaSolid_GridSpace_label) GammaSolid_set_hf->RemoveFrame(GammaSolid_GridSpace_label);
        if(GammaSolid_val1_number) GammaSolid_set_hf->RemoveFrame(GammaSolid_val1_number);
        if(GammaSolid_val2_number) GammaSolid_set_hf->RemoveFrame(GammaSolid_val2_number);
        if(GammaSolid_val3_number) GammaSolid_set_hf->RemoveFrame(GammaSolid_val3_number);
	if(GammaSolid_GridSpace_number) GammaSolid_set_hf->RemoveFrame(GammaSolid_GridSpace_number);
        
                  
        switch(mReader->GetGammaType()){
          case 0:{                  
                  if(GammaSolid_val1_label) GammaSolid_val1_label->SetText("phi min");
                  else GammaSolid_val1_label = new TGLabel(GammaSolid_set_hf,"phi min");
                  GammaSolid_set_hf->AddFrame(GammaSolid_val1_label, new TGLayoutHints(kLHintsCenterX | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
                  
                  if(GammaSolid_val1_number){
                     GammaSolid_val1_number->SetFormat(TGNumberFormat::kNESInteger, TGNumberFormat::kNEAAnyNumber);
                     GammaSolid_val1_number->SetLimits(TGNumberFormat::kNELLimitMinMax, -180,180);
                     GammaSolid_val1_number->SetNumber(-180);
                  }
                  else GammaSolid_val1_number = new TGNumberEntry(GammaSolid_set_hf, -180, 4, -1, TGNumberFormat::kNESInteger, TGNumberFormat::kNEAAnyNumber, TGNumberFormat::kNELLimitMinMax, -180,180);
                  GammaSolid_set_hf->AddFrame(GammaSolid_val1_number, new TGLayoutHints(kLHintsCenterX | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
                  
                  if(GammaSolid_val2_label) GammaSolid_val2_label->SetText("phi max");
                  else GammaSolid_val2_label = new TGLabel(GammaSolid_set_hf,"phi max");
                  GammaSolid_set_hf->AddFrame(GammaSolid_val2_label, new TGLayoutHints(kLHintsCenterX | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
                  
                  if(GammaSolid_val2_number){
                     GammaSolid_val2_number->SetFormat(TGNumberFormat::kNESInteger, TGNumberFormat::kNEAAnyNumber);
                     GammaSolid_val2_number->SetLimits(TGNumberFormat::kNELLimitMinMax, -180,180);
                     GammaSolid_val2_number->SetNumber(180);
                  }
                  else GammaSolid_val2_number = new TGNumberEntry(GammaSolid_set_hf, 180, 4, -1, TGNumberFormat::kNESInteger, TGNumberFormat::kNEAAnyNumber, TGNumberFormat::kNELLimitMinMax, -180,180);
                  GammaSolid_set_hf->AddFrame(GammaSolid_val2_number, new TGLayoutHints(kLHintsCenterX | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
                  
                  if(GammaSolid_val3_label) GammaSolid_val3_label->SetText("D [mm]");
                  else GammaSolid_val3_label = new TGLabel(GammaSolid_set_hf,"D [mm]");
                  GammaSolid_set_hf->AddFrame(GammaSolid_val3_label, new TGLayoutHints(kLHintsCenterX | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
                  
                  if(GammaSolid_val3_number){
                     GammaSolid_val3_number->SetFormat(TGNumberFormat::kNESReal, TGNumberFormat::kNEAPositive);
                     GammaSolid_val3_number->SetNumber(150);
                  }
                  else GammaSolid_val3_number = new TGNumberEntry(GammaSolid_set_hf, 150, 4, -1,TGNumberFormat::kNESReal, TGNumberFormat::kNEAPositive);
                  GammaSolid_set_hf->AddFrame(GammaSolid_val3_number, new TGLayoutHints(kLHintsCenterX | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
		  
                  GammaSolid_GridSpace_label->SetText("Grid spacing\nin phi [deg]");
                                    		  
                  GammaSolid_set_button->Disconnect();
                  GammaSolid_set_button->Connect("Clicked()","GammaDetFrame",this,"GammaFullGeAction(=1)");
                  GammaSolid_remove_button->Disconnect();
                  GammaSolid_remove_button->Connect("Clicked()","GammaDetFrame",this,"GammaFullGeAction(=2)");
                  
                  GammaFullGeUpdate();
                  
                  break;
          }case 1:{
                  
                  if(GammaSolid_val1_label) GammaSolid_val1_label->SetText("R [mm]");
                  else GammaSolid_val1_label = new TGLabel(GammaSolid_set_hf,"R [mm]");
                  GammaSolid_set_hf->AddFrame(GammaSolid_val1_label, new TGLayoutHints(kLHintsCenterX | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
                  
                  if(GammaSolid_val1_number){
                     GammaSolid_val1_number->SetFormat(TGNumberFormat::kNESReal,TGNumberFormat::kNEAPositive);
                     GammaSolid_val1_number->SetNumber(40);
                  }
                  else GammaSolid_val1_number = new TGNumberEntry(GammaSolid_set_hf, 40, 4, -1, TGNumberFormat::kNESReal,TGNumberFormat::kNEAPositive);
                  GammaSolid_set_hf->AddFrame(GammaSolid_val1_number, new TGLayoutHints(kLHintsCenterX | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
                  
                  if(GammaSolid_val2_label) GammaSolid_val2_label->SetText("D [mm]");
                  else GammaSolid_val2_label = new TGLabel(GammaSolid_set_hf,"D [mm]");
                  GammaSolid_set_hf->AddFrame(GammaSolid_val2_label, new TGLayoutHints(kLHintsCenterX | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
                  
                  if(GammaSolid_val2_number){
                     GammaSolid_val2_number->SetFormat(TGNumberFormat::kNESReal,TGNumberFormat::kNEAPositive);
                     GammaSolid_val2_number->SetLimits(TGNumberFormat::kNELNoLimits);
                     GammaSolid_val2_number->SetNumber(150);
                  }
                  else GammaSolid_val2_number = new TGNumberEntry(GammaSolid_set_hf, 150, 4, -1, TGNumberFormat::kNESReal,TGNumberFormat::kNEAPositive);
                  GammaSolid_set_hf->AddFrame(GammaSolid_val2_number, new TGLayoutHints(kLHintsCenterX | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
                  
                  if(GammaSolid_val3_label) GammaSolid_val3_label->SetText("Phi [deg]");
                  else GammaSolid_val3_label = new TGLabel(GammaSolid_set_hf,"Phi [deg]");
                  GammaSolid_set_hf->AddFrame(GammaSolid_val3_label, new TGLayoutHints(kLHintsCenterX | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
                  
                  if(GammaSolid_val3_number){
                     GammaSolid_val3_number->SetFormat(TGNumberFormat::kNESReal, TGNumberFormat::kNEAAnyNumber);
                     GammaSolid_val3_number->SetLimits(TGNumberFormat::kNELLimitMinMax, -180,180);
                     GammaSolid_val3_number->SetNumber(0);
                  }
                  else GammaSolid_val3_number = new TGNumberEntry(GammaSolid_set_hf, 0, 4, -1, TGNumberFormat::kNESReal, TGNumberFormat::kNEAAnyNumber, TGNumberFormat::kNELLimitMinMax, -180,180);
                  GammaSolid_set_hf->AddFrame(GammaSolid_val3_number, new TGLayoutHints(kLHintsCenterX | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
                  
                  
                  GammaSolid_GridSpace_label->SetText("Grid spacing\nin x and y [mm]");
                  
                  GammaSolid_set_button->Disconnect();
                  GammaSolid_set_button->Connect("Clicked()","GammaDetFrame",this,"GammaCylinderAction(=1)");
                  GammaSolid_remove_button->Disconnect();
                  GammaSolid_remove_button->Connect("Clicked()","GammaDetFrame",this,"GammaCylinderAction(=2)");
                  
                  GammaCylinderUpdate();
                  
                  break;
          }default:{
              
      new ShowMessage(gClient->GetRoot(), this, (char*) "Unknown Detector type!");
              break;
          }
        }
    container->Layout();
    container->MapSubwindows();    
    container->MapWindow();  
  }
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void GammaDetFrame::GammaFullGeAction(int what){
//argument "what" is coding the action:
//     1 -> add range in azimuth angle for selected polar angle
//     2 -> remove selected range in azimuth angle for selected polar angle

int theta_sel=GammaSolid_theta_combo->GetSelected();

switch(what){
                case 1:{
                  if(theta_sel==-1) return; //no polar angle selected
                  Double_t min=GammaSolid_val1_number->GetNumber();
                  Double_t max=GammaSolid_val2_number->GetNumber();
		  Double_t dist=GammaSolid_val3_number->GetNumber();
                  if(min>max){
                      min=GammaSolid_val2_number->GetNumber();
                      max=GammaSolid_val1_number->GetNumber();
                  }
                  vector<Double_t> newPars;
                  newPars.push_back(min);
                  newPars.push_back(max);
                  newPars.push_back(dist);
                  
                  mReader->AddGammaDetector(theta_sel, newPars);
                  GammaFullGeUpdate();
                  break;
                }      
                case 2:{
                  int count=0, it=-1, it2=0;
		  if(GammaSolid_remove_combo->GetSelected()==-1) return;
                  while(count<=GammaSolid_remove_combo->GetSelected()){
                      it++;                  
                      count+=(mReader->GetGammaSolidInfo())[it].size()/3;
                  }
                  it2=GammaSolid_remove_combo->GetSelected()+((mReader->GetGammaSolidInfo())[it].size()/3)-count;
                  mReader->RemoveGammaDetector(it, int(3*it2));
                  break;
                }
                default:{
                  return;
                }
            }
            GammaFullGeUpdate();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void GammaDetFrame::GammaFullGeUpdate(){
    char tmp[50];
    int counter=0;
    GammaSolid_remove_combo->RemoveAll();
    
    vector<Double_t> newDet;
        
    for(int i=0; i<fManager3D->GetThetaBins(); i++){   
          if((mReader->GetGammaSolidInfo())[i].size()>0){
              for(unsigned int j=0; j<(mReader->GetGammaSolidInfo())[i].size(); j+=3){
                    sprintf(tmp, "theta=%.1fdeg: phi=%.0f...%.0fdeg, D=%.1fmm", fManager3D->GetTheta(i), (mReader->GetGammaSolidInfo())[i][j], (mReader->GetGammaSolidInfo())[i][j+1], (mReader->GetGammaSolidInfo())[i][j+2]);
                    GammaSolid_remove_combo->AddEntry(tmp, counter);
                    counter++;
              }
          }
    }
    GammaSolid_remove_combo->Select(counter-1);
        
   GammaSolid_canvas->cd();
   if(GammaSolidHist) delete GammaSolidHist;   
   
   GammaSolidHist = new TH2F("GammaSolidHist", "Gamma Detector Azimuthal Angle Coverage", fManager3D->GetThetaBins(), fManager3D->GetThetaMin(), fManager3D->GetThetaMax(), 360, -180, 180);
   GammaSolidHist->SetStats(0);
   GammaSolidHist->GetXaxis()->SetTitle("polar angle [deg]");
   GammaSolidHist->GetYaxis()->SetTitle("azimuth angle [deg]");   
   GammaSolidHist->Draw();
   
   vector<TBox*> boxes;
   Double_t theta_min, theta_max;
   
   for(int i=0; i<fManager3D->GetThetaBins(); i++){
	if(fManager3D->GetThetaBins()>1){
	  if(i==0){
	    theta_min = fManager3D->GetTheta(i)-0.48*(fManager3D->GetTheta(i+1)-fManager3D->GetTheta(i));
	    theta_max = fManager3D->GetTheta(i)+0.48*(fManager3D->GetTheta(i+1)-fManager3D->GetTheta(i));
	  }
	  else if(i==(fManager3D->GetThetaBins()-1)){
	    theta_min = fManager3D->GetTheta(i)-0.48*(fManager3D->GetTheta(i)-fManager3D->GetTheta(i-1));
	    theta_max = fManager3D->GetTheta(i)+0.48*(fManager3D->GetTheta(i)-fManager3D->GetTheta(i-1));
	  }
	  else{
	    theta_min = fManager3D->GetTheta(i)-0.48*(fManager3D->GetTheta(i)-fManager3D->GetTheta(i-1));
	    theta_max = fManager3D->GetTheta(i)+0.48*(fManager3D->GetTheta(i+1)-fManager3D->GetTheta(i));
	  }
	}else{
	  theta_min = fManager3D->GetTheta(i)-1;
	  theta_max = fManager3D->GetTheta(i)+1;
	}
        if((mReader->GetGammaSolidInfo())[i].size()>0){
                for(unsigned int j=0; j<(mReader->GetGammaSolidInfo())[i].size(); j+=3){
			boxes.push_back(new TBox(theta_min,(mReader->GetGammaSolidInfo())[i][j],theta_max,(mReader->GetGammaSolidInfo())[i][j+1]));
			boxes.back()->SetFillColor(2);
			if(fManager3D->IsExcluded(i)) boxes.back()->SetFillStyle(3004);
			boxes.back()->Draw("same");  
                }
        }else{ 	  
		boxes.push_back(new TBox(theta_min,-180,theta_max,180));
		boxes.back()->SetFillColor(2);
		if(fManager3D->IsExcluded(i)) boxes.back()->SetFillStyle(3004);
		boxes.back()->Draw("same");  
        }
   }
  
  GammaSolid_canvas->Modified();
  GammaSolid_canvas->Update();
    
  container->MapSubwindows();    
  container->Layout();
  container->MapWindow();  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void GammaDetFrame::GammaCylinderAction(int what){
//Argument "what" is coding the action:
//     1 -> add range in azimuth angle for selected polar angle
//     2 -> remove selected range in azimuth angle for selected polar angle

int theta_sel=GammaSolid_theta_combo->GetSelected();

switch(what){
                case 1:{
                  if(theta_sel==-1) return; //no polar angle selected
                  Double_t rad=GammaSolid_val1_number->GetNumber();
                  Double_t phi=GammaSolid_val2_number->GetNumber();
                  Double_t dist=GammaSolid_val3_number->GetNumber();                  
                  
                  vector<Double_t> newPars;
                  newPars.push_back(rad);
                  newPars.push_back(phi);
                  newPars.push_back(dist);
                  
                  mReader->AddGammaDetector(theta_sel, newPars);
                  break;
                }      
                case 2:{
                  int count=0, it=-1, it2=0;
		  if(GammaSolid_remove_combo->GetSelected()==-1) return;
                  while(count<=GammaSolid_remove_combo->GetSelected()){
                      it++;                  
                      count+=(mReader->GetGammaSolidInfo())[it].size()/3;
                  }
                  it2=GammaSolid_remove_combo->GetSelected()+((mReader->GetGammaSolidInfo())[it].size()/3)-count;
                  mReader->RemoveGammaDetector(it, int(3*it2));                  
                  break;
                }
                default:{
                  return;
                }
            } 
            GammaCylinderUpdate();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void GammaDetFrame::GammaCylinderUpdate(){
    char tmp[50];
    int counter=0;
    GammaSolid_remove_combo->RemoveAll();
    
    vector<Double_t> normDet;
    normDet.push_back(80.);
    normDet.push_back(150.);
    normDet.push_back(0.);
           
    
    for(int i=0; i<fManager3D->GetThetaBins(); i++){   
          if((mReader->GetGammaSolidInfo())[i].size()>0){        
                for(unsigned int j=0; j<(mReader->GetGammaSolidInfo())[i].size(); j+=3){
                      sprintf(tmp, "at %.1fdeg: r=%.1fmm, d=%.1fmm, phi=%.1fdeg", fManager3D->GetTheta(i), (mReader->GetGammaSolidInfo())[i][j], (mReader->GetGammaSolidInfo())[i][j+1], (mReader->GetGammaSolidInfo())[i][j+2]);
                      GammaSolid_remove_combo->AddEntry(tmp, counter);
                      counter++;
                }
          }
    }
    GammaSolid_remove_combo->Select(counter-1);
        
   GammaSolid_canvas->cd();
   if(GammaSolidHist) delete GammaSolidHist;
   
   
   GammaSolidHist = new TH2F("GammaSolidHist", "Cylindrical Gamma Detector Position and Size", fManager3D->GetThetaBins(), fManager3D->GetThetaMin(), fManager3D->GetThetaMax(), 360, -180, 180);
   GammaSolidHist->SetStats(0);
   GammaSolidHist->GetXaxis()->SetTitle("polar angle [deg]");
   GammaSolidHist->GetYaxis()->SetTitle("azimuth angle [deg]");   
   GammaSolidHist->Draw();
   
   vector<TArc*> circles;
   for(int i=0; i<fManager3D->GetThetaBins(); i++){
          if((mReader->GetGammaSolidInfo())[i].size()>0){        
                  for(unsigned int j=0; j<(mReader->GetGammaSolidInfo())[i].size(); j+=3){		    
                      circles.push_back(new TArc(fManager3D->GetTheta(i),(mReader->GetGammaSolidInfo())[i][j+2],atan((mReader->GetGammaSolidInfo())[i][j]/(mReader->GetGammaSolidInfo())[i][j+1])/PI ,0,360));
                      circles.back()->SetLineColor(1);
                      circles.back()->SetFillColor(2);
                      if(fManager3D->IsExcluded(i)) circles.back()->SetFillStyle(3004);
                      circles.back()->Draw("same"); 
                  }
          }
          else{//a standard size detector
                  circles.push_back(new TArc(fManager3D->GetTheta(i),0,atan(40./150.)/PI ,0,360));
                  circles.back()->SetLineColor(1);
                  circles.back()->SetFillColor(46);
                  if(fManager3D->IsExcluded(i)) circles.back()->SetFillStyle(3004);
                  circles.back()->Draw("same");    	
          }
   }
  
  GammaSolid_canvas->Modified();
  GammaSolid_canvas->Update();
  
  container->MapSubwindows();    
  container->Layout();
  container->MapWindow();  

}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void GammaDetFrame::ExportDets(){
  
  const char *filetypes[] = {  "ACPAD detector setup",    "*.det",
                                        "All files",     "*",
                                        0,               0 };
  TGFileInfo fi;
  fi.fFileTypes = filetypes;
  fi.fIniDir    = StrDup(sHandler->GetCWD());
  fi.fOverwrite = kFALSE;
  new TGFileDialog(fClient->GetRoot(), this, kFDSave, &fi);
  
  string tmp_string;
  if(fi.fFilename){
      tmp_string = string(fi.fFilename);
                
      //check for file ending - must be "*.det"
      if(tmp_string.substr(tmp_string.length() -4,4)!= ".det"){
          tmp_string.append(".det");
      }
      
      cout << "** Save detector geometry to file '" << tmp_string << "'" << endl;      
      ofstream of(const_cast<char*>(tmp_string.c_str()), ios::out | ios::trunc); // output file
      of << mReader->GetGammaGridSpacing() << endl;
      of << mReader->GetGammaType() << endl;
      for(int i=0; i<fManager3D->GetThetaBins(); i++){
	    of << "NextAngle" << endl;
	    if((mReader->GetGammaSolidInfo())[i].size()>0){
		    for(unsigned int j=0; j<(mReader->GetGammaSolidInfo())[i].size(); j++){
			  of << (mReader->GetGammaSolidInfo())[i][j] << endl;
		    }
	    }
      }
      of. close();
      
      
  }else{
      return;
      cout << "** Incorrect file name" << endl;
  }
  
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void GammaDetFrame::ImportDets(){
  const char *filetypes[] = {  "ACPAD detector setup",    "*.det",
                                        "All files",     "*",
                                        0,               0 };
  TGFileInfo fi;
  fi.fFileTypes = filetypes;
  fi.fIniDir    = StrDup(sHandler->GetCWD());
  new TGFileDialog(fClient->GetRoot(), this, kFDOpen, &fi);
  
  if(fi.fFilename){
      ifstream fs; 
      string tmp_string(fi.fFilename);
      
      fs.open(const_cast<char*>(tmp_string.c_str())); // data file
      
      string OneLine;
      Double_t par;
      bool problems_angle=false;
      Int_t angle_bin=0;
      Int_t det_type=0;
      
      //first parameter is the grid spacing
      OneLine.clear();
      getline(fs, OneLine);
      while(OneLine.empty() && !fs.eof()){ // read the next non-empty line
	getline(fs, OneLine);
      }
      istringstream isst;
      isst.clear();
      isst.str(OneLine);
      isst >> par;
      mReader->SetGammaGridSpacing(par);
      GammaSolid_GridSpace_number->SetNumber(par);
      
      //second line contains the detector type: 0 - full Ge, 1 - Cylinder
      OneLine.clear();
      getline(fs, OneLine);
      while(OneLine.empty() && !fs.eof()){ // read the next non-empty line
	getline(fs, OneLine);
      }
      isst.clear();
      isst.str(OneLine);
      isst >> det_type;
      if((det_type == 0) || (det_type == 1)){
	mReader->SetGammaType(det_type); 
	if(mReader->GetGammaType()==0){
              GammaSolid_chooseType_radio_fullGe->SetState(kButtonDown);       
	      GammaSolid_chooseType_radio_cylinder->SetState(kButtonUp);     
        }else if(mReader->GetGammaType()==1){
	      GammaSolid_chooseType_radio_fullGe->SetState(kButtonUp);          
	      GammaSolid_chooseType_radio_cylinder->SetState(kButtonDown); 
        }
      }else{
	new ShowMessage(gClient->GetRoot(), this, (char*) "Invalid detector type specified in the file.");
	return;
      }
      
      
      OneLine.clear();
      //find first "NextAngle" - string
      while(OneLine != "NextAngle"){
	getline(fs, OneLine);      
      }
      (*(mReader->GetGammaSolidInfoAdd()))[angle_bin].clear();
      while(!fs.eof()  && angle_bin < fManager3D->GetThetaBins()){
	getline(fs, OneLine);
	if(!OneLine.empty()){   //drop empty lines
	    if(OneLine == "NextAngle"){
		angle_bin++;
		if(angle_bin >= fManager3D->GetThetaBins()){
		  problems_angle =true;
		  break;
		}
		(*(mReader->GetGammaSolidInfoAdd()))[angle_bin].clear();
	    }else{
		isst.clear();
		isst.str(OneLine);
		isst >> par;
		(*(mReader->GetGammaSolidInfoAdd()))[angle_bin].push_back(par);
	    }
	}
      }
      
          
      if(problems_angle){
        new ShowMessage(gClient->GetRoot(), this, (char*) "File contained more angles than there are angle bin in the current session.");
      }
  }else{
      return;
      cout << "** Incorrect file name" << endl;
  }
  
  //Update form
  ChooseGammaType(1);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void GammaDetFrame::SetGridSpacing(){
	    cout << "** Set Grid spacing from " << mReader->GetGammaGridSpacing() << " to " << GammaSolid_GridSpace_number->GetNumber()  << endl;
	    mReader->SetGammaGridSpacing(GammaSolid_GridSpace_number->GetNumber());
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void GammaDetFrame::WeightAngDist(){
  
  if((*sInfo).UseSolidAngleForDist!=AngDist_useGammaSolid_check->IsDown()){ //it changed!
      (*sInfo).UseSolidAngleForDist=AngDist_useGammaSolid_check->IsDown();
   }
}