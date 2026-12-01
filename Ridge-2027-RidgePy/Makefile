################################################################################
######################### User configurable parameters #########################

PYTHON=python3

# Every .py under the Python folder, subfolders included, so editing any of them repacks.
py_rwildcard = $(foreach d,$(wildcard $(1:=/*)),$(call py_rwildcard,$d,$2) $(filter $(subst *,%,$2),$d))
PY_SOURCES := $(call py_rwildcard,src,*.py)
FROZEN_PY_HEADER := firmware/include/frozen_py.h

$(FROZEN_PY_HEADER): $(PY_SOURCES) tools/pack_py.py
	$(PYTHON) tools/pack_py.py


# filename extensions
CEXTS:=c
ASMEXTS:=s S
CXXEXTS:=cpp c++ cc

# probably shouldn't modify these, but you may need them below
ROOT=.
FWDIR:=$(ROOT)/firmware
BINDIR=$(ROOT)/bin
SRCDIR=$(ROOT)/firmware/src
INCDIR=$(ROOT)/firmware/include
EXTRA_INCDIR=$(ROOT)/firmware/include/micropython
EXTRA_INCDIR+=$(ROOT)/firmware/include/micropython/py
EXTRA_INCDIR+=$(ROOT)/firmware/include/micropython/extmod

WARNFLAGS+=
EXTRA_CFLAGS=
EXTRA_CXXFLAGS=

# Set to 1 to enable hot/cold linking
USE_PACKAGE:=1

# Add libraries you do not wish to include in the cold image here
EXCLUDE_COLD_LIBRARIES:= 

# Set this to 1 to add additional rules to compile your project as a PROS library template
IS_LIBRARY:=0
LIBNAME:=libbest
VERSION:=1.0.0

EXCLUDE_SRC_FROM_LIB+=$(foreach file, $(SRCDIR)/main,$(foreach cext,$(CEXTS),$(file).$(cext)) $(foreach cxxext,$(CXXEXTS),$(file).$(cxxext)))

TEMPLATE_FILES=$(INCDIR)/$(LIBNAME)/*.h $(INCDIR)/$(LIBNAME)/*.hpp

.DEFAULT_GOAL=quick

# Normal Mode: Compile ONLY src/main.cpp and link firmware/libmpy.a
CSRC   :=
ASMSRC :=
CXXSRC := $(SRCDIR)/main.cpp

COBJ   :=
ASMOBJ :=
CXXOBJ := $(BINDIR)/main.cpp.o

# Ensure frozen_py.h is generated before PROS compiles C/C++ objects
$(CXXOBJ) $(COBJ): $(FROZEN_PY_HEADER)


################################################################################
########## Nothing below this line should be edited by typical users ###########
-include ./common.mk