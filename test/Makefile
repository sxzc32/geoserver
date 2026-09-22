# geos_svr REST API C 测试：make 编译全部，产物在 bin/
CC      ?= gcc
CFLAGS  ?= -O2 -Wall -Wextra
BIN     = bin
TARGETS = $(BIN)/t_ping $(BIN)/t_geometry $(BIN)/t_tasks $(BIN)/t_features \
          $(BIN)/t_integrate $(BIN)/t_dem_merge $(BIN)/t_coverage \
          $(BIN)/t_unit_geosfun
LIB     = httpc.o testlib.o

all: $(TARGETS)

$(BIN):
	mkdir -p $(BIN)

# 函数级单测：直接链接 libgeosfun（不经 HTTP；显式规则优先于下方模式规则）
$(BIN)/t_unit_geosfun: t_unit_geosfun.c | $(BIN)
	$(CC) $(CFLAGS) -I../inc -o $@ $< -L../lib -lgeosfun -lgeos_c -lm -Wl,--disable-new-dtags,-rpath,$(abspath ../lib)

$(BIN)/%: %.c $(LIB) | $(BIN)
	$(CC) $(CFLAGS) -o $@ $< $(LIB)

%.o: %.c testlib.h httpc.h
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f $(LIB) $(TARGETS)

.PHONY: all clean
