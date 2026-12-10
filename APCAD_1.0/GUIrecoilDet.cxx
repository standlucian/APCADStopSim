/// ****************************************************************
/// ** FILE: GUIrecoilDet.cxx
/// ** provides GUI for particle detector definition
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#include "GUIrecoilDet.h"
#include "uiscale.h"


//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

RecoilDetFrame::RecoilDetFrame(TGCompositeFrame* cont) : TGVerticalFrame(cont){
  
  InitFriends();
   
  cont->AddFrame(this, new TGLayoutHints(kLHintsExpandX | kLHintsExpandY | kLHintsFillY | kLHintsFillX, 0,0,0,0));
  
  // circular recoil condition
  // a horizontal frame containing:
  //    - a group of 5 number input fields 3 rows, 2 columns with a text field above each row
  //    - two buttons on the right ("Apply" and "reset to current value")
  
  circ_recoil_gf = new TGGroupFrame(this, new TGString("Circular Recoil-Detector"));
  this->AddFrame(circ_recoil_gf, new TGLayoutHints(kLHintsCenterX | kLHintsCenterY, 0,0,UIS(10),0));

          circ_recoil_vf2 = new TGVerticalFrame(circ_recoil_gf, UIS(295), UIS(220), kFixedSize);
          circ_recoil_gf->AddFrame(circ_recoil_vf2, new TGLayoutHints(kLHintsLeft |
                                        kLHintsExpandY | kLHintsFillY, 0,0,0,0));
          
                  circ_recoil_ThetaLabel = new TGLabel(circ_recoil_vf2, (char*) "Polar Angle: [deg]");
                  circ_recoil_ThetaLabel->SetTextJustify(kTextTop | kTextCenterX);
                  circ_recoil_vf2->AddFrame(circ_recoil_ThetaLabel, new TGLayoutHints(kLHintsExpandX|kLHintsFillX,0,0,UIS(5),UIS(2)));
                  
                  circ_recoil_theta_hf = new TGHorizontalFrame(circ_recoil_vf2, UIS(220), UIS(20), kFixedSize);
                  circ_recoil_vf2->AddFrame(circ_recoil_theta_hf, new TGLayoutHints(kLHintsCenterX| kLHintsExpandX | kLHintsTop, UIS(3),0,UIS(3),0));
                  
                          ThetaMinNumber = new TGNumberEntry(circ_recoil_theta_hf, 0, 0.005, -1,
                              TGNumberFormat::kNESRealThree,
                              TGNumberFormat::kNEAAnyNumber,
                              TGNumberFormat::kNELLimitMinMax,
                              0.,180.);
                          ThetaMinNumber->Resize(UIS(100), UIS(20));
                          circ_recoil_theta_hf->AddFrame(ThetaMinNumber, new TGLayoutHints(kLHintsExpandX|kLHintsFillX,0,0,0,0));
                          
                          circ_recoil_ThetaLabel2 = new TGLabel(circ_recoil_theta_hf, (char*) " <> ");
                          circ_recoil_theta_hf->AddFrame(circ_recoil_ThetaLabel2, new TGLayoutHints(kLHintsExpandX|kLHintsFillX|kLHintsCenterY,0,0,0,0));
                          
                          ThetaMaxNumber = new TGNumberEntry(circ_recoil_theta_hf, 90, 0.005, -1,
                              TGNumberFormat::kNESRealThree,
                              TGNumberFormat::kNEAAnyNumber,
                              TGNumberFormat::kNELLimitMinMax,
                              0.,180.);
                          ThetaMaxNumber->Resize(UIS(100), UIS(20));
                          circ_recoil_theta_hf->AddFrame(ThetaMaxNumber, new TGLayoutHints(kLHintsExpandX|kLHintsFillX,0,0,0,0));
                  
                  circ_recoil_PhiLabel = new TGLabel(circ_recoil_vf2, (char*) "Azimuth Angle: [deg]");
                  circ_recoil_PhiLabel->SetTextJustify(kTextTop | kTextCenterX);
                  circ_recoil_vf2->AddFrame(circ_recoil_PhiLabel, new TGLayoutHints(kLHintsExpandX|kLHintsFillX,0,0,UIS(5),UIS(2)));
                  
                  circ_recoil_phi_hf = new TGHorizontalFrame(circ_recoil_vf2, UIS(220), UIS(20), kFixedSize);
                  circ_recoil_vf2->AddFrame(circ_recoil_phi_hf, new TGLayoutHints(kLHintsCenterX | kLHintsExpandX | kLHintsTop , UIS(3),0,0,0));
                          
                          PhiMinNumber = new TGNumberEntry(circ_recoil_phi_hf, -180, 0.005, -1,
                              TGNumberFormat::kNESRealThree,
                              TGNumberFormat::kNEAAnyNumber,
                              TGNumberFormat::kNELLimitMinMax,
                              -180.,179.999);
                          PhiMinNumber->Resize(UIS(115), UIS(20));
                          circ_recoil_phi_hf->AddFrame(PhiMinNumber, new TGLayoutHints(kLHintsExpandX|kLHintsFillX,0,0,0,0));
                          
                          circ_recoil_PhiLabel2 = new TGLabel(circ_recoil_phi_hf, (char*) " <> ");
                          circ_recoil_phi_hf->AddFrame(circ_recoil_PhiLabel2, new TGLayoutHints(kLHintsExpandX|kLHintsFillX|kLHintsCenterY,0,0,0,0));
                  
                                  PhiMaxNumber = new TGNumberEntry(circ_recoil_phi_hf,179.999, 0.005, -1,
                              TGNumberFormat::kNESRealThree,
                              TGNumberFormat::kNEAAnyNumber,
                              TGNumberFormat::kNELLimitMinMax,
                              -180.,179.999);
                          PhiMaxNumber->Resize(UIS(115), UIS(20));
                          circ_recoil_phi_hf->AddFrame(PhiMaxNumber, new TGLayoutHints(kLHintsExpandX|kLHintsFillX,0,0,0,0));
			  
                  circ_recoil_dist_hf = new TGHorizontalFrame(circ_recoil_vf2, UIS(220), UIS(20));
                  circ_recoil_vf2->AddFrame(circ_recoil_dist_hf, new TGLayoutHints(kLHintsCenterX | kLHintsExpandX | kLHintsTop , UIS(3),0,UIS(10),0));
                                                                             
                          circ_recoil_DistLabel = new TGLabel(circ_recoil_dist_hf,"Distance from target [mm]:");
			  circ_recoil_DistLabel->SetTextJustify(36);
			  circ_recoil_DistLabel->SetMargins(0,0,0,0);
			  circ_recoil_DistLabel->SetWrapLength(-1);
			  circ_recoil_dist_hf->AddFrame(circ_recoil_DistLabel, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
			  
			  CircDistNumber = new TGNumberEntryField(circ_recoil_dist_hf, -1,0, TGNumberFormat::kNESReal,TGNumberFormat::kNEAPositive);
			  circ_recoil_dist_hf->AddFrame(CircDistNumber, new TGLayoutHints(kLHintsLeft | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
			  CircDistNumber->Resize(UIS(60), UIS(20));
			  CircDistNumber->SetAlignment(kTextLeft);
			  
			  
                  circ_recoil_pos_hf = new TGHorizontalFrame(circ_recoil_vf2, UIS(220), UIS(20));
                  circ_recoil_vf2->AddFrame(circ_recoil_pos_hf, new TGLayoutHints(kLHintsCenterX | kLHintsExpandX | kLHintsTop , UIS(3),0,UIS(10),UIS(10)));
                                                                             
                          circ_recoil_PosLabel = new TGLabel(circ_recoil_pos_hf,"Lateral position (x|y) [mm]:\n(w.r.t. the beam center)");
			  circ_recoil_PosLabel->SetTextJustify(36);
			  circ_recoil_PosLabel->SetMargins(0,0,0,0);
			  circ_recoil_PosLabel->SetWrapLength(-1);
			  circ_recoil_pos_hf->AddFrame(circ_recoil_PosLabel, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
			  
			  CircPosNumberX = new TGNumberEntryField(circ_recoil_pos_hf, -1,0, TGNumberFormat::kNESReal,TGNumberFormat::kNEAAnyNumber);
			  circ_recoil_pos_hf->AddFrame(CircPosNumberX, new TGLayoutHints(kLHintsLeft | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
			  CircPosNumberX->Resize(UIS(40), UIS(20));
			  CircPosNumberX->SetAlignment(kTextLeft);
			  
			  CircPosNumberY = new TGNumberEntryField(circ_recoil_pos_hf, -1,0, TGNumberFormat::kNESReal,TGNumberFormat::kNEAAnyNumber);
			  circ_recoil_pos_hf->AddFrame(CircPosNumberY, new TGLayoutHints(kLHintsLeft | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
			  CircPosNumberY->Resize(UIS(40), UIS(20));
			  CircPosNumberY->SetAlignment(kTextLeft);
                          
                  circ_recoil_action_hf = new TGHorizontalFrame(circ_recoil_vf2, UIS(220), UIS(30), kFixedSize);
                  circ_recoil_vf2->AddFrame(circ_recoil_action_hf);
                  
                          circ_recoil_apply_button = new TGTextButton(circ_recoil_action_hf, "Apply");
                          circ_recoil_action_hf->AddFrame(circ_recoil_apply_button, new TGLayoutHints(kLHintsLeft|kLHintsExpandX|kLHintsExpandY|kLHintsFillX|kLHintsFillY,UIS(3),0,UIS(8),0));
                          circ_recoil_apply_button->Connect("Clicked()","RecoilDetFrame",this,"ApplyPartCondVals(=1)");
                          circ_recoil_apply_button->Resize(UIS(75), UIS(20));
                          
                          circ_recoil_reset_button = new TGTextButton(circ_recoil_action_hf, "Clear");
                          circ_recoil_action_hf->AddFrame(circ_recoil_reset_button, new TGLayoutHints(kLHintsLeft|kLHintsExpandX|kLHintsExpandY|kLHintsFillX|kLHintsFillY,UIS(3),0,UIS(8),0));
                          circ_recoil_reset_button->Connect("Clicked()","RecoilDetFrame",this,"ClearForm()");
                          circ_recoil_reset_button->Resize(UIS(75), UIS(20));

   //Choose between condition for beam- or target-like ions
   // track beam- or target like ion
  choose_BeamTarget_gf = new TGGroupFrame(this,"Set condition for target- or beam-like ions?", kHorizontalFrame);
  choose_BeamTarget_gf->SetLayoutManager(new TGHorizontalLayout(choose_BeamTarget_gf));
  choose_BeamTarget_gf->Resize(UIS(250),UIS(84));
  this->AddFrame(choose_BeamTarget_gf, new TGLayoutHints(kLHintsCenterX | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
  
    TGHButtonGroup *trackBGroup = new TGHButtonGroup(choose_BeamTarget_gf);
    choose_BeamTarget_gf->Resize(UIS(200),UIS(64));
    choose_BeamTarget_gf->AddFrame(trackBGroup, new TGLayoutHints(kLHintsLeft | kLHintsTop,0,0,0,0));
	
	UseBeamLike = new TGRadioButton(trackBGroup,"detect beam-like ions     ");
	UseBeamLike->SetMargins(0,0,0,0);
	UseBeamLike->SetWrapLength(-1);
	UseBeamLike->SetState(kButtonDown);
// 	trackBGroup->AddFrame(UseBeamLike, new TGLayoutHints(kLHintsLeft,0,0,0,0));
	
	UseTargetLike = new TGRadioButton(trackBGroup,"detect target-like ions");
	UseTargetLike->SetMargins(0,0,0,0);
	UseTargetLike->SetWrapLength(-1);
// 	trackBGroup->AddFrame(UseTargetLike, new TGLayoutHints(kLHintsLeft,UIS(10),0,0,0));
	
	
	
	  
  /*GammaSolid_chooseType_Bgroup = new TGVButtonGroup(GammaSolid_CheckBox_vf);
  GammaSolid_CheckBox_vf->AddFrame(GammaSolid_chooseType_Bgroup, new TGLayoutHints(kLHintsLeft| kLHintsCenterY | kLHintsExpandY, 0,0,0,0));

      GammaSolid_chooseType_radio_fullGe = new TGRadioButton(GammaSolid_chooseType_Bgroup, "Full Germanium Array (AGATA, GRETA)", 1);
      GammaSolid_chooseType_radio_fullGe->Associate(GammaSolid_chooseType_Bgroup);
      
      GammaSolid_chooseType_radio_cylinder = new TGRadioButton(GammaSolid_chooseType_Bgroup, "Cylindrical Detectors", 2);
      GammaSolid_chooseType_radio_cylinder->Associate(GammaSolid_chooseType_Bgroup);*/   

	    
   //Rectangular recoil condition
   //Upper left and lower right corner of detector must be given
   //origin of the plane the corners are defined in must be given in spherical coordinates
   //(theta, phi, distance from target)
   //detector can be rotated around the center of this plane
   
   
   // "Rectangular Detector for target-like recoils" group frame
   rect_recoil_gf = new TGGroupFrame(this,"Rectangular Recoil-Detector");
   rect_recoil_gf->SetLayoutManager(new TGVerticalLayout(rect_recoil_gf));
   rect_recoil_gf->Resize(UIS(555),UIS(424));
   this->AddFrame(rect_recoil_gf, new TGLayoutHints(kLHintsCenterX | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
           
           rect_recoil_label = new TGLabel(rect_recoil_gf,"Give coordinates (in mm) of the detector's corners\n(In a plane specified below,\n w.r.t. the beam center at target position)");
           rect_recoil_label->SetTextJustify(36);
           rect_recoil_label->SetMargins(0,0,0,0);
           rect_recoil_label->SetWrapLength(-1);
           rect_recoil_gf->AddFrame(rect_recoil_label, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(5),UIS(5),UIS(2),UIS(2)));
        
           // First corner of detector
           rect_recoil_hf1 = new TGHorizontalFrame(rect_recoil_gf,UIS(216),UIS(26),kHorizontalFrame);
           rect_recoil_gf->AddFrame(rect_recoil_hf1, new TGLayoutHints(kLHintsCenterX | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
                   
                   rect_recoil_x1_label = new TGLabel(rect_recoil_hf1,"X1");
                   rect_recoil_x1_label->SetTextJustify(36);
                   rect_recoil_x1_label->SetMargins(0,0,0,0);
                   rect_recoil_x1_label->SetWrapLength(-1);
                   rect_recoil_hf1->AddFrame(rect_recoil_x1_label, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
                   
                   rect_recoil_x1_number = new TGNumberEntryField(rect_recoil_hf1, -1,0, TGNumberFormat::kNESReal,TGNumberFormat::kNEAAnyNumber);
                   rect_recoil_hf1->AddFrame(rect_recoil_x1_number, new TGLayoutHints(kLHintsLeft | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
                   rect_recoil_x1_number->Resize(UIS(60), UIS(20));
                   rect_recoil_x1_number->SetAlignment(kTextLeft);
                   
                   rect_recoil_y1_label = new TGLabel(rect_recoil_hf1,"Y1");
                   rect_recoil_y1_label->SetTextJustify(36);
                   rect_recoil_y1_label->SetMargins(0,0,0,0);
                   rect_recoil_y1_label->SetWrapLength(-1);
                   rect_recoil_hf1->AddFrame(rect_recoil_y1_label, new TGLayoutHints(kLHintsLeft| kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
                   
                   rect_recoil_y1_number = new TGNumberEntryField(rect_recoil_hf1, -1,0, TGNumberFormat::kNESReal,TGNumberFormat::kNEAAnyNumber);
                   rect_recoil_hf1->AddFrame(rect_recoil_y1_number, new TGLayoutHints(kLHintsLeft | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
                   rect_recoil_y1_number->Resize(UIS(60), UIS(20));
                   rect_recoil_y1_number->SetAlignment(kTextLeft);
        
           // Second Corner of detector
           rect_recoil_hf2 = new TGHorizontalFrame(rect_recoil_gf,UIS(224),UIS(26),kHorizontalFrame);
           rect_recoil_gf->AddFrame(rect_recoil_hf2, new TGLayoutHints(kLHintsLeft | kLHintsCenterX | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
           
                   rect_recoil_x2_label = new TGLabel(rect_recoil_hf2,"X2");
                   rect_recoil_x2_label->SetTextJustify(36);
                   rect_recoil_x2_label->SetMargins(0,0,0,0);
                   rect_recoil_x2_label->SetWrapLength(-1);
                   rect_recoil_hf2->AddFrame(rect_recoil_x2_label, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
                   
                   rect_recoil_x2_number = new TGNumberEntryField(rect_recoil_hf2, -1,0, TGNumberFormat::kNESReal,TGNumberFormat::kNEAAnyNumber);
                   rect_recoil_hf2->AddFrame(rect_recoil_x2_number, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
                   rect_recoil_x2_number->Resize(UIS(60), UIS(20));
                   rect_recoil_x2_number->SetAlignment(kTextLeft);
                   
                   rect_recoil_y2_label = new TGLabel(rect_recoil_hf2,"Y2");
                   rect_recoil_y2_label->SetTextJustify(36);
                   rect_recoil_y2_label->SetMargins(0,0,0,0);
                   rect_recoil_y2_label->SetWrapLength(-1);
                   rect_recoil_hf2->AddFrame(rect_recoil_y2_label, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
                   
                   rect_recoil_y2_number = new TGNumberEntryField(rect_recoil_hf2, -1,0, TGNumberFormat::kNESReal,TGNumberFormat::kNEAAnyNumber);
                   rect_recoil_hf2->AddFrame(rect_recoil_y2_number, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
                   rect_recoil_y2_number->Resize(UIS(60), UIS(20));
                   rect_recoil_y2_number->SetAlignment(kTextLeft);
        
           // Center Axis
           rect_recoil_normal_label = new TGLabel(rect_recoil_gf,"Normal vector of the detector plane (theta, phi)");
           rect_recoil_normal_label->SetTextJustify(36);
           rect_recoil_normal_label->SetMargins(0,0,0,0);
           rect_recoil_normal_label->SetWrapLength(-1);
           rect_recoil_gf->AddFrame(rect_recoil_normal_label, new TGLayoutHints(kLHintsNormal));
        
           rect_recoil_hf3 = new TGHorizontalFrame(rect_recoil_gf,UIS(128),UIS(26),kHorizontalFrame);
           rect_recoil_gf->AddFrame(rect_recoil_hf3, new TGLayoutHints(kLHintsCenterX | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
                   
                   rect_recoil_normal_label2 = new TGLabel(rect_recoil_hf3,"(");
                   rect_recoil_normal_label2->SetTextJustify(36);
                   rect_recoil_normal_label2->SetMargins(0,0,0,0);
                   rect_recoil_normal_label2->SetWrapLength(-1);
                   rect_recoil_hf3->AddFrame(rect_recoil_normal_label2, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
                   
                   rect_recoil_normal_theta_number = new TGNumberEntryField(rect_recoil_hf3, -1,0, TGNumberFormat::kNESReal,TGNumberFormat::kNEAAnyNumber);
                   rect_recoil_hf3->AddFrame(rect_recoil_normal_theta_number, new TGLayoutHints(kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
                   rect_recoil_normal_theta_number->Resize(UIS(60), UIS(20));
                   rect_recoil_normal_theta_number->SetAlignment(kTextLeft);
                   
                   rect_recoil_normal_label3 = new TGLabel(rect_recoil_hf3," , ");
                   rect_recoil_normal_label3->SetTextJustify(36);
                   rect_recoil_normal_label3->SetMargins(0,0,0,0);
                   rect_recoil_normal_label3->SetWrapLength(-1);
                   rect_recoil_hf3->AddFrame(rect_recoil_normal_label3, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
                              
                   rect_recoil_normal_phi_number = new TGNumberEntryField(rect_recoil_hf3, -1,0, TGNumberFormat::kNESReal,TGNumberFormat::kNEAAnyNumber);
                   rect_recoil_hf3->AddFrame(rect_recoil_normal_phi_number, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
                   rect_recoil_normal_phi_number->Resize(UIS(60), UIS(20));
                   rect_recoil_normal_phi_number->SetAlignment(kTextLeft);
                
                   rect_recoil_normal_label4 = new TGLabel(rect_recoil_hf3,")");
                   rect_recoil_normal_label4->SetTextJustify(36);
                   rect_recoil_normal_label4->SetMargins(0,0,0,0);
                   rect_recoil_normal_label4->SetWrapLength(-1);
                   rect_recoil_hf3->AddFrame(rect_recoil_normal_label4, new TGLayoutHints(kLHintsRight | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
           
           // Rotation around center axis
           rect_recoil_hf4 = new TGHorizontalFrame(rect_recoil_gf,UIS(323),UIS(26),kHorizontalFrame);
           rect_recoil_gf->AddFrame(rect_recoil_hf4, new TGLayoutHints(kLHintsCenterX | kLHintsTop,UIS(5),UIS(5),UIS(2),UIS(2)));
                   
                   rect_recoil_normal_label5 = new TGLabel(rect_recoil_hf4,"Rotation around normal vector");
                   rect_recoil_normal_label5->SetTextJustify(36);
                   rect_recoil_normal_label5->SetMargins(0,0,0,0);
                   rect_recoil_normal_label5->SetWrapLength(-1);
                   rect_recoil_hf4->AddFrame(rect_recoil_normal_label5, new TGLayoutHints(kLHintsCenterX | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
                                      
                   rect_recoil_rot_number = new TGNumberEntryField(rect_recoil_hf4, -1,0, TGNumberFormat::kNESReal,TGNumberFormat::kNEAAnyNumber);
                   rect_recoil_hf4->AddFrame(rect_recoil_rot_number, new TGLayoutHints(kLHintsCenterX | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
                   rect_recoil_rot_number->Resize(UIS(60), UIS(20));
                   rect_recoil_rot_number->SetAlignment(kTextLeft);
                   
                   rect_recoil_normal_label6 = new TGLabel(rect_recoil_hf4,"degree");
                   rect_recoil_normal_label6->SetTextJustify(36);
                   rect_recoil_normal_label6->SetMargins(0,0,0,0);
                   rect_recoil_normal_label6->SetWrapLength(-1);
                   rect_recoil_hf4->AddFrame(rect_recoil_normal_label6, new TGLayoutHints(kLHintsCenterX | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
                           
                   
           // Distance from Target
           rect_recoil_hf5 = new TGHorizontalFrame(rect_recoil_gf,UIS(219),UIS(28),kHorizontalFrame);
           rect_recoil_gf->AddFrame(rect_recoil_hf5, new TGLayoutHints(kLHintsCenterX | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
           
                   rect_recoil_dist_label = new TGLabel(rect_recoil_hf5,"Distance from Target Center");
                   rect_recoil_dist_label->SetTextJustify(36);
                   rect_recoil_dist_label->SetMargins(0,0,0,0);
                   rect_recoil_dist_label->SetWrapLength(-1);
                   rect_recoil_hf5->AddFrame(rect_recoil_dist_label, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
                   
                   rect_recoil_dist_number = new TGNumberEntryField(rect_recoil_hf5, -1,0, TGNumberFormat::kNESReal,TGNumberFormat::kNEAPositive);
                   rect_recoil_hf5->AddFrame(rect_recoil_dist_number, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
                   rect_recoil_dist_number->Resize(UIS(60), UIS(20));
                   rect_recoil_dist_number->SetAlignment(kTextLeft);
                   
                   rect_recoil_dist_label2 = new TGLabel(rect_recoil_hf5,"mm");
                   rect_recoil_dist_label2->SetTextJustify(36);
                   rect_recoil_dist_label2->SetMargins(0,0,0,0);
                   rect_recoil_dist_label2->SetWrapLength(-1);
                   rect_recoil_hf5->AddFrame(rect_recoil_dist_label2, new TGLayoutHints(kLHintsLeft | kLHintsTop | kLHintsCenterY,UIS(2),UIS(2),UIS(2),UIS(2)));
        
           
           // buttons
           rect_recoil_hf6 = new TGHorizontalFrame(rect_recoil_gf, UIS(220), UIS(30), kFixedSize);
           rect_recoil_gf->AddFrame(rect_recoil_hf6, new TGLayoutHints(kLHintsCenterX | kLHintsTop,UIS(2),UIS(2),UIS(10),UIS(2)));
           
                   rect_recoil_apply_button = new TGTextButton(rect_recoil_hf6,"Apply");
                   rect_recoil_apply_button->SetTextJustify(36);
                   rect_recoil_apply_button->SetMargins(0,0,0,0);
                   rect_recoil_apply_button->SetWrapLength(-1);
                   rect_recoil_apply_button->Resize(UIS(75),UIS(20));
                   rect_recoil_apply_button->Connect("Clicked()","RecoilDetFrame",this,"ApplyPartCondVals(=2)");
                   rect_recoil_hf6->AddFrame(rect_recoil_apply_button, new TGLayoutHints(kLHintsTop |kLHintsExpandX|kLHintsExpandY|kLHintsFillX|kLHintsFillY,UIS(2),UIS(2),UIS(2),UIS(2)));
                   
                   rect_recoil_clear_button = new TGTextButton(rect_recoil_hf6,"Clear");
                   rect_recoil_clear_button->SetTextJustify(36);
                   rect_recoil_clear_button->SetMargins(0,0,0,0);
                   rect_recoil_clear_button->SetWrapLength(-1);
                   rect_recoil_clear_button->Resize(UIS(75),UIS(20));
                   rect_recoil_clear_button->Connect("Clicked()","RecoilDetFrame",this,"ClearForm()");
                   rect_recoil_hf6->AddFrame(rect_recoil_clear_button, new TGLayoutHints(kLHintsTop | kLHintsExpandX|kLHintsExpandY|kLHintsFillX|kLHintsFillY,UIS(2),UIS(2),UIS(2),UIS(2)));
         
}
//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void RecoilDetFrame::ApplyPartCondVals(int type){  
    vector<Double_t> PartCondInfo;
	      
    if(type==1){    //circular detector
	      if(CircDistNumber->GetNumber()==0.){
		 new ShowMessage(gClient->GetRoot(), this, (char*) "Distance to target position is Zero.\n\nDetector geometry NOT added.");
		 return;
	      }
	      Double_t tMin=ThetaMinNumber->GetNumber();
	      Double_t tMax=ThetaMaxNumber->GetNumber();
	      if((tMin>90. && tMax <90.) || (tMin<90. && tMax >90.)){
		 new ShowMessage(gClient->GetRoot(), this, (char*) "Circular detector must be perpendicular to the Z-Axis (Beam axis).\n Therefore, substanding angles below and above 90deg is not possible\n\nDetector geometry NOT added.");
		 return;
	      }
              PartCondInfo.push_back(1);    //circular
	      if(UseBeamLike->IsDown()) PartCondInfo.push_back(1);    //detect beam-like ions
	      else PartCondInfo.push_back(0);    //target-like ions
              PartCondInfo.push_back(tMin);    //theta min
              PartCondInfo.push_back(tMax);    //theta max
              PartCondInfo.push_back(min(PhiMinNumber->GetNumber(),PhiMaxNumber->GetNumber()));    //phi min
              PartCondInfo.push_back(max(PhiMinNumber->GetNumber(),PhiMaxNumber->GetNumber()));    //phi max
	      PartCondInfo.push_back(CircDistNumber->GetNumber());    //distance from target position
	      PartCondInfo.push_back(CircPosNumberX->GetNumber());    //lateral position x with respect to the beam center
	      PartCondInfo.push_back(CircPosNumberY->GetNumber());    //lateral position y with respect to the beam center
              
              mReader->ApplyPartCircCond(&PartCondInfo);
     }
     else if(type==2){  //rectangular detector
		if(rect_recoil_dist_number->GetNumber()==0.){
		  new ShowMessage(gClient->GetRoot(), this, (char*) "Distance to target position is Zero.\n\nDetector geometry NOT added.");
		  return;
		}
                PartCondInfo.push_back(2);    //rectangular
		if(UseBeamLike->IsDown()) PartCondInfo.push_back(1);    //detect beam-like ions
		else PartCondInfo.push_back(0);    //target-like ions
                PartCondInfo.push_back(rect_recoil_x1_number->GetNumber());   //X1
                PartCondInfo.push_back(rect_recoil_y1_number->GetNumber());   //Y1
                PartCondInfo.push_back(rect_recoil_x2_number->GetNumber());   //X2
                PartCondInfo.push_back(rect_recoil_y2_number->GetNumber());   //Y2
                PartCondInfo.push_back(rect_recoil_normal_theta_number->GetNumber());   //normal vector theta
                PartCondInfo.push_back(rect_recoil_normal_phi_number->GetNumber());   //normal vector phi
                PartCondInfo.push_back(rect_recoil_rot_number->GetNumber());   //rotation around normal vector
                PartCondInfo.push_back(rect_recoil_dist_number->GetNumber());   //distance from target
                
                mReader->ApplyPartRectCond(&PartCondInfo);
     }
     
//      if(mReader->GetRecoilCondInfo()->size()==0){ //first condition
//             mReader->ClearProjections();     
//      }
     mReader->GetRecoilCondInfo()->push_back(PartCondInfo);
     if(!(mReader->NeedNewProjections())){
                
      new ShowMessage(gClient->GetRoot(), this, (char*) "Projection of Ion Traces will have to be updated.");
		mReader->SetNeedNewProjections();
     }
     
     //add an empty histogram to the list of recoil detector hitpatterns
     mReader->GetRecoilHitPatHists()->push_back(NULL);
     
     //add a 1 to vector with key which axis of the HitPattern-histogram to normalize to
     mReader->GetRecoilHitPatUseWhichAxis()->push_back(1);
        
     fManager3D->SetRefresh(true);
//      ClearForm();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

RecoilDetFrame::~RecoilDetFrame(){
//     SetCleanup(kDeepCleanup);
//     Cleanup();
    delete circ_recoil_vf2;
    delete circ_recoil_action_hf;
    delete circ_recoil_theta_hf;
    delete circ_recoil_phi_hf;
    delete circ_recoil_dist_hf;
    delete circ_recoil_gf;
    delete circ_recoil_apply_button;
    delete circ_recoil_reset_button;
    delete circ_recoil_ThetaLabel;
    delete circ_recoil_PhiLabel;
    delete circ_recoil_ThetaLabel2;
    delete circ_recoil_PhiLabel2;
    delete circ_recoil_DistLabel;
    delete UseBeamLike;
    delete UseTargetLike;
//     delete trackBGroup;
    delete choose_BeamTarget_gf;
    delete rect_recoil_gf;
    delete rect_recoil_hf1;
    delete rect_recoil_hf2;
    delete rect_recoil_hf3;
    delete rect_recoil_hf4;
    delete rect_recoil_hf5;
    delete rect_recoil_hf6;
    delete rect_recoil_label;
    delete rect_recoil_x1_label;
    delete rect_recoil_y1_label;
    delete rect_recoil_x2_label;
    delete rect_recoil_y2_label;
    delete rect_recoil_normal_label;
    delete rect_recoil_normal_label2;
    delete rect_recoil_normal_label3;
    delete rect_recoil_normal_label4;
    delete rect_recoil_normal_label5;
    delete rect_recoil_normal_label6;
    delete rect_recoil_dist_label;
    delete rect_recoil_dist_label2;
    delete rect_recoil_apply_button;
    delete rect_recoil_clear_button;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void RecoilDetFrame::ClearForm(){
   ThetaMinNumber->SetNumber(0.);
   ThetaMaxNumber->SetNumber(90.);
   PhiMinNumber->SetNumber(-180.);
   PhiMaxNumber->SetNumber(179.999);
   CircDistNumber->SetNumber(0.);
   CircPosNumberX->SetNumber(0);
   CircPosNumberY->SetNumber(0);
   
   rect_recoil_x1_number->SetNumber(0);
   rect_recoil_y1_number->SetNumber(0);
   rect_recoil_x2_number->SetNumber(0);
   rect_recoil_y2_number->SetNumber(0);
   rect_recoil_normal_theta_number->SetNumber(0);
   rect_recoil_normal_phi_number->SetNumber(0);
   rect_recoil_rot_number->SetNumber(0);
   rect_recoil_dist_number->SetNumber(0);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void RecoilDetFrame::InitFriends(){
  mReader=MatrixReader::getInstance();
  sHandler = SessionHandler::getInstance();
  fManager3D = FitManager3D::getInstance();
}

