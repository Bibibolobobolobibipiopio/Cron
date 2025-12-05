CC = gcc
CCFLAGS = -Wall
SRC = src/erraid.c src/util.c src/load.c src/exec.c src/communication.c
TARGET = erraid

$(TARGET): src/erraid.c
	$(CC) $(CCFLAGS) -g -I include -o $(TARGET) $(SRC) include/request.h

distclean:
	rm -f $(TARGET)