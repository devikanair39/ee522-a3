CC      = gcc
CFLAGS  = -O2 -Wall -std=c11
LIBS    = -lpthread -lrt
TARGET  = ctx_switch

all: $(TARGET)

$(TARGET): ctx_switch.c
	$(CC) $(CFLAGS) -o $(TARGET) ctx_switch.c $(LIBS)

clean:
	rm -f $(TARGET)

run:
	./$(TARGET)

run-rt:
	sudo ./$(TARGET) rt

.PHONY: all clean run run-rt
