/// ****************************************************************
/// ** FILE: GUIremoveCont.h
/// ** provides GUI for removing contaminants
/// **
/// ** author: Christian Stahl
/// **         stahl@ikp.tu-darmstadt.de
/// *****************************************************************

#ifndef RemoveContFrame_h
#define RemoveContFrame_h 1

#include <iostream>

#include "TGFrame.h"
#include "TGTableLayout.h"
#include "TGLabel.h"
#include "TGButton.h"
#include "TGListBox.h"

#include "fitmanager3D.h"

using std::ios;
using namespace std;

class RemoveContFrame : public TGVerticalFrame
{
public:
  RemoveContFrame(TGCompositeFrame* cont);
  
  ~RemoveContFrame();
  
  void InitFriends();
  
  void RemoveContaminants();
  
  void Update();

  ClassDef(RemoveContFrame,0)

private:
    FitManager3D *fManager3D;

    TGVerticalFrame *D3D_RemoveCont_vf;
    TGListBox *RemoveCont_listbox;
    TGLabel *RemoveCont_label;
    TGHorizontalFrame *RemoveCont_hf;
    TGTextButton *RemoveCont_remove_button, *RemoveCont_change_button;
};

#endif