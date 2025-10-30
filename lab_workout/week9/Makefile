TARGET=w9
CC=gcc
CFLAGS=-Wall
OBJECTS=w9.o

$(TARGET): $(OBJECTS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJECTS)
w9.o: w9.c
	$(CC) $(CFLAGS) -c w9.c
clean:
	rm $(OBJECTS) $(TARGET)
