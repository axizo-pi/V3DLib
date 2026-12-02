#
# Before using make, you need to create the file dependencies:
#
#     > script/gen.sh
#
# Or, using the makefile: 
#
#     > make gen
#
# =============================================================================
#
# ## List all targets
#
# External to makefile:
#
#     make -qp | awk -F':' '/^[a-zA-Z0-9][^$#\\\t=]*:([^=]|$)/ {split($1,A,/ /);for(i in A)print A[i]}'
#
###############################################################################

BASE=.

MAKEFLAGS += --no-print-directory

DEBUG=1

ifeq ($(DEBUG), 1)
$(info Using default DEBUG=1)
$(info To override, call make with `make (-e) `DEBUG=0`)
endif

## sudo required on Pi
SUDO := sudo

# '-' prefix suppresses error on loading include file
-include script/mak/config.mak
-include sources.mk

LIB = $(patsubst %,$(OBJDIR)/Lib/%,$(OBJ))

EXAMPLE_TARGETS = $(patsubst %,$(OBJDIR)/bin/%,$(EXAMPLES))
TESTS_OBJ = $(patsubst %,$(OBJDIR)/%,$(TESTS_FILES))

#
# Dependencies from list of object files
#
-include $(LIB:.o=.d)
-include $(TESTS_OBJ:.o=.d)

.PHONY: help clean all lib test $(EXAMPLES) init

help:
	@echo 'Usage:'
	@echo
	@echo '    make [target]* [DEBUG=1]'
	@echo
	@echo 'Where target:'
	@echo
	@echo '    help          - Show this text'
	@echo '    all           - Build all example programs'
	@echo '    clean         - Delete all interim and target files'
	@echo '    test          - Run the unit tests'
	@echo '    gen           - Create source dependencies for the makefile'
	@echo
	@echo '    one of the example programs - $(EXAMPLES)'
	@echo

all: $(V3DLIB) $(EXAMPLES) ${SUB_PROJECTS}

clean:
	@$(SUDO) rm -rf obj/debug obj/release obj/test

init:
	@mkdir -p $(OBJDIR)/bin 

# Part of init:
#@./script/detect_tabs.sh   - This is for github, which has awkward tabs for displaying source code

#
# Target for static library
#
$(V3DLIB): $(LIB) $(MESA_LIB) $(VCSM_LIB)
	@echo Creating $@
	@ar rcs $@ $^


#####################################################################################
#
# Targets for external libs and subprojects.
#
# These are put here instead of config.mak, because they
# otherwise interfere with the target order of subprojects
# (i.e. 'make all' should be first)
#
#####################################################################################
$(MESA_LIB):
	cd extern/mesa && make compile

#
# Pre:
#
#     > cd extern/userland && cmake .
#
$(VCSM_LIB):
	cd extern/userland/ && make

-include sub/Global/mak/make.mak
-include sub/CmdParameter/mak/make.mak

#
# Target for Tool apps
#
$(OBJDIR)/bin/%: $(OBJDIR)/Tools/%.o $(V3DLIB) $(LIB_DEPEND)
	@echo Linking $@...
	@mkdir -p $(@D)
	@$(LINK) $^ -o $@ $(LIBS)


$(EXAMPLES) :% : $(OBJDIR)/bin/%


#
# Targets for Unit Tests
#
init_test:
	@mkdir -p obj/test 

UNIT_TESTS := $(OBJDIR)/bin/runTests

$(UNIT_TESTS): $(TESTS_OBJ) $(V3DLIB) $(LIB_DEPEND)
	@echo Linking unit tests
	@mkdir -p $(@D)
	@$(LINK) $^ -o $@ $(LIBS)


runTests: $(UNIT_TESTS) init_test


make_test: runTests ID Hello Rot3D ReqRecv GCD Tri detectPlatform OET 

#
# Running unit test [fft][test2] in combination with the rest *sometimes* results in IO timeouts (Pi4 64bit).
# Running it separately appears to work fine.
# The infuriating bit is 'sometimes'.
#
# [rot3d] is similar, works fine when run separately, *sometimes* issues otherwise.
# I am incline to believe this is an issue with doctest.
#
# "*[pass*" - sic, intentional
#
# Pass2 fails _sometimes_ with segfault, at least on vc4.
# I would have preferred if it was repeatable.
#
# TODO: get rid of extra passes.
#
test : make_test
	@echo Running unit tests with \'$(SUDO) $(UNIT_TESTS)\'
	@$(SUDO) $(UNIT_TESTS) -tce="*[pass*"
	@$(SUDO) $(UNIT_TESTS) -tc="*[pass2]*"
	@$(SUDO) $(UNIT_TESTS) -tc="*[pass3]*"


###############################
# Gen stuff
################################

gen : $(OBJDIR)/sources.mk

$(OBJDIR)/sources.mk :
	@mkdir -p $(@D)
	@script/gen.sh


#####################################################################################
# Submodules
#
# I ditched actual submodules in factor of direct `git clone`'s.
#
# Because I use two base repo's, submodules complicate the initialization of a repo.
#
# Repo's:
#
# - `home`  : This is the central repo, from which I work. It resides on a server
#             in my home.
# - `origin`: Github, which I use to publish the repo for public access.
#             I don't actually use it as the central repo.
#
# The issue is that people who clone from github need a way to set up the dependent
# projects properly. So I need to add a method to make it possible.
#
#####################################################################################

# `-` prefix: continue after fail
sub_home: sub_eigen
	@echo Doing target sub_home
	@-cd sub && git clone -b main ssh://backup/home/git_masters/Global
	@-cd sub && git clone -b main ssh://backup/home/git_masters/CmdParameter

sub_github: sub_eigen
	echo Doing target sub_github
	@-cd sub && git clone git@github.com:axizo-pi/Global.git 
	@-cd sub && git clone git@github.com:axizo-pi/CmdParameter.git


#
# This is for local use only; if you're not me, don't touch it.
#
sub_both: sub_home
	@echo Doing target sub_both
	@cd sub/Global && git remote rename origin home
	@cd sub/Global && git remote add origin git@github.com:axizo-pi/Global.git 
	@cd sub/CmdParameter && git remote rename origin home
	@cd sub/CmdParameter && git remote add origin git@github.com:axizo-pi/CmdParameter.git 

sub_init:
	echo Doing target sub_init
	@-mkdir sub


#
# Using https so that it can be cloned on any platform.
# SSH needs a key.
#
sub_eigen: sub_init
	@echo Doing target sub_eigen
	@-cd sub && git clone https://github.com/OPM/eigen3.git
