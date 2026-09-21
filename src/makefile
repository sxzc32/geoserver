# geoserver 库形式构建脚本：生成 lib/libgeosfun.so
# (从 zcgeos/geossvr 拆分而来的空间计算库)
#
# 目录结构:
#   src/  库源代码 (geosfun.c / signal_coverage.cpp / spatial_tiff_integration.cpp)
#   inc/  库公共头文件 (geosfun.h / signal_coverage.h / spatial_tiff_integration.h)
#   lib/  库文件输出 (libgeosfun.so)
#
# 用法:
#   make                          构建动态库 lib/libgeosfun.so
#   make install [PREFIX=/path]   安装库与公共头文件到指定前缀（默认 /usr/local）
#   make uninstall [PREFIX=/path] 卸载安装的库与头文件
#   make clean                    清理构建产物
#
# 安装布局:
#   $(PREFIX)/lib/libgeosfun.so   动态库
#   $(PREFIX)/inc/geosfun.h                   公共头文件
#   $(PREFIX)/inc/signal_coverage.h
#   $(PREFIX)/inc/spatial_tiff_integration.h
#
# 示例:
#   make install                              安装到 /usr/local/{lib,inc}
#   make install PREFIX=/opt/geoserver        安装到 /opt/geoserver/{lib,inc}
#   make install prefix=$HOME/.local          小写 prefix 同样支持
#   下游使用: -I$(PREFIX)/inc -L$(PREFIX)/lib -lgeosfun
#             并链接 GEOS(-lgeos_c) / GDAL(-lgdal)，如启用并行再加 -fopenmp
# ---------------------------------------------------------------------------
BASE_DIR := $(CURDIR)
SRC_DIR  := $(BASE_DIR)
INC_DIR  := $(BASE_DIR)/../inc
LIB_DIR  := $(BASE_DIR)/../lib

# GEOS 安装路径（geosfun.c 按绝对路径包含 geos_c.h，依赖此目录存在）
# GDAL 本机装于系统路径 /usr/include/gdal + /usr/lib/x86_64-linux-gnu（原服务器在 /usr/local/gdal）
GEOS_DIR := /usr/local/geos
GDAL_INC := /usr/include/gdal

INCLUDE=-I$(GEOS_DIR)/include -I$(GEOS_DIR)/include/geos -I$(INC_DIR) -I$(GDAL_INC)

# gcc 14 将老代码的隐式函数声明等从警告升级为错误，这里降回警告保持原行为
CC=gcc -g -m64 ${INCLUDE} -DGEOS_VERSION_COMPATIBLE=1 -fopenmp -Wno-error=implicit-function-declaration
CXX=g++ -g -m64 ${INCLUDE} -DGEOS_VERSION_COMPATIBLE=1 -std=c++11 -fopenmp

LIB := $(LIB_DIR)/libgeosfun.so
OBJS := geosfun.o signal_coverage.o spatial_tiff_integration.o

# 安装前缀：make install PREFIX=/path（或 prefix=/path），默认 /usr/local
PREFIX ?= /usr/local
ifneq ($(prefix),)
    PREFIX := $(prefix)
endif
INCDIR ?= $(PREFIX)/inc
LIBDIR ?= $(PREFIX)/lib

.PHONY: all lib install uninstall clean

all: lib

$(LIB_DIR):
	mkdir -p $@

.c.o:
	$(CC) -fPIC -o $@ -c $*.c

.cpp.o:
	$(CXX) -fPIC -o $@ -c $*.cpp

lib: $(LIB)

$(LIB): $(OBJS) | $(LIB_DIR)
	@echo "链接：$@"
	g++ -shared -fopenmp -o $@ $(OBJS) \
	    -L$(GEOS_DIR)/lib64 -lgeos_c \
	    -L/usr/lib/x86_64-linux-gnu -lgdal -lm -lstdc++

clean:
	rm -f $(OBJS) $(LIB)

# 安装：库 + 公共头文件到 $(PREFIX)（PREFIX=/path 或 prefix=/path 均可）
install: $(LIB)
	install -d $(LIBDIR) $(INCDIR)
	install -m 755 $(LIB) $(LIBDIR)/libgeosfun.so
	install -m 644 $(INC_DIR)/geosfun.h $(INC_DIR)/signal_coverage.h \
	               $(INC_DIR)/spatial_tiff_integration.h $(INCDIR)/
	@echo "已安装: $(LIBDIR)/libgeosfun.so"
	@echo "         $(INCDIR)/geosfun.h $(INCDIR)/signal_coverage.h $(INCDIR)/spatial_tiff_integration.h"
	@echo "使用时:  -I$(INCDIR) -L$(LIBDIR) -lgeosfun （并链接 -lgeos_c -lgdal，并行加 -fopenmp）"

uninstall:
	rm -f $(LIBDIR)/libgeosfun.so \
	      $(INCDIR)/geosfun.h $(INCDIR)/signal_coverage.h $(INCDIR)/spatial_tiff_integration.h
	@echo "已从 $(PREFIX) 卸载 libgeosfun.so 与公共头文件"
