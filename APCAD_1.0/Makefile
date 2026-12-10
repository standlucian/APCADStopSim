# Makefile for the ROOT test programs.
# This Makefile shows nicely how to compile and link applications
# using the ROOT libraries on all supported platforms.
#
# Copyright (c) 2000 Rene Brun and Fons Rademakers
#
# Author: Fons Rademakers, 29/2/2000

include Makefile.arch
-include ../MyConfig.mk

#------------------------------------------------------------------------------

PROGRAMS     = apcad$(ExeSuf)

OBJS         =  decayhandler.$(ObjSuf) fitmanager3D.$(ObjSuf) gammaSpec.$(ObjSuf) detResponse.$(ObjSuf) globals.$(ObjSuf) projector.$(ObjSuf) shapeCalculator.$(ObjSuf) shapeCalcTask.$(ObjSuf) shapeInfo.$(ObjSuf) GUIaddCont.$(ObjSuf) GUIalignSpec.$(ObjSuf) GUIplotAngDist.$(ObjSuf) GUIbgFit.$(ObjSuf) GUIdataFrame.$(ObjSuf) GUIdialogs.$(ObjSuf) GUIexcludeAngles.$(ObjSuf) GUIfitFrame.$(ObjSuf) GUIfitRegions.$(ObjSuf) GUIfitSetup.$(ObjSuf) GUIgammaDet.$(ObjSuf)  GUIgeometry.$(ObjSuf) GUIplotSingle.$(ObjSuf) GUIplotVarious.$(ObjSuf) GUIprojectionOptions.$(ObjSuf) GUIrecoilDet.$(ObjSuf) GUIremoveCont.$(ObjSuf) GUImanageRecoilDet.$(ObjSuf) GUIresponseFunc.$(ObjSuf) GUIsessionWindow.$(ObjSuf) GUIsetFeeding.$(ObjSuf) histohandler.$(ObjSuf) main.$(ObjSuf) NormArr.$(ObjSuf) readmatrix.$(ObjSuf) rootapp.$(ObjSuf) sessionhandler.$(ObjSuf) stopsim.$(ObjSuf) apcadDict.$(ObjSuf)

#------------------------------------------------------------------------------

.SUFFIXES: .$(SrcSuf) .$(ObjSuf) .$(DllSuf)

all:            $(PROGRAMS)


%.$(ObjSuf): %.h

$(PROGRAMS):    $(OBJS)
		$(LD) $(LDFLAGS) $^ -lMinuit -lGeom $(GLIBS) $(OutPutOpt)$@
		$(MT_EXE)
		@echo "$@ done"
clean:
		@rm -f $(OBJS) $(TRACKMATHSRC) core
		@rm *Dict*

.SUFFIXES: .$(SrcSuf)

###


apcadDict.$(SrcSuf): rootapp.h apcadLinkDef.h $(filter-out apcadLinkDef.h,$(wildcard *.h))
	@echo "Generating dictionary $@..."
	$(ROOTCINT) -f $@ -c rootapp.h apcadLinkDef.h

.$(SrcSuf).$(ObjSuf):
	$(CXX)  $(CXXFLAGS) -c $< -g -std=c++17 -MMD -MP

# header dependencies (-MMD): a changed header rebuilds every object that includes it
-include $(OBJS:.$(ObjSuf)=.d)

#-D_GLIBCXX_DEBUG -D_GLIBCXX_DEBUG_PEDANTIC doesn't work with root!!!


