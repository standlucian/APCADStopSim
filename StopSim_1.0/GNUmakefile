# $Id: GNUmakefile,v 1.9 2008/12/05 09:57:30 flei Exp $
# --------------------------------------------------------------
# GNUmakefile for examples module
# --------------------------------------------------------------

name := StopSim
G4TARGET := $(name)
G4EXLIB := true

.PHONY: all
all: lib bin

CPPFLAGS += -g

CPPFLAGS += $(shell $(ROOTSYS)/bin/root-config --cflags)
EXTRALIBS = $(shell $(ROOTSYS)/bin/root-config --glibs)

include $(G4INSTALL)/config/architecture.gmk


include $(G4INSTALL)/config/binmake.gmk
