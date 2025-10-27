CC = gcc
CCFLAGS = -Wall

TARGET = erraid

$(TARGET): src/erraid.c
	$(CC) $(CCFLAGS) -g -o $(TARGET) src/erraid.c

clean:
	rm -f $(TARGET)