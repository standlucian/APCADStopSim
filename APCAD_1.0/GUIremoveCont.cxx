/// ****************************************************************
/// ** FILE: GUIremoveCont.cxx
/// ** provides GUI for removing contaminants
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#include "GUIremoveCont.h"
#include "uiscale.h"

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

RemoveContFrame::RemoveContFrame(TGCompositeFrame* cont) : TGVerticalFrame(cont){
    
  InitFriends();
   
  cont->AddFrame(this, new TGLayoutHints(kLHintsExpandX | kLHintsExpandY | kLHintsFillY | kLHintsFillX, 0,0,0,0));

   RemoveCont_label = new TGLabel(this,"Currently set Contaminants");
   RemoveCont_label->SetTextJustify(36);
   RemoveCont_label->SetMargins(0,0,0,0);
   RemoveCont_label->SetWrapLength(-1);
   AddFrame(RemoveCont_label, new TGLayoutHints(kLHintsCenterX | kLHintsTop,UIS(2),UIS(2),UIS(40),UIS(2)));

   // list box
   RemoveCont_listbox = new TGListBox(this);
   int k=0;
   
   for(vector<ContaminantsStruct>::iterator c=fManager3D->GetContVec()->begin(); c < fManager3D->GetContVec()->end(); c++){
         char tmp[100];
         if((*c).ShortLived){
                  sprintf(tmp, "Short lived: E0=%.2fkeV, %.1f counts, tau=%.3fps",(*c).parlist.start[0],(*c).parlist.start[1],(*c).parlist.start[2]);
         }else if((*c).LongLived){   //longlived contaminant
                  sprintf(tmp, "Long lived:  E0=%.2fkeV, %.1f counts",(*c).parlist.start[0],(*c).parlist.start[1]);
         }else if((*c).Stopped){   //stopped contaminant
                  sprintf(tmp, "Stopped:     E0=%.2fkeV, %.1f counts",(*c).parlist.start[0],(*c).parlist.start[1]);
         }
         
         RemoveCont_listbox->AddEntry(tmp, k);
         k++;
   }
   
   RemoveCont_listbox->Resize(UIS(450),UIS(260));
   AddFrame(RemoveCont_listbox, new TGLayoutHints(kLHintsCenterX | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));

   // horizontal frame
   RemoveCont_hf = new TGHorizontalFrame(this,UIS(119),UIS(26),kHorizontalFrame);
   AddFrame(RemoveCont_hf, new TGLayoutHints(kLHintsCenterX | kLHintsTop,UIS(2),UIS(2),UIS(2),UIS(2)));
   
   RemoveCont_remove_button = new TGTextButton(RemoveCont_hf,"Remove");
   RemoveCont_remove_button->SetTextJustify(36);
   RemoveCont_remove_button->SetMargins(0,0,0,0);
   RemoveCont_remove_button->SetWrapLength(-1);
   RemoveCont_remove_button->Resize(UIS(90),UIS(22));
   RemoveCont_remove_button->Connect("Clicked()","RemoveContFrame",this,"RemoveContaminants()");
   RemoveCont_hf->AddFrame(RemoveCont_remove_button, new TGLayoutHints(kLHintsLeft | kLHintsTop,UIS(2),UIS(5),UIS(2),UIS(2)));
        
   MapSubwindows();    
   Layout();
   MapWindow();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

RemoveContFrame::~RemoveContFrame(){
    SetCleanup(kDeepCleanup);
    Cleanup();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void RemoveContFrame::InitFriends(){
    fManager3D = FitManager3D::getInstance();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void RemoveContFrame::RemoveContaminants(){    
    int sel=RemoveCont_listbox->GetSelected();
    if(sel==-1) return;     //nothing selected
    
    fManager3D->RemoveContaminant(sel);
    RemoveCont_listbox->RemoveEntry(sel);
    
    //Update the window's content
    Update();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....

void RemoveContFrame::Update(){
  RemoveCont_listbox->RemoveAll();
  
  int k=0;
  
  for(vector<ContaminantsStruct>::iterator c=fManager3D->GetContVec()->begin(); c < fManager3D->GetContVec()->end(); c++){
         char tmp[100];
         if((*c).ShortLived){
                  sprintf(tmp, "Short lived: E0=%.2fkeV, %.1f counts, tau=%.3fps",(*c).parlist.start[0],(*c).parlist.start[1],(*c).parlist.start[2]);
         }else{   //stopped contaminant
                  sprintf(tmp, "Long lived: E0=%.2fkeV, %.1f counts",(*c).parlist.start[0],(*c).parlist.start[1]);
         }
         
         RemoveCont_listbox->AddEntry(tmp, k);
         k++;
   }
   MapSubwindows();    
   Layout();
   MapWindow();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo....
