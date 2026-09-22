# geos_svr REST API C 测试：make 编译全部，产物在 bin/
CC      ?= gcc
CFLAGS  ?= -O2 -Wall -Wextra
BIN     = bin
TARGETS = $(BIN)/t_ping $(BIN)/t_geometry $(BIN)/t_tasks $(BIN)/t_features \
          $(BIN)/t_integrate $(BIN)/t_dem_merge $(BIN)/t_coverage
LIB     = httpc.o testlib.o

all: $(TARGETS)

$(BIN):
	mkdir -p $(BIN)

$(BIN)/%: %.c $(LIB) | $(BIN)
	$(CC) $(CFLAGS) -o $@ $< $(LIB)

%.o: %.c testlib.h httpc.h
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f $(LIB) $(TARGETS)

.PHONY: all clean
