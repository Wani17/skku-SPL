TARGET=pa1
CC=gcc
CFLAGS=-Wall
OBJECTS=main.o

$(TARGET): $(OBJECTS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJECTS)

main.o: main.c
	$(CC) $(CFLAGS) -c main.c

clean:
	rm -f $(OBJECTS) $(TARGET)
