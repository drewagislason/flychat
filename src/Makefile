#  Ned Makefile for Test Suite
#  Copyright (c) 2021 Drew Gislason, All Rights Reserved.
#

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
DEPS=../inc/Fly.h

# output folder
OUT=out

# defines

CC=gcc
INCLUDE=-I. -I ../inc
DEFINES=-DFLY_DEBUG=1
CCFLAGS=-Wall -Werror $(HOSTFLAGS) $(INCLUDE) -o
CFLAGS=-c $(DEFINES) $(CCFLAGS)
LFLAGS=$(HOST_LFLAGS) -o

OBJ_FLY_CHAT = \
	$(OUT)/FlyAes.o \
	$(OUT)/FlyKey.o \
	$(OUT)/FlyKeyPrompt.o \
	$(OUT)/FlySec.o \
	$(OUT)/FlySocket.o \
	$(OUT)/FlyTime.o \
	$(OUT)/FlyUtilStr.o \
	$(OUT)/flychatcmd.o \
	$(OUT)/flychatsec.o \
	$(OUT)/flychatyaml.o \
	$(OUT)/flychat.o

OBJ_FLY_SERVER = \
	$(OUT)/FlyAes.o \
	$(OUT)/FlySec.o \
	$(OUT)/FlySocket.o \
	$(OUT)/FlyTime.o \
	$(OUT)/FlyUtilStr.o \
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

$(OUT)/%.o: ../lib/%.c $(DEPS)
	$(CC) $< $(CFLAGS) $@

# clean up files that don't need to be checked in to git
# "test_*" are test case executables, "tmp_*" are temporary test case data
clean:
	rm -rf out/
	rm -f *.log
	rm -f flychat
	rm -f flychatsec
	rm -f flyserver
	rm -f test

# make the out folder
mkout:
	-if test ! -d $(OUT); then mkdir $(OUT); fi

# Local files to compile
$(OUT)/flychat.o: flychat.c $(DEPS)
	$(CC) flychat.c $(CFLAGS) $@

# Local files to compile
$(OUT)/flyserver.o: flyserver.c $(DEPS)
	$(CC) flyserver.c $(CFLAGS) $@

$(OUT)/flychatcmd.o: flychatcmd.c $(DEPS)
	$(CC) flychatcmd.c $(CFLAGS) $@

$(OUT)/flychatsec.o: flychatsec.c $(DEPS)
	$(CC) flychatsec.c $(CFLAGS) $@

$(OUT)/flychatyaml.o: flychatyaml.c $(DEPS)
	$(CC) flychatyaml.c $(CFLAGS) $@

$(OUT)/flychatyamlserv.o: flychatyamlserv.c $(DEPS)
	$(CC) flychatyamlserv.c $(CFLAGS) $@

$(OUT)/flyservcmd.o: flyservcmd.c $(DEPS)
	$(CC) flyservcmd.c $(CFLAGS) $@
