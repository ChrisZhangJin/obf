CC = gcc
CFLAGS = -Wall -Wextra -Os -std=c99 -fomit-frame-pointer -flto
LDFLAGS = -s -Wl,--gc-sections -flto

TARGET = obf
SRCS = obf.c
OBJS = $(SRCS:.c=.o)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $(TARGET) $(LDFLAGS)
	@echo "Binary size:"
	@ls -lh $(TARGET) | awk '{print $$5}'

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)

install: $(TARGET)
	install -m 755 $(TARGET) /usr/local/bin/$(TARGET)

uninstall:
	rm -f /usr/local/bin/$(TARGET)

size: $(TARGET)
	@echo "Binary size analysis:"
	@size $(TARGET)
	@echo "Stripped binary size:"
	@strip $(TARGET) 2>/dev/null || true
	@ls -lh $(TARGET) | awk '{print $$5}'

tiny: CFLAGS = -Os -std=c99 -fomit-frame-pointer -flto -ffunction-sections -fdata-sections -fno-unwind-tables -fno-asynchronous-unwind-tables -fno-stack-protector -fno-builtin
tiny: LDFLAGS = -s -Wl,--gc-sections -flto -Wl,--strip-all
tiny: $(TARGET)
	@echo "Tiny binary size:"
	@ls -lh $(TARGET) | awk '{print $$5}'

.PHONY: all clean install uninstall size tiny   
