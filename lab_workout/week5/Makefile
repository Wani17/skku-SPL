TARGET=w5
CC=gcc
CFLAGS=-Wall
OBJECTS=week5.o

$(TARGET): $(OBJECTS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJECTS) -lreadline
week5.o: week5.c
	$(CC) $(CFLAGS) -c week5.c
clean:
	rm $(OBJECTS) $(TARGET)
