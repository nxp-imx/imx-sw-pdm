# Copyright 2020 NXP.
#

CFLAGS += -DLINUX -fPIC

INCLUDES = -I../include/
LIB_DIR = ../release/
RELEASE_DIR = ../release
LIBRARY = $(LIB_DIR)libimxswpdm.so
TARGET = imx-sw-pdm
TEST_OBJS = ./src/test.o \
	    ./src/wave_func.o

all: PDM2PCM

PDM2PCM: $(TEST_OBJS)
	$(CC) $(CCFLAGS) $(INCLUDES) $(TEST_OBJS) -L$(RELEASE_DIR) -lm -lstdc++ -limxswpdm -o $(TARGET)
	cp $(TARGET) $(RELEASE_DIR)

%.o: %.c
	$(CC) $(CFLAGS) $(INCLUDES) -c -o $@ $<

clean:
	rm -f ./src/*.o
	rm -f $(TARGET)

help:
	@echo "targets are:"
	@echo "\timx-sw-pdm - build unit test"
	@echo "\tall        - build the above"
