CC=gcc
CFLAGS=-std=c99 -Wextra -Wall -pedantic

#-Werror

#Directories
SRCDIR = src
OBJDIR = obj
BINDIR = bin
TESTDIR = tests
FILEDIR = fichiers
LOGDIR = logs

#Debug and Release Mode

ECHO=@
ifeq ($(VERBOSE),1)
# VERBOSE : when compiling, echo the executed command line
	ECHO=
endif

ifeq ($(DEBUG),yes)
	CFLAGS += -g
else 
	CFLAGS += -O3 -DNDEBUG
endif

#Source for phase 1

OBJ_PHASE1 = $(OBJDIR)/testsPhase1.o $(OBJDIR)/rsa_tools.o $(OBJDIR)/bezout.o $(OBJDIR)/phase1.o $(OBJDIR)/other_base64.o $(OBJDIR)/utils.o

#Source for phase 2

OBJ_PHASE2 = $(OBJDIR)/testsPhase2.o $(OBJDIR)/rsa_tools.o $(OBJDIR)/bezout.o $(OBJDIR)/phase1.o $(OBJDIR)/other_base64.o $(OBJDIR)/utils.o $(OBJDIR)/int2char.o $(OBJDIR)/phase2.o 

#Source for phase 3

OBJ_PHASE3 =  $(OBJDIR)/main.o $(OBJDIR)/rsa_tools.o $(OBJDIR)/bezout.o $(OBJDIR)/phase1.o $(OBJDIR)/other_base64.o $(OBJDIR)/utils.o $(OBJDIR)/int2char.o $(OBJDIR)/phase2.o $(OBJDIR)/phase3.o $(OBJDIR)/phase4.o $(OBJDIR)/sha256.o
OBJ_TEST_PHASE3 = $(OBJDIR)/testsPhase3.o $(filter-out $(OBJDIR)/main.o,$(OBJ_PHASE3))
# Les fonctionnalites supplementaires demandees dans le sujet (consultations
# de la blockchain et des cles) sont dans bin/main : menu -> 2 -> 4.
OBJ_APP = $(OBJ_PHASE3) $(OBJDIR)/phase5.o

#Source for phase 4

OBJ_PHASE4 =  $(OBJDIR)/testsPhase4.o $(OBJDIR)/rsa_tools.o $(OBJDIR)/bezout.o $(OBJDIR)/phase1.o $(OBJDIR)/other_base64.o $(OBJDIR)/utils.o $(OBJDIR)/int2char.o $(OBJDIR)/phase2.o $(OBJDIR)/phase3.o $(OBJDIR)/phase4.o $(OBJDIR)/sha256.o

#Source for phase 5

OBJ_PHASE5 = $(OBJDIR)/testsPhase5.o $(OBJDIR)/phase5.o $(OBJDIR)/sha256.o

#Make commands

all : $(BINDIR)/main $(BINDIR)/phase1 $(BINDIR)/phase2 $(BINDIR)/phase3 $(BINDIR)/phase4 $(BINDIR)/phase5 $(FILEDIR) $(LOGDIR)

$(BINDIR)/main : $(OBJ_APP) | $(BINDIR) $(FILEDIR) $(LOGDIR)
	$(CC) -o $@ $(OBJ_APP) -lgmp

$(BINDIR)/phase1 : $(OBJ_PHASE1) | $(BINDIR) $(FILEDIR) $(LOGDIR)
	$(CC) -o $(BINDIR)/phase1 $(OBJ_PHASE1) -lgmp
	
$(BINDIR)/phase2 : $(OBJ_PHASE2) | $(BINDIR) $(FILEDIR) $(LOGDIR)
	$(CC) -o $(BINDIR)/phase2 $(OBJ_PHASE2) -lgmp

$(BINDIR)/phase3 : $(OBJ_TEST_PHASE3) | $(BINDIR) $(FILEDIR) $(LOGDIR)
	$(CC) -o $@ $(OBJ_TEST_PHASE3) -lgmp

$(BINDIR)/phase4 : $(OBJ_PHASE4) | $(BINDIR) $(FILEDIR) $(LOGDIR)
	$(CC) -o $(BINDIR)/phase4 $(OBJ_PHASE4) -lgmp

$(BINDIR)/phase5 : $(OBJ_PHASE5) | $(BINDIR) $(FILEDIR) $(LOGDIR)
	$(CC) -o $(BINDIR)/phase5 $(OBJ_PHASE5) -lgmp

phase1 : $(BINDIR)/phase1

phase2 : $(BINDIR)/phase2

phase3 : $(BINDIR)/main $(BINDIR)/phase3

phase4 : $(BINDIR)/phase4

phase5 : $(BINDIR)/phase5

#lgmp = link to libgmp

#Compilation

$(OBJDIR)/%.o : $(SRCDIR)/outils/%.c | $(OBJDIR)
	$(CC) -o $@ -c $< $(CFLAGS)

$(OBJDIR)/%.o : $(SRCDIR)/outils/Sha256/Sha256/%.c | $(OBJDIR)
	$(CC) -o $@ -c $< $(CFLAGS)
	
$(OBJDIR)/%.o : $(SRCDIR)/Phase1/%.c | $(OBJDIR)
	$(CC) -o $@ -c $< $(CFLAGS)
	
$(OBJDIR)/%.o : $(SRCDIR)/Phase2/%.c | $(OBJDIR)
	$(CC) -o $@ -c $< $(CFLAGS) 
	
$(OBJDIR)/%.o : $(SRCDIR)/Phase3/%.c | $(OBJDIR)
	$(CC) -o $@ -c $< $(CFLAGS) 

$(OBJDIR)/%.o : $(SRCDIR)/Phase4/%.c | $(OBJDIR)
	$(CC) -o $@ -c $< $(CFLAGS)

$(OBJDIR)/%.o : $(SRCDIR)/Phase5/%.c | $(OBJDIR)
	$(CC) -o $@ -c $< $(CFLAGS)
	
$(OBJDIR)/%.o : $(TESTDIR)/%.c | $(OBJDIR)
	$(CC) -o $@ -c $< $(CFLAGS)
	
$(OBJDIR)/%.o : $(SRCDIR)/%.c | $(OBJDIR)
	$(CC) -o $@ -c $< $(CFLAGS) 

$(OBJDIR) $(BINDIR) $(FILEDIR) $(LOGDIR) :
	@mkdir -p $@
	
#Nettoyage

.PHONY: all phase1 phase2 phase3 phase4 phase5 clean

clean: 
	@echo "Nettoyage des seuls objets et executables connus; fichiers de fichiers/ et logs/ conserves."
	rm -f $(sort $(OBJ_APP) $(OBJ_PHASE1) $(OBJ_PHASE2) $(OBJ_TEST_PHASE3) $(OBJ_PHASE4) $(OBJ_PHASE5))
	rm -f $(BINDIR)/main $(BINDIR)/phase1 $(BINDIR)/phase2 $(BINDIR)/phase3 $(BINDIR)/phase4 $(BINDIR)/phase5