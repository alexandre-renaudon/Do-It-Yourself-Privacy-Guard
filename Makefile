CC=gcc
CFLAGS=-std=c99 -Wextra -Wall -pedantic

#-Werror

#Directories
SRCDIR = src
OBJDIR = obj
BINDIR = bin
TESTDIR = tests

#Source for phase 1

OBJ_PHASE1 = $(TESTDIR)/testsPhase1.o $(OBJDIR)/rsa_tools.o $(OBJDIR)/bezout.o $(OBJDIR)/phase1.o


phase1 : $(OBJ_PHASE1) | $(BINDIR)
	$(CC) -o $(BINDIR)/phase1 $(OBJ_PHASE1)
	

#Compilation

$(OBJDIR)/%.o : $(SRCDIR)/outils/%.c | $(OBJDIR)
	$(CC) -o $@ -c $< $(CFLAGS)
	
$(OBJDIR)/%.o : $(SRCDIR)/phase1/%.c | $(OBJDIR)
	$(CC) -o $@ -c $< $(CFLAGS)
	
$(OBJDIR)/%.o : $(TESTDIR)/%.c | $(OBJDIR)
	$(CC) -o $@ -c $< $(CFLAGS)
	
$(OBJDIR) $(BINDIR) :
	@mkdir -p $@
	
#Nettoyage

.PHONY: clean

clean: 
	rm -f $(OBJDIR)/*.o
	rmdir $(OBJDIR)
	rm -f $(BINDIR)/*
	rmdir $(BINDIR)
