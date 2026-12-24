CC := gcc
AR := ar
MSYS_ROOT ?= C:/msys64
SHELL := $(MSYS_ROOT)/usr/bin/sh.exe
SHELLFLAGS := -c
MKDIR := $(MSYS_ROOT)/usr/bin/mkdir.exe
RM := $(MSYS_ROOT)/usr/bin/rm.exe

CONFIG ?= Release

ifeq ($(CONFIG),Debug)
OPT_FLAGS := -O0
else ifeq ($(CONFIG),Release)
OPT_FLAGS := -O2
else
$(error CONFIG must be Debug or Release)
endif

BUILD_DIR := _build/$(CONFIG)
LIBRARY := $(BUILD_DIR)/libuthread.a
DEMO := $(BUILD_DIR)/uthread_demo.exe

CPPFLAGS := -Icore
CFLAGS := -std=c11 -Wall -Wextra -Wpedantic -Werror -g $(OPT_FLAGS)
LDFLAGS := -static

CORE_OBJECTS := $(BUILD_DIR)/uthread.o $(BUILD_DIR)/uthread_switch.o
DEMO_OBJECT := $(BUILD_DIR)/uthread_demo.o

.PHONY: all library demo debug release run clean

all: demo

library: $(LIBRARY)

demo: $(DEMO)

debug:
	$(MAKE) CONFIG=Debug all

release:
	$(MAKE) CONFIG=Release all

run: $(DEMO)
	$(DEMO)

$(BUILD_DIR):
	$(MKDIR) -p "$@"

$(BUILD_DIR)/uthread.o: core/uthread.c core/uthread.h core/uthread_context.h | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/uthread_switch.o: core/uthread_switch.S core/uthread_context.h | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) -g -c $< -o $@

$(LIBRARY): $(CORE_OBJECTS) | $(BUILD_DIR)
	$(AR) rcs $@ $^

$(BUILD_DIR)/uthread_demo.o: sample/uthread_demo.c core/uthread.h | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(DEMO): $(DEMO_OBJECT) $(LIBRARY) | $(BUILD_DIR)
	$(CC) $(CFLAGS) $^ $(LDFLAGS) -o $@

clean:
	$(RM) -rf _build
