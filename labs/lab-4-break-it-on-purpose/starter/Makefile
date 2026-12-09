# zonectl - build the Linux target and its tests.
#   make                          build build/zonectl
#   make test                     build and run the OS-layer checks (Lab 1)
#   make SANITIZE=thread test     the same, under ThreadSanitizer
#   make BUGS=-DBUG_NO_RETRY      plant a bug on purpose (Lab 4)

PLATFORM ?= linux
CC       ?= gcc
CFLAGS   ?= -std=c11 -O2 -g -Wall -Wextra -Werror
CPPFLAGS += -D_GNU_SOURCE -Iinclude -Iapp $(BUGS)
LDLIBS   += -pthread

ifdef SANITIZE
CFLAGS   += -fsanitize=$(SANITIZE)
LDLIBS   += -fsanitize=$(SANITIZE)
endif

APP_SRC  := app/zone.c app/cmd.c app/report.c app/app.c
PORT_SRC := port/$(PLATFORM)/osal_$(PLATFORM).c port/$(PLATFORM)/net_$(PLATFORM).c port/$(PLATFORM)/main.c

all: build/zonectl

build/zonectl: $(APP_SRC) $(PORT_SRC) | build
	$(CC) $(CPPFLAGS) $(CFLAGS) -o $@ $^ $(LDLIBS)

build/test_osal: tests/test_osal.c port/$(PLATFORM)/osal_$(PLATFORM).c | build
	$(CC) $(CPPFLAGS) $(CFLAGS) -o $@ $^ $(LDLIBS)

# TSan cannot cope with the high ASLR entropy of recent kernels
# ("unexpected memory mapping"), so run the checks with ASLR off.
ifeq ($(SANITIZE),thread)
RUN := setarch $(shell uname -m) -R
endif

test: build/test_osal
	$(RUN) ./build/test_osal

build:
	mkdir -p build

clean:
	rm -rf build

.PHONY: all test clean
