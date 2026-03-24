CC      = gcc
WARN    = -Wall -Wextra
CFLAGS  = $(WARN) -std=gnu99 -O2 -Iinclude
LDFLAGS =

SRCS    = src/main.c src/fb_core.c src/fb_term.c src/fb_http.c \
          src/fb_yahoo.c src/fb_util.c src/fb_config.c src/fb_chart.c
OBJS    = $(SRCS:.c=.o)
TARGET  = freiberg

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f $(OBJS) $(TARGET) $(TARGET).exe

.PHONY: all clean
