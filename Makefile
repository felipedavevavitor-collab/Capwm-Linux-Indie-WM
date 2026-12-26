CC      ?= cc
CFLAGS  ?= -O2
CFLAGS  += -std=c99 -D_DEFAULT_SOURCE -Wall -Wextra $(shell pkg-config --cflags x11 xft)
LDLIBS   = $(shell pkg-config --libs x11 xft)

capwm: capwm.c config.h
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ capwm.c $(LDLIBS)

install: capwm
	install -Dm755 capwm /usr/local/bin/capwm
	install -Dm755 capwm-session /usr/local/bin/capwm-session
	install -Dm644 capwm.desktop /usr/share/xsessions/capwm.desktop

uninstall:
	rm -f /usr/local/bin/capwm /usr/local/bin/capwm-session /usr/share/xsessions/capwm.desktop

clean:
	rm -f capwm
