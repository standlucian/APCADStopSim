/// ****************************************************************
/// ** FILE: GUIgeometry.cxx
/// ** provides GUI for displaying the experimental setup
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#include "GUIgeometry.h"
#include "uiscale.h"

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

GeometryFrame::GeometryFrame(TGCompositeFrame* cont) : TGVerticalFrame(cont){
    
  InitFriends();
//   gStyle->SetCanvasPreferGL(1);
  
  PI=4*atan2(1,1)/180; //to transform from degree to rad
  
  //find out how large the 'world volume' (= the "lab") must be
  Double_t MaxDist=0.;
  Double_t radGamDet;
  Double_t distGamDet;
  Double_t phiGamDet;
  Double_t r;
  
  GamDetCounter=0;
  TraceCounter=0;
  
    //find most distant point of the particle detectors
    for(vector<vector<Double_t> >::iterator i=mReader->GetRecoilCondInfo()->begin(); i<mReader->GetRecoilCondInfo()->end(); i++){
  
	  if((*i)[0]==1){   //circular detector
		r=max(abs((*i)[6]/cos((*i)[2]*PI)), abs((*i)[6]/cos((*i)[3]*PI)));
		if(r>MaxDist) MaxDist=r;
	  }else{	//rectangular detector
    		r=sqrt((max((*i)[2],(*i)[3])*max((*i)[2],(*i)[3])) + (max((*i)[4],(*i)[5])*max((*i)[4],(*i)[5])) +((*i)[9]*(*i)[9]));
		if(r>MaxDist) MaxDist=r;
	  }
     }
     
     //find most distant point of the gamma detectors
     if(mReader->GetGammaType()==0){//Full Ge
       for(int th=0; th<fManager3D->GetThetaBins(); th++){
	  if(mReader->GetGammaSolidInfoAdd(th)->size()==0){  //standard detector
	      distGamDet=150.;
	      if(distGamDet*1.1>MaxDist) MaxDist=distGamDet*1.1;
	  }else for(int det=0; det<int(mReader->GetGammaSolidInfoAdd(th)->size()/3); det++){
	      distGamDet=(*(mReader->GetGammaSolidInfoAdd(th)))[3*det+2];
	      if(distGamDet*1.1>MaxDist) MaxDist=distGamDet*1.1;
	  }
	}
     }else if(mReader->GetGammaType()==1){ //Circular Det
	//loop over all detectors
	for(int th=0; th<fManager3D->GetThetaBins(); th++){
	  if(mReader->GetGammaSolidInfoAdd(th)->size()==0){  //standard detector
	      radGamDet=40.;
	      distGamDet=150.;
	      r=sqrt((radGamDet*radGamDet) + ((distGamDet+3*radGamDet)*(distGamDet+3*radGamDet)));
	      if(r>MaxDist) MaxDist=r;
	  }else for(int det=0; det<int(mReader->GetGammaSolidInfoAdd(th)->size()/3); det++){
	      radGamDet=(*(mReader->GetGammaSolidInfoAdd(th)))[3*det];
	      distGamDet=(*(mReader->GetGammaSolidInfoAdd(th)))[3*det+1];
	      r=sqrt((radGamDet*radGamDet) + ((distGamDet+3*radGamDet)*(distGamDet+3*radGamDet)));
	      if(r>MaxDist) MaxDist=r;
	  }
	}
     }

  
  WorldSize=MaxDist*1.05;
  zAxisR=WorldSize/800.;
   
  cont->AddFrame(this, new TGLayoutHints(kLHintsExpandX | kLHintsExpandY | kLHintsFillY | kLHintsFillX, 0,0,0,0));
  
     geom_embcanvas = new TRootEmbeddedCanvas("Setup-Geometry",this, UIS(200),UIS(400)); 
     AddFrame(geom_embcanvas, new TGLayoutHints(kLHintsExpandX|kLHintsFillX|kLHintsExpandY|kLHintsTop,0,0,0,0));
        
     geom_canvas = geom_embcanvas->GetCanvas();
     geom_canvas->SetBorderMode(0);
     
     geoManager = new TGeoManager("world", "world volume");
     
     //my default material
     TGeoMaterial *mat = new TGeoMaterial("Vacuum",0,0,0);
     med = new TGeoMedium("Vacuum",1,mat);
     WorldMed = new TGeoMedium("Vacuum",1,mat);

     //World volume
     WorldVol = geoManager->MakeBox("Top",WorldMed,WorldSize,WorldSize,WorldSize);
     geoManager->SetTopVolume(WorldVol); 
     WorldVol->SetLineColor(kBlack);
     WorldVol->SetTransparency(1.);
     geoManager->SetTopVisible(kFALSE);
     
      
     //X-Axis arrow
     TGeoRotation XaxisRotYMat("XaxisYRot",0,0,0);
     XaxisRotYMat.RotateY(90.);
     
     TGeoVolume* XaxisTube = geoManager->MakeTube("xaxisT", med, 0,zAxisR,WorldSize*0.1);
     XaxisTube->SetLineColor(kRed);
     
     TGeoTranslation aXTtrans(0,0,0.1*WorldSize);
     
     TGeoHMatrix* XaxisTransform = new TGeoHMatrix;
     (*XaxisTransform) = XaxisRotYMat*aXTtrans;
     
     WorldVol->AddNode(XaxisTube,1,XaxisTransform);
     
     
     TGeoVolume* XaxisHead = geoManager->MakeCone("xaxisC", med, 0.015*WorldSize, 0, 4*zAxisR, 0, 0);
     XaxisHead->SetLineColor(kRed);
     
     TGeoTranslation aXCtrans(0,0,0.2*WorldSize);
     
     TGeoHMatrix* XaxisHeadTransform = new TGeoHMatrix;
     (*XaxisHeadTransform) = XaxisRotYMat*aXCtrans;
     
     WorldVol->AddNode(XaxisHead,1,XaxisHeadTransform);
      
     //Y-Axis arrow
     TGeoRotation YaxisRotXMat("YaxisXRot",0,0,0);
     YaxisRotXMat.RotateX(-90.);
     
     TGeoVolume* YaxisTube = geoManager->MakeTube("yaxisT", med, 0,zAxisR,WorldSize*0.1);
     YaxisTube->SetLineColor(kGreen);
     
     TGeoTranslation aYTtrans(0,0,0.1*WorldSize);
     
     TGeoHMatrix* YaxisTransform = new TGeoHMatrix;
     (*YaxisTransform) = YaxisRotXMat*aYTtrans;
     
     WorldVol->AddNode(YaxisTube,1,YaxisTransform);
     
     
     TGeoVolume* YaxisHead = geoManager->MakeCone("yaxisC", med, 0.015*WorldSize, 0, 4*zAxisR, 0, 0);
     YaxisHead->SetLineColor(kGreen);
     
     TGeoTranslation aYCtrans(0,0,0.2*WorldSize);
     
     TGeoHMatrix* YaxisHeadTransform = new TGeoHMatrix;
     (*YaxisHeadTransform) = YaxisRotXMat*aYCtrans;
     
     WorldVol->AddNode(YaxisHead,1,YaxisHeadTransform);
     
     //Z-Axis arrow
     TGeoVolume* ZaxisTube = geoManager->MakeTube("zaxisT", med, 0,zAxisR,WorldSize*0.1);
     ZaxisTube->SetLineColor(kBlue);
     TGeoTranslation*  aZTtrans = new TGeoTranslation(0,0,0.1*WorldSize);
     WorldVol->AddNode(ZaxisTube,1,aZTtrans);
     
     TGeoVolume* ZaxisHead = geoManager->MakeCone("zaxisC", med, 0.015*WorldSize, 0, 4*zAxisR, 0, 0);
     ZaxisHead->SetLineColor(kBlue);
     TGeoTranslation*  aZCtrans = new TGeoTranslation(0,0,0.2*WorldSize);
     WorldVol->AddNode(ZaxisHead,1,aZCtrans);
     
     //Beam arrow
     TGeoVolume* BeamTube = geoManager->MakeTube("BeamT", med, 0,0.25*zAxisR,WorldSize*0.4);
     BeamTube->SetLineColor(kBlack);
     TGeoTranslation*  aBTtrans = new TGeoTranslation(mReader->GetProposedBeamXPos(), mReader->GetProposedBeamYPos(), mReader->GetProposedTargetLongPos());
     WorldVol->AddNode(BeamTube,1,aBTtrans);
     
     TGeoVolume* BeamHead = geoManager->MakeCone("BeamC", med, 0.015*WorldSize, 0, zAxisR, 0, 0);
     BeamHead->SetLineColor(kBlack);
     TGeoTranslation*  aBCtrans = new TGeoTranslation(mReader->GetProposedBeamXPos(), mReader->GetProposedBeamYPos(), mReader->GetProposedTargetLongPos()+0.4*WorldSize);
     WorldVol->AddNode(BeamHead,1,aBCtrans);
     
     //target dummy
     TGeoVolume* TargetBox=geoManager->MakeBox("TargetBox", med, WorldSize*0.05,WorldSize*0.05,WorldSize*0.005);
     TargetBox->SetLineColor(kBlack);
     TGeoTranslation*  TargetTrans = new TGeoTranslation(mReader->GetProposedBeamXPos(), mReader->GetProposedBeamYPos(), mReader->GetProposedTargetLongPos());
     WorldVol->AddNode(TargetBox,1,TargetTrans);
     
     //particle detectors
     for(vector<vector<Double_t> >::iterator i=mReader->GetRecoilCondInfo()->begin(); i<mReader->GetRecoilCondInfo()->end(); i++){
  
	  if((*i)[0]==1){   //circular detector
		if(i->size()==7)DrawCircRecoilDet((*i)[2], (*i)[3], (*i)[4], (*i)[5], (*i)[6], 0., 0.); //backward compatible
		else DrawCircRecoilDet((*i)[2], (*i)[3], (*i)[4], (*i)[5], (*i)[6], (*i)[7], (*i)[8]);
	  }else{	//rectangular detector
    		DrawRectRecoilDet((*i)[2], (*i)[4], (*i)[3], (*i)[5], (*i)[9], (*i)[6], (*i)[7], (*i)[8]);
	  }
     }
          
     //ion traces
     int nAccTraces=0;
     for(vector<vector<vector<Double_t> > >::iterator k=mReader->GetAcceptedTraces()->begin(); k<mReader->GetAcceptedTraces()->end(); k++){
	  nAccTraces+=k->size();
     }
     float DrawRatio=std::min(1., 2000./nAccTraces); //Draw at Maximum 2000 Traces
     
     for(vector<vector<vector<Double_t> > >::iterator k=mReader->GetAcceptedTraces()->begin(); k<mReader->GetAcceptedTraces()->end(); k++){
	  for(int i=0; i<int(k->size()*DrawRatio); i++){
 	      DrawTrace((*k)[i][0], (*k)[i][1], (*k)[i][2], (*k)[i][3]/PI, (*k)[i][4]/PI, (*k)[i][5], (*k)[i][6]);       
	  }
     }
     
     //Gamma detectors
     Double_t theta_min, theta_max;
     Color_t DetColor;
     if(mReader->GetGammaType()==0){//Full Ge
	for(int i=0; i<fManager3D->GetThetaBins(); i++){	  
	  
	  if(i%2==0) DetColor=kGray;
	  else DetColor=kBlue;
	  
	  if(fManager3D->GetThetaBins()>1){
		if(i==0){
		  theta_min =fManager3D->GetTheta(i)-0.5*(fManager3D->GetTheta(i+1)-fManager3D->GetTheta(i));
		  theta_max =fManager3D->GetTheta(i)+0.5*(fManager3D->GetTheta(i+1)-fManager3D->GetTheta(i));
		}
		else if(i==(fManager3D->GetThetaBins()-1)){
		  theta_min =fManager3D->GetTheta(i)-0.5*(fManager3D->GetTheta(i)-fManager3D->GetTheta(i-1));
		  theta_max =fManager3D->GetTheta(i)+0.5*(fManager3D->GetTheta(i)-fManager3D->GetTheta(i-1));
		}
		else{
		  theta_min =fManager3D->GetTheta(i)-0.5*(fManager3D->GetTheta(i)-fManager3D->GetTheta(i-1));
		  theta_max =fManager3D->GetTheta(i)+0.5*(fManager3D->GetTheta(i+1)-fManager3D->GetTheta(i));
		}
	  }else{
	    theta_min =fManager3D->GetTheta(i)-1;
	    theta_max =fManager3D->GetTheta(i)+1;
	  }
	  if((mReader->GetGammaSolidInfo())[i].size()>0){
		  for(int det=0; det<int(mReader->GetGammaSolidInfoAdd(i)->size()/3); det++){
			if((*(mReader->GetGammaSolidInfoAdd(i)))[3*det] == (*(mReader->GetGammaSolidInfoAdd(i)))[3*det+1]) continue; //don't draw if phi_min = phi_max
			DrawFullGamDet(theta_min, theta_max,(*(mReader->GetGammaSolidInfoAdd(i)))[3*det], (*(mReader->GetGammaSolidInfoAdd(i)))[3*det+1], (*(mReader->GetGammaSolidInfoAdd(i)))[3*det+2], DetColor);
		  }
	  }else{
		  DrawFullGamDet(theta_min, theta_max, 0, 360, 150, DetColor) ;
	  }
	}
     }else if(mReader->GetGammaType()==1){ //Circular Det
	//loop over all detectors
	Double_t thetaGamDet=0.;
	for(int th=0; th<fManager3D->GetThetaBins(); th++){
	  thetaGamDet = fManager3D->GetTheta(th);
	  if(mReader->GetGammaSolidInfoAdd(th)->size()==0){  //standart detector
	      radGamDet=40.;
	      distGamDet=150.;
	      phiGamDet=0;
	      DrawCircGamDet(radGamDet, distGamDet, thetaGamDet, phiGamDet);
	  }else for(int det=0; det<int(mReader->GetGammaSolidInfoAdd(th)->size()/3); det++){
	      radGamDet=(*(mReader->GetGammaSolidInfoAdd(th)))[3*det];
	      distGamDet=(*(mReader->GetGammaSolidInfoAdd(th)))[3*det+1];
	      phiGamDet=(*(mReader->GetGammaSolidInfoAdd(th)))[3*det+2];
	      DrawCircGamDet(radGamDet, distGamDet, thetaGamDet, phiGamDet);
	  }
	}
     }
     
    geoManager->CloseGeometry();
     WorldVol->Draw(/*"ogl"*/);
     
    if (!gPad) cout << "No gPad!"<< endl;
    else{
      TView *view = gPad->GetView();
//       view->ShowAxis();
      view->SetParallel();
//       view->SetPerspective();
      view->ZoomIn();
      view->ZoomIn();
      view->ZoomIn();
      view->ZoomIn();
      view->ZoomIn();
      view->ZoomIn();
      view->ZoomIn();
      view->ZoomIn();
      view->ZoomIn();
      view->ZoomIn();
      view->AdjustScales();
    }   
    
//      WorldVol->Raytrace();
    
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

GeometryFrame::~GeometryFrame(){
    SetCleanup(kDeepCleanup);
    Cleanup();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void GeometryFrame::InitFriends(){
    fManager3D = FitManager3D::getInstance();
    sHandler = SessionHandler::getInstance();
    mReader=MatrixReader::getInstance();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void GeometryFrame::DrawCircRecoilDet(Double_t theta1, Double_t theta2, Double_t phi1, Double_t phi2, Double_t d, Double_t xPos,Double_t yPos){
  TGeoVolume* Det = geoManager->MakeTubs("aCircDet", med, abs(d*tan(theta1*PI)), abs(d*tan(theta2*PI)), min(WorldSize*0.005, abs(d*tan(theta2*PI))/10.), phi1, phi2);
  Det->SetLineColor(kGreen);
  Det->SetFillColor(kGreen);
  
  Double_t dist;
  if(theta1<90.)  dist=d;
  else dist=-d;
  TGeoTranslation*  DetTrans = new TGeoTranslation(mReader->GetProposedBeamXPos()+xPos,mReader->GetProposedBeamYPos()+yPos,mReader->GetProposedTargetLongPos()+dist);
  
  WorldVol->AddNode(Det,1,DetTrans);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void GeometryFrame::DrawRectRecoilDet(Double_t x1, Double_t x2, Double_t y1, Double_t y2, Double_t d, Double_t theta, Double_t phi, Double_t rot){
  TGeoVolume* Det = geoManager->MakeBox("aRectDet", med, abs(x2-x1)/2., abs(y2-y1)/2., min(WorldSize*0.005, max(abs(x2-x1)/2., abs(y2-y1)/2.)/10.));
  Det->SetLineColor(kGreen);
  Det->SetFillColor(kGreen);
  
  TGeoTranslation  DetTrans(0.5*(x1+x2),0.5*(y1+y2),0);
  
  TGeoRotation RotZMat("ZRot",0,0,0);
      RotZMat.RotateZ(rot-phi);
  TGeoRotation RotYMat("YRot",0,0,0);
     RotYMat.RotateY(theta);
  TGeoRotation RotZMat2("ZRot2",0,0,0);
      RotZMat2.RotateZ(phi);
      
  TGeoTranslation DetTrans2(mReader->GetProposedBeamXPos()+d*sin(theta*PI)*cos(phi*PI), mReader->GetProposedBeamYPos()+d*sin(theta*PI)*sin(phi*PI), mReader->GetProposedTargetLongPos()+d*cos(theta*PI));
  
  TGeoHMatrix* DetTransform = new TGeoHMatrix;
    (*DetTransform) = DetTrans2*RotZMat2*RotYMat*RotZMat*DetTrans;
  
  WorldVol->AddNode(Det,1,DetTransform);
  
  
//   TGeoVolume* NormalTube = geoManager->MakeTube("Normal", med, 0,0,d*0.5);
//   TGeoTranslation  DetTrans3(0.5*d*sin(theta*PI)*cos(phi*PI), 0.5*d*sin(theta*PI)*sin(phi*PI), 0.5*d*cos(theta*PI));
//   TGeoHMatrix* DetTransform2= new TGeoHMatrix;
//     (*DetTransform2) = DetTrans3*RotZMat2*RotYMat*DetTrans;
//   
//      NormalTube->SetLineColor(kBlue);
//      WorldVol->AddNode(NormalTube,1,DetTransform2);
  
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void GeometryFrame::DrawTrace(Double_t vX, Double_t vY, Double_t vZ, Double_t theta, Double_t phi, Double_t IsBeamLike, Double_t scale){
  
//   TGeoVolume* TraceTube = geoManager->MakeTube("Trace", med, 0,0,scale*0.5);
//   
//   TGeoTranslation  VertexTrans(vX, vY, vZ);
//   TGeoTranslation  TraceTrans(0.5*scale*sin(theta*PI)*cos(phi*PI), 0.5*scale*sin(theta*PI)*sin(phi*PI), 0.5*scale*cos(theta*PI));
//   
//   TGeoRotation RotYMat("YRot",0,0,0);
//      RotYMat.RotateY(theta);
//   TGeoRotation RotZMat("ZRot2",0,0,0);
//       RotZMat.RotateZ(phi);
//   
//   TGeoHMatrix* TraceTransform= new TGeoHMatrix;
//     (*TraceTransform) = TraceTrans*VertexTrans*RotZMat*RotYMat;
//   
//   TraceTube->SetLineColor(kMagenta);
//   WorldVol->AddNode(TraceTube,1,TraceTransform);

   if(IsBeamLike==1) DrawPoint(mReader->GetProposedBeamXPos()+scale*sin(theta*PI)*cos(phi*PI)+vX, mReader->GetProposedBeamYPos()+scale*sin(theta*PI)*sin(phi*PI)+vY, mReader->GetProposedTargetLongPos()+scale*cos(theta*PI)+vZ, kBlack);
   else DrawPoint(mReader->GetProposedBeamXPos()+scale*sin(theta*PI)*cos(phi*PI)+vX, mReader->GetProposedBeamYPos()+scale*sin(theta*PI)*sin(phi*PI)+vY, mReader->GetProposedTargetLongPos()+scale*cos(theta*PI)+vZ, kBlue);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void GeometryFrame::DrawPoint(Double_t vX, Double_t vY, Double_t vZ, Color_t lcolor){
  
  char name[126];
  sprintf(name, "Trace%i", TraceCounter++);
  
  TGeoVolume* TracePoint = geoManager->MakeSphere(name, med, 0,zAxisR/4);
  TGeoTranslation*  PointTrans = new TGeoTranslation(vX, vY, vZ);
  TracePoint->SetLineColor(lcolor);
  WorldVol->AddNode(TracePoint,1,PointTrans);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void GeometryFrame::DrawCircGamDet(Double_t rad, Double_t dist, Double_t theta, Double_t phi){
  
  char name[126];
  sprintf(name, "GamDetCirc_%i", GamDetCounter++);
  
  TGeoVolume* DetTube = geoManager->MakeTube(name, med, 0,rad,rad*1.5);
  DetTube->SetLineColor(kBlue);
  
  TGeoRotation RotYMat("YRot",0,0,0);
  RotYMat.RotateY(theta);
  TGeoRotation RotZMat("ZRot2",0,0,0);
  RotZMat.RotateZ(phi);

  TGeoTranslation  DetTrans((dist+rad*1.5)*sin(theta*PI)*cos(phi*PI), (dist+rad*1.5)*sin(theta*PI)*sin(phi*PI), (dist+rad*1.5)*cos(theta*PI));
  
  TGeoHMatrix* DetTransform= new TGeoHMatrix;
  (*DetTransform) = DetTrans*RotZMat*RotYMat;
  
  WorldVol->AddNode(DetTube,1,DetTransform);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void GeometryFrame::DrawFullGamDet(Double_t theta1, Double_t theta2, Double_t phi1, Double_t phi2, Double_t dist, Color_t lcolor){
  char name[126];
  sprintf(name, "GamDetFull_%i", GamDetCounter++);
  
  TGeoVolume* DetSphere = geoManager->MakeSphere(name, med, dist,1.1*dist, theta1, theta2, phi1, phi2);
  DetSphere->SetLineColor(lcolor);
  WorldVol->AddNode(DetSphere,1);
}