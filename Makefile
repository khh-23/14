CC = gcc
CFLAGS = -g -Wall -finput-charset=UTF-8 -fexec-charset=UTF-8
TARGET = program.exe
SRCS = main.c smm_database.c smm_object.c
OBJS = $(SRCS:.c=.o)
HEADERS = smm_common.h smm_database.h smm_object.h

.PHONY: all clean run

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $@

%.o: %.c $(HEADERS)
	$(CC) $(CFLAGS) -c $< -o $@

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(OBJS) $(TARGET)
