TARGET=cron
CC=gcc
CFLAGS=-Wall
OBJECTS=cron.o

$(TARGET): $(OBJECTS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJECTS) -lreadline
cron.o: cron.c
	$(CC) $(CFLAGS) -c cron.c
clean:
	rm $(OBJECTS) $(TARGET)
