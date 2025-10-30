TARGET=w12
CC=gcc
CFLAGS=-Wall
OBJECTS=w12.o

$(TARGET): $(OBJECTS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJECTS)
w12.o: w12.c
	$(CC) $(CFLAGS) -c w12.c
clean:
	rm $(OBJECTS) $(TARGET)