CC      = gcc
CFLAGS  = -Wall -Wextra -std=c99 -O2
LDFLAGS = -lncurses

TARGET  = graphics_editor
SRCS    = main.c graphics.c editor_ui.c text_ui.c
OBJS    = $(SRCS:.c=.o)

.PHONY: all clean demo

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS) $(LDFLAGS)

%.o: %.c graphics.h
	$(CC) $(CFLAGS) -c $< -o $@

demo: $(TARGET)
	./$(TARGET) -d

clean:
	rm -f $(OBJS) $(TARGET)
