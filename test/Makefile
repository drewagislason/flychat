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
DEFINES=-DDBG_LEVEL=1
CCFLAGS=-Wall -Werror $(HOSTFLAGS) $(INCLUDE) -o
CFLAGS=-c $(DEFINES) $(CCFLAGS)
LFLAGS=$(HOST_LFLAGS) -o

$(OUT)/%.o: ../lib/%.c $(DEPS)
	$(CC) $< $(CFLAGS) $@

OBJS_TEST_BASE = \
	$(OUT)/FlyAnsi.o \
	$(OUT)/FlyTestAssert.o \
	$(OUT)/FlyLog.o \
	$(OUT)/FlyUtilFile.o \
	$(OUT)/FlyUtilStr.o \
	$(OUT)/FlyTest.o

OBJ_TEST_AES = \
	$(OBJS_TEST_BASE) \
	$(OUT)/FlyAes.o \
	$(OUT)/FlyTestAes.o

OBJ_TEST_ANSI = \
	$(OBJS_TEST_BASE) \
	$(OUT)/FlyTestAnsi.o

OBJ_TEST_KEY = \
	$(OBJS_TEST_BASE) \
	$(OUT)/FlyKey.o \
	$(OUT)/FlyKeyPrompt.o \
	$(OUT)/FlyTestKey.o

OBJ_TEST_LOG = \
	$(OBJS_TEST_BASE) \
	$(OUT)/FlyTestLog.o

OBJ_TEST_SOCKET = \
	$(OBJS_TEST_BASE) \
	$(OUT)/FlySocket.o \
	$(OUT)/FlyTestSocket.o

OBJ_TEST_SEC = \
	$(OBJS_TEST_BASE) \
	$(OUT)/FlyAes.o \
	$(OUT)/FlySec.o \
	$(OUT)/FlyTestSec.o

OBJ_TEST_TIME = \
	$(OBJS_TEST_BASE) \
	$(OUT)/FlyTime.o \
	$(OUT)/FlyTestTime.o

OBJ_FLY_CLIENT = \
	$(OUT)/FlySocket.o \
	$(OUT)/flyclient.o

OBJ_FLY_SERVER = \
	$(OUT)/FlySocket.o \
	$(OUT)/flyserver.o

.PHONY: clean mkout SayAll SayDone

all: SayAll mkout test_aes test_ansi test_key test_log test_sec test_time SayDone

SayAll:
	@echo ------------------------------
	@echo Making FireFly test suite...
	@echo ------------------------------

SayDone:
	@echo ------------------------------
	@echo Created FireFly suite: test_*
	@echo ------------------------------

test_aes: mkout $(OBJ_TEST_AES)
	$(CC) $(LFLAGS) $@ $(OBJ_TEST_AES)
	@echo Linked $@ ...

test_ansi: mkout $(OBJ_TEST_ANSI)
	$(CC) $(LFLAGS) $@ $(OBJ_TEST_ANSI)
	@echo Linked $@ ...

test_key: mkout $(OBJ_TEST_KEY)
	$(CC) $(LFLAGS) $@ $(OBJ_TEST_KEY)
	@echo Linked $@ ...

test_log: mkout $(OBJ_TEST_LOG)
	$(CC) $(LFLAGS) $@ $(OBJ_TEST_LOG)
	@echo Linked $@ ...

test_sec: mkout $(OBJ_TEST_SEC)
	$(CC) $(LFLAGS) $@ $(OBJ_TEST_SEC)
	@echo Linked $@ ...

test_socket: mkout $(OBJ_TEST_SOCKET)
	$(CC) $(LFLAGS) $@ $(OBJ_TEST_SOCKET)
	@echo Linked $@ ...

test_time: mkout $(OBJ_TEST_TIME)
	$(CC) $(LFLAGS) $@ $(OBJ_TEST_TIME)
	@echo Linked $@ ...

# clean up files that don't need to be checked in to git
# "test_*" are test case executables, "tmp_*" are temporary test case data
clean:
	rm -rf out/
	rm -f *.log
	rm -f test_*
	rm -f tmp_*

# make the out folder
mkout:
	-if test ! -d $(OUT); then mkdir $(OUT); fi

# Local files to compile
$(OUT)/FlyTest.o: FlyTest.c FlyTest.h $(DEPS)
	$(CC) $(CFLAGS) $@ $<

# Local files to compile
$(OUT)/FlyTestAnsi.o: FlyTestAnsi.c ../inc/FlyAnsi.h $(DEPS)
	$(CC) $(CFLAGS) $@ $<

# Local files to compile
$(OUT)/FlyTestKey.o: FlyTestKey.c ../inc/FlyKey.h $(DEPS)
	$(CC) $(CFLAGS) $@ $<

# Local files to compile
$(OUT)/FlyTestSec.o: FlyTestSec.c ../inc/FlySec.h $(DEPS)
	$(CC) $(CFLAGS) $@ $<

$(OUT)/FlyTestAssert.o: FlyTestAssert.c ../inc/FlyAssert.h $(DEPS)
	$(CC) $(CFLAGS) $@ $<

$(OUT)/FlyTestAes.o: FlyTestAes.c ../inc/FlyAes.h $(DEPS)
	$(CC) $(CFLAGS) $@ $<

$(OUT)/FlyTestLog.o: FlyTestLog.c ../inc/FlyLog.h $(DEPS)
	$(CC) $(CFLAGS) $@ $<

$(OUT)/FlyTestSocket.o: FlyTestSocket.c ../inc/FlySocket.h $(DEPS)
	$(CC) $(CFLAGS) $@ $<

$(OUT)/FlyTestTime.o: FlyTestTime.c ../inc/FlyTime.h $(DEPS)
	$(CC) $(CFLAGS) $@ $<
