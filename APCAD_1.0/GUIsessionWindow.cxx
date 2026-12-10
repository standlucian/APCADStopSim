/// ****************************************************************
/// ** FILE: GUIsessionWindow.cxx
/// ** provides main window GUI
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#include "GUIsessionWindow.h"
#include "uiscale.h"

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

SessionWindow::SessionWindow(const TGWindow *p, const TGWindow *main) : TGTransientFrame(p,main,UIS(850),UIS(650), kFixedSize){
    
    rApp=reinterpret_cast<RootApp*>(const_cast<TGWindow*>(main));
    
    par_bar_width=UIS(220);
    cur_cont = NULL;
    
    InitFriends();
    
    thisTFrame = reinterpret_cast<TGTransientFrame*>(this);
    thisTGWindow = p;
     
    //pointer to SessionHandler's SessionInfo
    sInfo = sHandler->GetSInfoPointer();

    h_divider=new TGHorizontalFrame(this);
    this->AddFrame(h_divider, new TGLayoutHints(kLHintsExpandX|kLHintsFillX|kLHintsExpandY|kLHintsFillY,0,0,0,0));
    
    /// Shutter: Frame on the left
    shutter_frame = new TGVerticalFrame(h_divider, par_bar_width+UIS(34), kFixedWidth);      
    h_divider->AddFrame(shutter_frame, new TGLayoutHints(kLHintsLeft|kLHintsExpandY|kLHintsFillY,UIS(10),0,UIS(5),UIS(10)));

    ULong_t ucolor;        // will reflect user color changes
    gClient->GetColorByName("#727272",ucolor);
    
    // shutter
    MenuShutter = new TGShutter(shutter_frame,kSunkenFrame);

    // "Data" shutter item 
    Data_Shutter = new TGShutterItem(MenuShutter, new TGHotString("Data"),1000,kVerticalFrame);
    Data_Shutter_container = (TGCompositeFrame *)Data_Shutter->GetContainer();

        // vertical frame
        DataVFrame = new TGVerticalFrame(Data_Shutter_container,UIS(240),UIS(150),kVerticalFrame, ucolor);
        
                //data file
                datafile_gf = new TGGroupFrame(DataVFrame, new TGString("Data File"),kVerticalFrame,TGGroupFrame::GetDefaultGC()(),TGGroupFrame::GetDefaultFontStruct(),ucolor);
                DataVFrame->AddFrame(datafile_gf, new TGLayoutHints(kLHintsNormal, UIS(2),UIS(2),UIS(5),0));
                
                        datafile_hf = new TGHorizontalFrame(datafile_gf, par_bar_width-UIS(15), UIS(30), kFixedSize, ucolor);
                        datafile_gf->AddFrame(datafile_hf, new TGLayoutHints(kLHintsLeft | kLHintsCenterY | kLHintsExpandX | kLHintsExpandY, 0,0,0,0));
                        datafile_gf->SetTextColor(0xFFFFFF);
                        
                                TGCompositeFrame* datafile_cf = new TGCompositeFrame(datafile_hf, UIS(165), UIS(30), kSunkenFrame| kFixedSize, ucolor);
                                datafile_hf->AddFrame(datafile_cf);
                                        
                                        //show data filename without the path
                                        tmp_string = (*sInfo).data_file;
                                        last_pos = tmp_string.find_last_of('/');
                                        if(last_pos!=string::npos){
                                          tmp_string = tmp_string.substr(last_pos+1, tmp_string.length());
                                        }  
                                        
                                        datafile_TextLabel = new TGLabel(datafile_cf, const_cast<char*>(tmp_string.c_str()));
                                        datafile_cf->AddFrame(datafile_TextLabel, new TGLayoutHints(kLHintsExpandX|kLHintsFillX|kLHintsExpandY|kLHintsFillY,0,0,0,0));
                                        
                                datafile_button = new TGTextButton(datafile_hf, "Set");
                                datafile_hf->AddFrame(datafile_button, new TGLayoutHints(kLHintsLeft|kLHintsExpandX|kLHintsExpandY|kLHintsFillX|kLHintsFillY,UIS(5),0,UIS(3),0));
                                datafile_button->Connect("Clicked()","SessionWindow",this,"SetDataFile()");
                                datafile_button->Resize(UIS(175), UIS(40));
                
                
                //stop file
                stopfile_gf = new TGGroupFrame(DataVFrame, new TGString("Stop File"),kVerticalFrame,TGGroupFrame::GetDefaultGC()(),TGGroupFrame::GetDefaultFontStruct(),ucolor);
                DataVFrame->AddFrame(stopfile_gf, new TGLayoutHints(kLHintsNormal, UIS(2),UIS(2),0,0));
                
                        stopfile_hf = new TGHorizontalFrame(stopfile_gf, par_bar_width-UIS(15), UIS(30), kFixedSize, ucolor);
                        stopfile_gf->AddFrame(stopfile_hf, new TGLayoutHints(kLHintsCenterX | kLHintsCenterY | kLHintsExpandX | kLHintsExpandY, 0,0,0,0));
                        stopfile_gf->SetTextColor(0xFFFFFF);
                        
                                stopfile_cf = new TGCompositeFrame(stopfile_hf, UIS(165), UIS(30), kSunkenFrame| kFixedSize, ucolor);
                                stopfile_hf->AddFrame(stopfile_cf, new TGLayoutHints(kLHintsLeft| kLHintsCenterY | kLHintsExpandY, 0,0,0,0));
                                        
                                        //show stop filename without the path
                                        if((*sInfo).stop_file){
                                            tmp_string = (*sInfo).stop_file;
                                            last_pos = tmp_string.find_last_of('/');
                                            if(last_pos!=string::npos){
                                              tmp_string = tmp_string.substr(last_pos+1, tmp_string.length());
                                            }
                                        }else tmp_string = "---";
                                        
                                        stopfile_TextLabel = new TGLabel(stopfile_cf, const_cast<char*>(tmp_string.c_str()));
                                        stopfile_cf->AddFrame(stopfile_TextLabel, new TGLayoutHints(kLHintsExpandX|kLHintsFillX|kLHintsExpandY|kLHintsFillY,0,0,0,0));
                                        
                                stopfile_button = new TGTextButton(stopfile_hf, "Set");
                                stopfile_hf->AddFrame(stopfile_button, new TGLayoutHints(kLHintsLeft|kLHintsExpandX|kLHintsExpandY|kLHintsFillX|kLHintsFillY,UIS(5),0,UIS(3),0));
                                stopfile_button->Connect("Clicked()","SessionWindow",this,"SetStopFile()");
                                stopfile_button->Resize(UIS(175), UIS(40)); 
                
		//Projected stopping matrix
                proj_gf = new TGGroupFrame(DataVFrame, new TGString("Projection"),kVerticalFrame,TGGroupFrame::GetDefaultGC()(),TGGroupFrame::GetDefaultFontStruct(),ucolor);
                DataVFrame->AddFrame(proj_gf, new TGLayoutHints(kLHintsNormal, UIS(2),UIS(2),0,0));
                
                        proj_hf = new TGHorizontalFrame(proj_gf, par_bar_width-UIS(15), UIS(30), kFixedSize, ucolor);
                        proj_gf->AddFrame(proj_hf, new TGLayoutHints(kLHintsCenterX | kLHintsCenterY | kLHintsExpandX | kLHintsExpandY, 0,0,0,0));
                        proj_gf->SetTextColor(0xFFFFFF);
                        
                                proj_cf = new TGCompositeFrame(proj_hf, UIS(150), UIS(30), kSunkenFrame| kFixedSize, ucolor);
                                proj_hf->AddFrame(proj_cf, new TGLayoutHints(kLHintsLeft| kLHintsCenterY | kLHintsExpandY, 0,0,0,0));
                                        
                                        //show stop filename without the path
                                        if((*sInfo).proj_exported){
                                            tmp_string = (*sInfo).proj_file;
                                            last_pos = tmp_string.find_last_of('/');
                                            if(last_pos!=string::npos){
                                              tmp_string = tmp_string.substr(last_pos+1, tmp_string.length());
                                            }
                                        }else tmp_string = "---";
                                        
                                        proj_TextLabel = new TGLabel(proj_cf, const_cast<char*>(tmp_string.c_str()));
                                        proj_cf->AddFrame(proj_TextLabel, new TGLayoutHints(kLHintsExpandX|kLHintsFillX|kLHintsExpandY|kLHintsFillY,0,0,0,0));
                                        
                                proj_button = new TGTextButton(proj_hf, "Set");
                                proj_hf->AddFrame(proj_button, new TGLayoutHints(kLHintsLeft|kLHintsExpandX|kLHintsExpandY|kLHintsFillX|kLHintsFillY,UIS(5),0,UIS(3),0));
                                proj_button->Connect("Clicked()","SessionWindow",this,"ImportProj()");
                                proj_button->Resize(UIS(155), UIS(40)); 
                
                TGTextButton *export_button = new TGTextButton(DataVFrame,"Export Spectrum");
                DataVFrame->AddFrame(export_button, new TGLayoutHints(kLHintsCenterX | kLHintsTop | kLHintsExpandX,UIS(25),UIS(25),UIS(14),UIS(2)));
                export_button->Connect("Clicked()","SessionWindow",this,"ExportSpec()");
                export_button->Resize(UIS(200),UIS(25));
		
		TGTextButton *proj_button = new TGTextButton(DataVFrame,"Export Projection");
                DataVFrame->AddFrame(proj_button, new TGLayoutHints(kLHintsCenterX | kLHintsTop | kLHintsExpandX,UIS(25),UIS(25),UIS(14),UIS(2)));
                proj_button->Connect("Clicked()","SessionWindow",this,"ExportProj()");
                proj_button->Resize(UIS(200),UIS(25));
		
		TGTextButton *align_button = new TGTextButton(DataVFrame,"Align Spectra");
                DataVFrame->AddFrame(align_button, new TGLayoutHints(kLHintsCenterX | kLHintsTop | kLHintsExpandX,UIS(25),UIS(25),UIS(14),UIS(2)));
                align_button->Connect("Clicked()","SessionWindow",this,"AlignSpectra()");
                align_button->Resize(UIS(200),UIS(25));

        Data_Shutter_container->AddFrame(DataVFrame, new TGLayoutHints(kLHintsExpandX | kLHintsExpandY | kLHintsFillX | kLHintsFillY,UIS(2),UIS(2),UIS(2),UIS(2)));
        MenuShutter->AddItem(Data_Shutter);

   // "Detectors Setup" shutter item 
   DetSetup_Shutter = new TGShutterItem(MenuShutter, new TGHotString("Detectors Setup"),1001,kVerticalFrame);
   DetSetup_Shutter->Connect("Selected()","SessionWindow",this,"ProjectOptions()"); //opened up when clicked
   DetSetup_Shutter_container = (TGCompositeFrame *)DetSetup_Shutter->GetContainer();

        // vertical frame
        DetVFrame = new TGVerticalFrame(DetSetup_Shutter_container,UIS(242),UIS(150),kVerticalFrame,ucolor);
        DetVFrame->SetLayoutBroken(kTRUE);
        
        TGTextButton *add_recoil_det_button = new TGTextButton(DetVFrame,"Add Recoil Detectors");
        add_recoil_det_button->SetTextJustify(36);
        add_recoil_det_button->SetMargins(0,0,0,0);
        add_recoil_det_button->SetWrapLength(-1);
        DetVFrame->AddFrame(add_recoil_det_button, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
        add_recoil_det_button->MoveResize(UIS(20),UIS(15),UIS(200),UIS(25));
        add_recoil_det_button->Connect("Clicked()","SessionWindow",this,"SetRecoilCond()");
                
        TGTextButton *remove_recoil_det_button = new TGTextButton(DetVFrame,"Manage Recoil Detectors");
        remove_recoil_det_button->SetTextJustify(36);
        remove_recoil_det_button->SetMargins(0,0,0,0);
        remove_recoil_det_button->SetWrapLength(-1);
        DetVFrame->AddFrame(remove_recoil_det_button, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
        remove_recoil_det_button->MoveResize(UIS(20),UIS(50),UIS(200),UIS(25));
        remove_recoil_det_button->Connect("Clicked()","SessionWindow",this,"ManageRecoilCond()");
        
        TGTextButton *gamma_det_button = new TGTextButton(DetVFrame,"Gamma Detectors Setup");
        gamma_det_button->SetTextJustify(36);
        gamma_det_button->SetMargins(0,0,0,0);
        gamma_det_button->SetWrapLength(-1);
        DetVFrame->AddFrame(gamma_det_button, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
        gamma_det_button->MoveResize(UIS(20),UIS(85),UIS(200),UIS(25));
        gamma_det_button->Connect("Clicked()","SessionWindow",this,"SetGammaSolid()");
                
        TGTextButton *gamma_resp_button = new TGTextButton(DetVFrame,"Gamma Detector Response");
        gamma_resp_button->SetTextJustify(36);
        gamma_resp_button->SetMargins(0,0,0,0);
        gamma_resp_button->SetWrapLength(-1);
        DetVFrame->AddFrame(gamma_resp_button, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
        gamma_resp_button->MoveResize(UIS(20),UIS(120),UIS(200),UIS(25));
        gamma_resp_button->Connect("Clicked()","SessionWindow",this,"GammaResp()");
                
        TGTextButton *Project_opt_button = new TGTextButton(DetVFrame,"Trace Projection options");
        Project_opt_button->SetTextJustify(36);
        Project_opt_button->SetMargins(0,0,0,0);
        Project_opt_button->SetWrapLength(-1);
        DetVFrame->AddFrame(Project_opt_button, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
        Project_opt_button->MoveResize(UIS(20),UIS(155),UIS(200),UIS(25));
        Project_opt_button->Connect("Clicked()","SessionWindow",this,"ProjectOptions()");
                
        TGTextButton *Project_now_button = new TGTextButton(DetVFrame,"Project Ion Traces now");
        Project_now_button->SetTextJustify(36);
        Project_now_button->SetMargins(0,0,0,0);
        Project_now_button->SetWrapLength(-1);
        DetVFrame->AddFrame(Project_now_button, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
        Project_now_button->MoveResize(UIS(20),UIS(190),UIS(200),UIS(25));
        Project_now_button->Connect("Clicked()","SessionWindow",this,"ProjectAllNow()");
        
        DetSetup_Shutter_container->AddFrame(DetVFrame, new TGLayoutHints(kLHintsExpandX | kLHintsExpandY | kLHintsFillX | kLHintsFillY,UIS(2),UIS(2),UIS(2),UIS(2)));
        MenuShutter->AddItem(DetSetup_Shutter);

   // "Fit" shutter item 
   Fit_Shutter = new TGShutterItem(MenuShutter, new TGHotString("Fit"),1002,kVerticalFrame);
   Fit_Shutter->Connect("Selected()","SessionWindow",this,"Fit3D()");
   Fit_Shutter_container = (TGCompositeFrame *)Fit_Shutter->GetContainer();

        // vertical frame
        FitVFrame = new TGVerticalFrame(Fit_Shutter_container,UIS(242),UIS(150),kVerticalFrame,ucolor);
        FitVFrame->SetLayoutBroken(kTRUE);
        TGTextButton *FitBG_button = new TGTextButton(FitVFrame,"Fit Background");
        FitBG_button->SetTextJustify(36);
        FitBG_button->SetMargins(0,0,0,0);
        FitBG_button->SetWrapLength(-1);
        FitVFrame->AddFrame(FitBG_button, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
        FitBG_button->MoveResize(UIS(20),UIS(15),UIS(200),UIS(25));
        FitBG_button->Connect("Clicked()","SessionWindow",this,"FitBG()");
        
        Contaminants_button = new TGTextButton(FitVFrame,"Add Contaminants");
        Contaminants_button->SetTextJustify(36);
        Contaminants_button->SetMargins(0,0,0,0);
        Contaminants_button->SetWrapLength(-1);
        FitVFrame->AddFrame(Contaminants_button, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
        Contaminants_button->MoveResize(UIS(20),UIS(50),UIS(200),UIS(25));
        Contaminants_button->Connect("Clicked()","SessionWindow",this,"SetContaminants()");        
        
        Remove_Contaminants_button = new TGTextButton(FitVFrame,"Remove Contaminants");
        Remove_Contaminants_button->SetTextJustify(36);
        Remove_Contaminants_button->SetMargins(0,0,0,0);
        Remove_Contaminants_button->SetWrapLength(-1);
        FitVFrame->AddFrame(Remove_Contaminants_button, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
        Remove_Contaminants_button->MoveResize(UIS(20),UIS(85),UIS(200),UIS(25));
        Remove_Contaminants_button->Connect("Clicked()","SessionWindow",this,"RemoveContaminants()");   
        
        FitRegions_button = new TGTextButton(FitVFrame,"Set Fit Regions");
        FitRegions_button->SetTextJustify(36);
        FitRegions_button->SetMargins(0,0,0,0);
        FitRegions_button->SetWrapLength(-1);
        FitVFrame->AddFrame(FitRegions_button, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
        FitRegions_button->MoveResize(UIS(20),UIS(120),UIS(200),UIS(25));
        FitRegions_button->Connect("Clicked()","SessionWindow",this,"SetFitRegions()");       
        
        Feeder_button = new TGTextButton(FitVFrame,"Set Feeding");
        Feeder_button->SetTextJustify(36);
        Feeder_button->SetMargins(0,0,0,0);
        Feeder_button->SetWrapLength(-1);
        FitVFrame->AddFrame(Feeder_button, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
        Feeder_button->MoveResize(UIS(20),UIS(155),UIS(200),UIS(25));
        Feeder_button->Connect("Clicked()","SessionWindow",this,"SetFeeders()");
        
        call_exclude_button = new TGTextButton(FitVFrame,"Exclude Polar Angles");
        call_exclude_button->SetTextJustify(36);
        call_exclude_button->SetMargins(0,0,0,0);
        call_exclude_button->SetWrapLength(-1);
        FitVFrame->AddFrame(call_exclude_button, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
        call_exclude_button->MoveResize(UIS(20),UIS(190),UIS(200),UIS(25));
        call_exclude_button->Connect("Clicked()","SessionWindow",this,"ExcludePolarAngles()");
        
        fit_settings_button = new TGTextButton(FitVFrame,"Fit Settings");
        fit_settings_button->SetTextJustify(36);
        fit_settings_button->SetMargins(0,0,0,0);
        fit_settings_button->SetWrapLength(-1);
        FitVFrame->AddFrame(fit_settings_button, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
        fit_settings_button->MoveResize(UIS(20),UIS(225),UIS(200),UIS(25));
        fit_settings_button->Connect("Clicked()","SessionWindow",this,"SetupFit()");
        
        performfit_button = new TGTextButton(FitVFrame,"Perform Fit");
        performfit_button->SetTextJustify(36);
        performfit_button->SetMargins(0,0,0,0);
        performfit_button->SetWrapLength(-1);
        FitVFrame->AddFrame(performfit_button, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
        performfit_button->MoveResize(UIS(20),UIS(260),UIS(200),UIS(35));
        performfit_button->Connect("Clicked()","SessionWindow",this,"Fit3D()");
        
        Fit_Shutter_container->AddFrame(FitVFrame, new TGLayoutHints(kLHintsExpandX | kLHintsExpandY | kLHintsFillX | kLHintsFillY,UIS(2),UIS(2),UIS(2),UIS(2)));
        MenuShutter->AddItem(Fit_Shutter);
        
   // "Plot" shutter item 
   Plot_Shutter = new TGShutterItem(MenuShutter, new TGHotString("Plot"),1004,kVerticalFrame);
   Plot_Shutter->Connect("Selected()","SessionWindow",this,"PlotSingleAngle()");
   Plot_Shutter_container = (TGCompositeFrame *)Plot_Shutter->GetContainer();
        
        // vertical frame
        PlotVFrame = new TGVerticalFrame(Plot_Shutter_container,UIS(242),UIS(150),kVerticalFrame,ucolor);
        PlotVFrame->SetLayoutBroken(kTRUE);
	int ButtonCount=0;
        
        TGTextButton *plot_single_button = new TGTextButton(PlotVFrame,"Plot Single Angle Spectrum");
        plot_single_button->SetTextJustify(36);
        plot_single_button->SetMargins(0,0,0,0);
        plot_single_button->SetWrapLength(-1);
        PlotVFrame->AddFrame(plot_single_button, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
        plot_single_button->MoveResize(UIS(20),15+(ButtonCount++)*35,UIS(200),UIS(25));
        plot_single_button->Connect("Clicked()","SessionWindow",this,"PlotSingleAngle()");
        
        TGTextButton *plot_3D_button = new TGTextButton(PlotVFrame,"Plot 3D Spectrum");
        plot_3D_button->SetTextJustify(36);
        plot_3D_button->SetMargins(0,0,0,0);
        plot_3D_button->SetWrapLength(-1);
        PlotVFrame->AddFrame(plot_3D_button, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
        plot_3D_button->MoveResize(UIS(20),15+(ButtonCount++)*35,UIS(200),UIS(25));
        plot_3D_button->Connect("Clicked()","SessionWindow",this,"Plot3DSpec()");
        
        TGTextButton *plot_AngDist_button = new TGTextButton(PlotVFrame,"Plot Angular Distributions");
        plot_AngDist_button->SetTextJustify(36);
        plot_AngDist_button->SetMargins(0,0,0,0);
        plot_AngDist_button->SetWrapLength(-1);
        PlotVFrame->AddFrame(plot_AngDist_button, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
        plot_AngDist_button->MoveResize(UIS(20),15+(ButtonCount++)*35,UIS(200),UIS(25));
        plot_AngDist_button->Connect("Clicked()","SessionWindow",this,"PlotAngularDist()");
        
        TGTextButton *plot_stop_button = new TGTextButton(PlotVFrame,"Plot Stopping Matrix");
        plot_stop_button->SetTextJustify(36);
        plot_stop_button->SetMargins(0,0,0,0);
        plot_stop_button->SetWrapLength(-1);
        PlotVFrame->AddFrame(plot_stop_button, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
        plot_stop_button->MoveResize(UIS(20),15+(ButtonCount++)*35,UIS(200),UIS(25));
        plot_stop_button->Connect("Clicked()","SessionWindow",this,"PlotStoppingMat()");
        
        TGTextButton *plot_shift_button = new TGTextButton(PlotVFrame,"Plot projected Stopping Matrix");
        plot_shift_button->SetTextJustify(36);
        plot_shift_button->SetMargins(0,0,0,0);
        plot_shift_button->SetWrapLength(-1);
        PlotVFrame->AddFrame(plot_shift_button, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
        plot_shift_button->MoveResize(UIS(20),15+(ButtonCount++)*35,UIS(200),UIS(25));
        plot_shift_button->Connect("Clicked()","SessionWindow",this,"PlotProjection()");
        
        TGTextButton *plot_xsec_button = new TGTextButton(PlotVFrame,"Plot excitation cross-section");
        plot_xsec_button->SetTextJustify(36);
        plot_xsec_button->SetMargins(0,0,0,0);
        plot_xsec_button->SetWrapLength(-1);
        PlotVFrame->AddFrame(plot_xsec_button, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
        plot_xsec_button->MoveResize(UIS(20),15+(ButtonCount++)*35,UIS(200),UIS(25));
        plot_xsec_button->Connect("Clicked()","SessionWindow",this,"PlotXSection()");
	
        TGTextButton *plot_dEdx_button = new TGTextButton(PlotVFrame,"Plot Stopping-Powers");
        plot_dEdx_button->SetTextJustify(36);
        plot_dEdx_button->SetMargins(0,0,0,0);
        plot_dEdx_button->SetWrapLength(-1);
        PlotVFrame->AddFrame(plot_dEdx_button, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
        plot_dEdx_button->MoveResize(UIS(20),15+(ButtonCount++)*35,UIS(200),UIS(25));
        plot_dEdx_button->Connect("Clicked()","SessionWindow",this,"PlotDEDXHist()");
        
        TGTextButton *plot_geom_button = new TGTextButton(PlotVFrame,"Plot Setup Geometry");
        plot_geom_button->SetTextJustify(36);
        plot_geom_button->SetMargins(0,0,0,0);
        plot_geom_button->SetWrapLength(-1);
        PlotVFrame->AddFrame(plot_geom_button, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
        plot_geom_button->MoveResize(UIS(20),15+(ButtonCount++)*35,UIS(200),UIS(25));
        plot_geom_button->Connect("Clicked()","SessionWindow",this,"PlotGeometry()");
	
	TGTextButton *plot_layer_button = new TGTextButton(PlotVFrame,"Plot Target Layer Distribution");
        plot_layer_button->SetTextJustify(36);
        plot_layer_button->SetMargins(0,0,0,0);
        plot_layer_button->SetWrapLength(-1);
        PlotVFrame->AddFrame(plot_layer_button, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
        plot_layer_button->MoveResize(UIS(20),15+(ButtonCount++)*35,UIS(200),UIS(25));
        plot_layer_button->Connect("Clicked()","SessionWindow",this,"PlotLayerDist()");
	
	TGTextButton *plot_P2P4_button = new TGTextButton(PlotVFrame,"Plot Legendre Polynomials");
        plot_P2P4_button->SetTextJustify(36);
        plot_P2P4_button->SetMargins(0,0,0,0);
        plot_P2P4_button->SetWrapLength(-1);
        PlotVFrame->AddFrame(plot_P2P4_button, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
        plot_P2P4_button->MoveResize(UIS(20),15+(ButtonCount++)*35,UIS(200),UIS(25));
        plot_P2P4_button->Connect("Clicked()","SessionWindow",this,"PlotP2P4Dist()");
        
        TGTextButton *plot_decay_button = new TGTextButton(PlotVFrame,"Plot Decay Function");
        plot_decay_button->SetTextJustify(36);
        plot_decay_button->SetMargins(0,0,0,0);
        plot_decay_button->SetWrapLength(-1);
        PlotVFrame->AddFrame(plot_decay_button, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
        plot_decay_button->MoveResize(UIS(20),15+(ButtonCount++)*35,UIS(200),UIS(25));
        plot_decay_button->Connect("Clicked()","SessionWindow",this,"PlotDecayFunc()");
        
        TGTextButton *plot_shiftdist_button = new TGTextButton(PlotVFrame,"Plot Doppler-Shift Distribution");
        plot_shiftdist_button->SetTextJustify(36);
        plot_shiftdist_button->SetMargins(0,0,0,0);
        plot_shiftdist_button->SetWrapLength(-1);
        PlotVFrame->AddFrame(plot_shiftdist_button, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
        plot_shiftdist_button->MoveResize(UIS(20),15+(ButtonCount++)*35,UIS(200),UIS(25));
        plot_shiftdist_button->Connect("Clicked()","SessionWindow",this,"PlotShiftDist()");
        
        TGTextButton *plot_hitDist_button = new TGTextButton(PlotVFrame,"Plot particle hit-pattern");
        plot_hitDist_button->SetTextJustify(36);
        plot_hitDist_button->SetMargins(0,0,0,0);
        plot_hitDist_button->SetWrapLength(-1);
        PlotVFrame->AddFrame(plot_hitDist_button, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
        plot_hitDist_button->MoveResize(UIS(20),15+(ButtonCount++)*35,UIS(200),UIS(25));
        plot_hitDist_button->Connect("Clicked()","SessionWindow",this,"PlotHitPatHist()");
        
        Plot_Shutter_container->AddFrame(PlotVFrame, new TGLayoutHints(kLHintsExpandX | kLHintsExpandY | kLHintsFillX | kLHintsFillY,UIS(2),UIS(2),UIS(2),UIS(2)));
        MenuShutter->AddItem(Plot_Shutter);

    MenuShutter->SetSelectedItem(Data_Shutter);
    MenuShutter->Resize(par_bar_width+UIS(30),UIS(544));
  
    shutter_frame->AddFrame(MenuShutter, new TGLayoutHints(kLHintsExpandX | kLHintsExpandY | kLHintsFillX | kLHintsFillY,UIS(2),UIS(2),UIS(8),UIS(2)));
   // MenuShutter->MoveResize(UIS(5),UIS(101),par_bar_width+UIS(30),UIS(544));
     
    /// Action Frame: right part of the window where fits, plots, etc are set up and shown
    container = new TGCompositeFrame(h_divider, UIS(200), UIS(200),kSunkenFrame);
    h_divider->AddFrame(container, new TGLayoutHints(kLHintsExpandX | kLHintsExpandY | kLHintsFillY | kLHintsFillX,UIS(5),UIS(5),UIS(13),UIS(11)));

  //show information on startup
  D3DInfo();
 
  // position relative to the parent's window
  CenterOnParent(kTRUE, TGTransientFrame::kTopRight);  
    
  SetWindowName("APCAD");
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

SessionWindow::~SessionWindow(){

  //close current window content
  if(cur_cont){
    container->RemoveFrame(*cur_cont);
    delete *cur_cont;
  }
    
  if(MatrixReader::fReader) delete MatrixReader::getInstance();
  if(FitManager3D::fFitter) delete FitManager3D::getInstance();
  if(DecayHandler::fDecayer) delete DecayHandler::getInstance();
  
  SetCleanup(kDeepCleanup);
  Cleanup();
  rApp->SesWinExternalClose();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void SessionWindow::InitFriends(){
  mReader=MatrixReader::getInstance();
  sHandler = SessionHandler::getInstance();
  fManager3D = FitManager3D::getInstance();
  decayer = DecayHandler::getInstance();
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void SessionWindow::D3DInfo(){   
  
  if(cur_cont){
    container->RemoveFrame(*cur_cont);
    delete *cur_cont;
  }
  
  info = new  TGVerticalFrame(container);
  container->AddFrame(info, new TGLayoutHints(kLHintsExpandX | kLHintsCenterY | kLHintsFillX, 0,0,0,0));
  cur_cont = &info;
  
        info_Text = new TGLabel(info, "A nalysis\nP rogram for\nC ontinuous\nA ngle\nD SAM");
	info_Text->SetTextFont(fClient->GetFont(UIFont("-*-courier-bold-r-*-*-22-*-*-*-*-*-*-*"))->GetFontStruct());
	info_Text->SetTextColor(0x700000);
        info->AddFrame(info_Text, new TGLayoutHints(kLHintsCenterX|kLHintsCenterY,0,0,0,UIS(10)));
	
	
        info_Text2 = new TGLabel(info, "Version 1.0, 2016");
	info_Text2->SetTextFont(fClient->GetFont(UIFont("-*-*-bold-*-*-*-*-*-*-*-*-*-*-*"))->GetFontStruct());
        info_Text2->SetTextJustify(kTextCenterX);
	info->AddFrame(info_Text2, new TGLayoutHints(kLHintsCenterX|kLHintsCenterY,0,0,UIS(10),0)); 
	
	info_Text3 = new TGLabel(info, "written by Christian Stahl");
        info_Text3->SetTextJustify(kTextCenterX);
	info->AddFrame(info_Text3, new TGLayoutHints(kLHintsCenterX|kLHintsCenterY,0,0,UIS(10),0));
	
	info_Text4 = new TGLabel(info, "Institute for nuclear physics");
        info_Text4->SetTextJustify(kTextCenterX);
	info->AddFrame(info_Text4, new TGLayoutHints(kLHintsCenterX|kLHintsCenterY,0,0,0,0));
	info_Text5 = new TGLabel(info, "Technical University of Darmstadt, Germany");
        info_Text5->SetTextJustify(kTextCenterX);
	info->AddFrame(info_Text5, new TGLayoutHints(kLHintsCenterX|kLHintsCenterY,0,0,0,0));
	info_Text6 = new TGLabel(info, "stahl@ikp.tu-darmstadt.de");
        info_Text6->SetTextJustify(kTextCenterX);
	info->AddFrame(info_Text6, new TGLayoutHints(kLHintsCenterX|kLHintsCenterY,0,0,UIS(5),0));
  
  MapSubwindows();  
  Layout();
  MapWindow();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void SessionWindow::SetDataFile(){  
  
  if(cur_cont){
    container->RemoveFrame(*cur_cont);
    delete *cur_cont;
  }
  
  LoadData = new LoadDataFrame(container);
  cur_cont=reinterpret_cast<TGVerticalFrame**>(&LoadData);
    
  MapSubwindows();  
  Layout();
  MapWindow();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void SessionWindow::SetStopFile(){
  if(!decayer) decayer = DecayHandler::getInstance();
  
  const char *filetypes[] = { "ROOT files",    "*.root",
                              "All files",     "*",
                              0,               0 };
  TGFileInfo fi;
  fi.fFileTypes = filetypes;
  fi.fIniDir    = StrDup(sHandler->GetCWD());
  new TGFileDialog(fClient->GetRoot(), this, kFDOpen, &fi);
  if(fi.fFilename){
      sprintf((*sInfo).stop_file, "%s", fi.fFilename);
  }else return;
  
  //read new stop-file
  if(!mReader->read((*sInfo).stop_file)) return; //don't do anyting if stop-file wasn't read successfully
    
  //create a dummy-projection
  mReader->ProjectDummy();
  
  MapWindow();
  Layout();
  MapSubwindows();
  
  cout << "** Stop File set to '" << fi.fFilename << "'" << endl;
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void SessionWindow::ExportSpec(){
    fManager3D->ExportFit();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void SessionWindow::ExportProj(){
    mReader->ExportProjections();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void SessionWindow::ImportProj(){
   const char *filetypes[] = { "Projections",    "*.proj",
                                        "All files",     "*",
                                        0,               0 };
            TGFileInfo fi;
            fi.fFileTypes = filetypes;
            fi.fIniDir    = StrDup(sHandler->GetCWD());
            new TGFileDialog(gClient->GetRoot(), this, kFDOpen, &fi);
            if(fi.fFilename){
              mReader->ImportProjections(const_cast<char *>(fi.fFilename)); 
            }
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void SessionWindow::SetProjText(string name){
  if(name.find_last_of('/')!=string::npos){
          proj_TextLabel->SetText(const_cast<char*>(name.substr(name.find_last_of('/')+1, name.length()).c_str()));
  }else proj_TextLabel->SetText(const_cast<char*>(name.c_str()));
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void SessionWindow::SetStopText(string name){
  if(name.find_last_of('/')!=string::npos){
          stopfile_TextLabel->SetText(const_cast<char*>(name.substr(name.find_last_of('/')+1, name.length()).c_str()));
  }else stopfile_TextLabel->SetText(const_cast<char*>(name.c_str()));
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void SessionWindow::AlignSpectra(){
  if(cur_cont){
    container->RemoveFrame(*cur_cont);
    delete *cur_cont;
  }
  
  AlignSpec = new AlignSpecFrame(container);
  cur_cont=reinterpret_cast<TGVerticalFrame**>(&AlignSpec);
    
  MapSubwindows();  
  Layout();
  MapWindow();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void SessionWindow::SetGammaSolid(){
 if(cur_cont){
    container->RemoveFrame(*cur_cont);
    delete *cur_cont;
  }
  
  GammaDet = new GammaDetFrame(container);
  cur_cont=reinterpret_cast<TGVerticalFrame**>(&GammaDet);
  
  MapSubwindows();  
  Layout();
  MapWindow();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void SessionWindow::SetRecoilCond(){
  if(cur_cont){
    container->RemoveFrame(*cur_cont);
    delete *cur_cont;
  }
  
  RecoilDet = new RecoilDetFrame(container);
  cur_cont=reinterpret_cast<TGVerticalFrame**>(&RecoilDet);
    
  MapSubwindows();  
  Layout();
  MapWindow();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void SessionWindow::ManageRecoilCond(){
  if(cur_cont){
    container->RemoveFrame(*cur_cont);
    delete *cur_cont;
  }
  
  ManageRecoilDet = new ManageRecoilDetFrame(container);
  cur_cont=reinterpret_cast<TGVerticalFrame**>(&ManageRecoilDet);
    
  MapSubwindows();  
  Layout();
  MapWindow();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void SessionWindow::ProjectOptions(){
  if(cur_cont){
    container->RemoveFrame(*cur_cont);
    delete *cur_cont;
  }
  
  ProjectOpt = new ProjectOptionsFrame(container);
  cur_cont=reinterpret_cast<TGVerticalFrame**>(&ProjectOpt);
    
  MapSubwindows();  
  Layout();
  MapWindow();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void SessionWindow::ProjectAllNow(){
  mReader->DoAllProjections();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void SessionWindow::SetupFit(){
  if(cur_cont){
    container->RemoveFrame(*cur_cont);
    delete *cur_cont;
  }
  
  FitSetup = new FitSetupFrame(container);
  cur_cont=reinterpret_cast<TGVerticalFrame**>(&FitSetup);
    
  MapSubwindows();  
  Layout();
  MapWindow();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void SessionWindow::Fit3D(){
  
  if(mReader->GetProjections()==NULL){
    D3DInfo();
    return;
  }
  
  if(cur_cont){
    container->RemoveFrame(*cur_cont);
    delete *cur_cont;
  }
  
  //the FitFrame object needs a pointer to this classes TGWindow object to create own popup's
  FitF = new FitFrame(thisTGWindow, container);
  cur_cont=reinterpret_cast<TGVerticalFrame**>(&FitF);
    
  MapSubwindows();  
  Layout();
  MapWindow();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void SessionWindow::FitBG(){
  if(cur_cont){
    container->RemoveFrame(*cur_cont);
    delete *cur_cont;
  }
  
  BGfit = new BGfitFrame(container);
  cur_cont=reinterpret_cast<TGVerticalFrame**>(&BGfit);
    
  MapSubwindows();  
  Layout();
  MapWindow();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void SessionWindow::GammaResp(){
  if(cur_cont){
    container->RemoveFrame(*cur_cont);
    delete *cur_cont;
  }
  
  ResponseFunc = new ResponseFuncFrame(container);
  cur_cont=reinterpret_cast<TGVerticalFrame**>(&ResponseFunc);
    
  MapSubwindows();  
  Layout();
  MapWindow();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void SessionWindow::PlotSingleAngle(){
  if(cur_cont){
    container->RemoveFrame(*cur_cont);
    delete *cur_cont;
  }
  
  PlotSingle = new PlotSingleFrame(container);
  cur_cont=reinterpret_cast<TGVerticalFrame**>(&PlotSingle);
    
  MapSubwindows();  
  Layout();
  MapWindow();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void SessionWindow::SetContaminants(){
  if(cur_cont){
    container->RemoveFrame(*cur_cont);
    delete *cur_cont;
  }
  
  AddCont = new AddContFrame(container);
  cur_cont=reinterpret_cast<TGVerticalFrame**>(&AddCont);
    
  MapSubwindows();  
  Layout();
  MapWindow();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void SessionWindow::SetFeeders(){
  if(cur_cont){
    container->RemoveFrame(*cur_cont);
    delete *cur_cont;
  }
  
  SetFeeding = new SetFeedingFrame(container);
  cur_cont=reinterpret_cast<TGVerticalFrame**>(&SetFeeding);
    
  MapSubwindows();  
  Layout();
  MapWindow();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void SessionWindow::ExcludePolarAngles(){
  if(cur_cont){
    container->RemoveFrame(*cur_cont);
    delete *cur_cont;
  }
  
  ExcludeAngles = new ExcludeAnglesFrame(container);
  cur_cont=reinterpret_cast<TGVerticalFrame**>(&ExcludeAngles);
    
  MapSubwindows();  
  Layout();
  MapWindow();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void SessionWindow::SetFitRegions(){
  if(cur_cont){
    container->RemoveFrame(*cur_cont);
    delete *cur_cont;
  }
  
  FitRegions = new FitRegionsFrame(container);
  cur_cont=reinterpret_cast<TGVerticalFrame**>(&FitRegions);
    
  MapSubwindows();  
  Layout();
  MapWindow();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void SessionWindow::RemoveContaminants(){
  if(cur_cont){
    container->RemoveFrame(*cur_cont);
    delete *cur_cont;
  }
  
  RemoveCont = new RemoveContFrame(container);
  cur_cont=reinterpret_cast<TGVerticalFrame**>(&RemoveCont);
    
  MapSubwindows();  
  Layout();
  MapWindow();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void SessionWindow::Plot3DSpec(){
  if(cur_cont){
    container->RemoveFrame(*cur_cont);
    delete *cur_cont;
  }
  
  Plot3D = new Plot3DFrame(container);
  cur_cont=reinterpret_cast<TGVerticalFrame**>(&Plot3D);
    
  MapSubwindows();  
  Layout();
  MapWindow();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void SessionWindow::PlotAngularDist(){
  if(cur_cont){
    container->RemoveFrame(*cur_cont);
    delete *cur_cont;
  }
  
  PlotAngDist = new PlotAngDistFrame(container);
  cur_cont=reinterpret_cast<TGVerticalFrame**>(&PlotAngDist);
    
  MapSubwindows();  
  Layout();
  MapWindow();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void SessionWindow::PlotDecayFunc(){
  if(cur_cont){
    container->RemoveFrame(*cur_cont);
    delete *cur_cont;
  }
  
  PlotDFunc = new PlotDFuncFrame(container);
  cur_cont=reinterpret_cast<TGVerticalFrame**>(&PlotDFunc);
    
  MapSubwindows();  
  Layout();
  MapWindow();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void SessionWindow::PlotProjection(){
  if(cur_cont){
    container->RemoveFrame(*cur_cont);
    delete *cur_cont;
  }
  
  PlotProj = new PlotProjFrame(container);
  cur_cont=reinterpret_cast<TGVerticalFrame**>(&PlotProj);
    
  MapSubwindows();  
  Layout();
  MapWindow();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void SessionWindow::PlotStoppingMat(){
  if(cur_cont){
    container->RemoveFrame(*cur_cont);
    delete *cur_cont;
  }
  
  PlotStopmat = new PlotStopmatFrame(container);
  cur_cont=reinterpret_cast<TGVerticalFrame**>(&PlotStopmat);
    
  MapSubwindows();  
  Layout();
  MapWindow();
}
//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void SessionWindow::PlotXSection(){
  
  //check if stop-file available and cross-section info is in the stop-file
  bool HaveXSec=true;
    
  if((*sInfo).stop_file && string((*sInfo).stop_file)!="---"){	  
	  TFile *xsecfile = new TFile((*sInfo).stop_file, "READ");
	  TDirectory *xsec_dir = xsecfile->GetDirectory("Cross sections/");
	  TList* keyList = xsec_dir->GetListOfKeys();
	  
	  if(keyList->GetSize()==0){	//No histograms (objects) in cross-section folder
// 	    new ShowMessage(gClient->GetRoot(), container, (char*) "No cross-section histograms in the Stop-File!");
	    HaveXSec=false;
	  }
  }else{
    HaveXSec=false;
//     new ShowMessage(gClient->GetRoot(), container, (char*) "Not available without Stop-File specified");
  }
  /*
  if(!HaveXSec){	
      return;    
  }
  */
  
  
  if(cur_cont){
    container->RemoveFrame(*cur_cont);
    delete *cur_cont;
  }
  
  PlotXSec = new PlotXSecFrame(container, HaveXSec);
  cur_cont=reinterpret_cast<TGVerticalFrame**>(&PlotXSec);
    
  MapSubwindows();  
  Layout();
  MapWindow();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void SessionWindow::PlotGeometry(){
  if(cur_cont){
    container->RemoveFrame(*cur_cont);
    delete *cur_cont;
  }
  
  PlotGeo = new GeometryFrame(container);
  cur_cont=reinterpret_cast<TGVerticalFrame**>(&PlotGeo);
    
  MapSubwindows();  
  Layout();
  MapWindow();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void SessionWindow::PlotP2P4Dist(){
  if(cur_cont){
    container->RemoveFrame(*cur_cont);
    delete *cur_cont;
  }
  
  PlotP2P4 = new PlotP2P4Frame(container);
  cur_cont=reinterpret_cast<TGVerticalFrame**>(&PlotP2P4);
    
  MapSubwindows();  
  Layout();
  MapWindow();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void SessionWindow::PlotHitPatHist(){
  if(cur_cont){
    container->RemoveFrame(*cur_cont);
    delete *cur_cont;
  }
  
  PlotHitPat = new PlotHitPatFrame(container);
  cur_cont=reinterpret_cast<TGVerticalFrame**>(&PlotHitPat);
    
  MapSubwindows();  
  Layout();
  MapWindow();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void SessionWindow::PlotDEDXHist(){
  if(cur_cont){
    container->RemoveFrame(*cur_cont);
    delete *cur_cont;
  }
  
  PlotDEDX = new PlotDEDXFrame(container);
  cur_cont=reinterpret_cast<TGVerticalFrame**>(&PlotDEDX);
    
  MapSubwindows();  
  Layout();
  MapWindow();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void SessionWindow::PlotLayerDist(){
  if(cur_cont){
    container->RemoveFrame(*cur_cont);
    delete *cur_cont;
  }
  
  PlotLayer = new PlotTargetLayerFrame(container);
  cur_cont=reinterpret_cast<TGVerticalFrame**>(&PlotLayer);
    
  MapSubwindows();  
  Layout();
  MapWindow();
}


//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void SessionWindow::PlotShiftDist(){
   if(cur_cont){
    container->RemoveFrame(*cur_cont);
    delete *cur_cont;
  }
  
  PlotShift = new PlotShiftDistFrame(container);
  cur_cont=reinterpret_cast<TGVerticalFrame**>(&PlotShift);
    
  MapSubwindows();  
  Layout();
  MapWindow();

}
