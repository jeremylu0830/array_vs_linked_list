CC      = gcc
CFLAGS  = -O0 -g -Wall
TARGETS = clone_demo clone_toggle pthread_demo

all: $(TARGETS)

clone_demo: clone_demo.c
	$(CC) $(CFLAGS) $< -o $@

clone_toggle: clone_toggle.c
	$(CC) $(CFLAGS) $< -o $@

pthread_demo: pthread_demo.c
	$(CC) $(CFLAGS) $< -o $@ -lpthread

run: all
	./run_experiment.sh

clean:
	rm -f $(TARGETS)

.PHONY: all run clean
