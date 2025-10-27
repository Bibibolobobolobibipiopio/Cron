CC = gcc
CCFLAGS = -Wall

TARGET = erraid

$(TARGET): src/erraid.c
	$(CC) $(CCFLAGS) -g -I include -o $(TARGET) src/erraid.c include/request.h

clean:
	rm -f $(TARGET)