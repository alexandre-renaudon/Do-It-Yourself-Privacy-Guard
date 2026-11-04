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


phase1 : $(OBJ_PHASE1) $(BINDIR) $(FILEDIR) $(LOGDIR)
	$(CC) -o $(BINDIR)/phase1 $(OBJ_PHASE1)
	
phase2 : $(OBJ_PHASE2) $(BINDIR) $(FILEDIR) $(LOGDIR)
	$(CC) -o $(BINDIR)/phase2 $(OBJ_PHASE2) -lgmp
	
#lgmp = link to libgmp

#Compilation

$(OBJDIR)/%.o : $(SRCDIR)/outils/%.c | $(OBJDIR)
	$(CC) -o $@ -c $< $(CFLAGS)
	
$(OBJDIR)/%.o : $(SRCDIR)/phase1/%.c | $(OBJDIR)
	$(CC) -o $@ -c $< $(CFLAGS)
	
$(OBJDIR)/%.o : $(SRCDIR)/phase2/%.c | $(OBJDIR)
	$(CC) -o $@ -c $< $(CFLAGS) 
	
$(OBJDIR)/%.o : $(TESTDIR)/%.c | $(OBJDIR)
	$(CC) -o $@ -c $< $(CFLAGS)
	
$(OBJDIR) $(BINDIR) $(FILEDIR) $(LOGDIR) :
	@mkdir -p $@
	
#Nettoyage

.PHONY: clean

clean: 
	rm -f $(OBJDIR)/*.o
	rmdir $(OBJDIR)
	rm -f $(BINDIR)/*
	rmdir $(BINDIR)
	rm -f $(FILEDIR)/*
	rmdir $(FILEDIR)
	rm -f $(LOGDIR)/*
	rmdir  $(LOGDIR)