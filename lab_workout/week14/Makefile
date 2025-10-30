TARGET=w14
CC=gcc
CFLAGS=-Wall
OBJECTS=w14.o

$(TARGET): $(OBJECTS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJECTS)
w14.o: w14.c
	$(CC) $(CFLAGS) -c w14.c
clean:
	rm $(OBJECTS) $(TARGET)