TARGET=w8
CC=gcc
CFLAGS=-Wall
OBJECTS=w8.o

$(TARGET): $(OBJECTS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJECTS) -lreadline
w8.o: w8.c
	$(CC) $(CFLAGS) -c w8.c
clean:
	rm $(OBJECTS) $(TARGET)