TARGET=w15
CC=gcc
CFLAGS=-Wall
OBJECTS=w15.o

$(TARGET): $(OBJECTS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJECTS)
w15.o: w15.c
	$(CC) $(CFLAGS) -c w15.c
clean:
	rm $(OBJECTS) $(TARGET)