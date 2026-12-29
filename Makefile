CC ?= cc
CFLAGS ?= -std=c11 -O2 -Wall -Wextra -Wpedantic
.PHONY: all test clean
all: sensor-log-check
sensor-log-check: sensor_log_check.c
	$(CC) $(CFLAGS) $< -o $@
test: sensor-log-check
	sh test_cli.sh ./sensor-log-check
clean:
	rm -f sensor-log-check
