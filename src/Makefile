#  Makefile for flychat and flyserver
#  Copyright (c) 2022 Drew Gislason, All Rights Reserved.
#
#  Requires flylibc (https://github.com/drewagislason/flylibc) to be in the same folder as flychat,
#  e.g. ~/projects/flychat/ and ~/projects/flylibc/

UNAME=$(shell uname -s)

ifdef WINDIR
	HOSTENV=Cygwin
	HOSTFLAGS=-g
	HOST_LFLAGS=-limagehlp
else
	ifeq ($(UNAME),Darwin)
		HOSTENV=Mac
		HOSTFLAGS=-g
		HOST_LFLAGS=-g
	else
		HOSTENV=Linux
		HOSTFLAGS=-g
		HOST_LFLAGS= 
	endif
endif

# common dependancies
DEPS=../../flylibc/inc/Fly.h ../inc/flychat.h

# compile local, flychat lib and flylibc objs the same way
vpath %.c ../lib ../../flylibc/lib

# output folder
OUT=out

# include folders
INCLUDE=-I. -I../inc -I../../flylibc/inc

# defines
DEFINES=-DDEBUG=1

CC ?= cc
CCFLAGS=-Wall -Werror $(HOSTFLAGS) $(INCLUDE) -o
CFLAGS=-c $(DEFINES) $(CCFLAGS)
LFLAGS=$(HOST_LFLAGS) -o

$(OUT)/%.o: %.c $(DEPS)
	$(CC) $< $(CFLAGS) $@

# objects from flylibc/lib/
OBJ_FLYLIBC_CHAT = \
	$(OUT)/FlyAes.o \
	$(OUT)/FlyKey.o \
	$(OUT)/FlyKeyPrompt.o \
	$(OUT)/FlyMem.o \
	$(OUT)/FlySec.o \
	$(OUT)/FlySignal.o \
	$(OUT)/FlySocket.o \
	$(OUT)/FlyStr.o \
	$(OUT)/FlyStrZ.o \
	$(OUT)/FlyTime.o

OBJ_FLYLIBC_SERVER = \
	$(OUT)/FlyAes.o \
	$(OUT)/FlyMem.o \
	$(OUT)/FlySec.o \
	$(OUT)/FlySocket.o \
	$(OUT)/FlyStr.o \
	$(OUT)/FlyStrZ.o \
	$(OUT)/FlyTime.o

OBJ_FLY_CHAT = \
	$(OBJ_FLYLIBC_CHAT) \
	$(OUT)/flychatcmd.o \
	$(OUT)/flychatsec.o \
	$(OUT)/flychatyaml.o \
	$(OUT)/flychat.o

OBJ_FLY_SERVER = \
	$(OBJ_FLYLIBC_SERVER) \
	$(OUT)/flychatcmd.o \
	$(OUT)/flyservcmd.o \
	$(OUT)/flychatsec.o \
	$(OUT)/flychatyaml.o \
	$(OUT)/flychatyamlserv.o \
	$(OUT)/flyserver.o

.PHONY: clean mkout SayAll SayDone

all: SayAll flychat flyserver SayDone

SayAll:
	@echo ------------------------------
	@echo Making FireFly apps...
	@echo ------------------------------

SayDone:
	@echo ------------------------------
	@echo Created FireFly apps:
	@echo ------------------------------

flychat: mkout $(OBJ_FLY_CHAT)
	$(CC) $(LFLAGS) $@ $(OBJ_FLY_CHAT)
	@echo Linked $@ ...

flyserver: mkout $(OBJ_FLY_SERVER)
	$(CC) $(LFLAGS) $@ $(OBJ_FLY_SERVER)
	@echo Linked $@ ...

# clean up files that don't need to be checked in to git
clean:
	rm -rf out/
	rm -f *.log
	rm -f flychat
	rm -f flyserver

# make the out folder
mkout:
	-if test ! -d $(OUT); then mkdir $(OUT); fi
