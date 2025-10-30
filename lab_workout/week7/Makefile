TARGET=w7
CC=gcc
CFLAGS=-Wall
OBJECTS=w7.o

$(TARGET): $(OBJECTS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJECTS)
w7.o: w7.c
	$(CC) $(CFLAGS) -c w7.c
clean:
	rm $(OBJECTS) $(TARGET)