BASE_DIR := $(CURDIR)
PRJ_ROOT := $(BASE_DIR)/..

INCLUDE=-I/usr/local/geos/include -I/usr/local/geos/include/geos -I$(PRJ_ROOT)/inc -I/usr/local/gdal/include

CC=gcc -g -m64 ${INCLUDE} -DGEOS_VERSION_COMPATIBLE=1 -fopenmp
CXX=g++ -g -m64 ${INCLUDE} -DGEOS_VERSION_COMPATIBLE=1 -std=c++11 -fopenmp

.SUFFIXES:  .sqc .c .o .cpp

	
.c.o:
	$(CC) -fPIC -o $@ -c $*.c

.cpp.o:
	$(CXX) -fPIC -o $@ -c $*.cpp

libgeosfun.so:geosfun.o signal_coverage.o spatial_tiff_integration.o   
	@echo "链接：$@"
	g++ -shared -o $(PRJ_ROOT)/lib/libgeosfun.so $? -L/usr/local/geos/lib64 -lgeos_c -L/usr/local/gdal/lib -lgdal -lm -lstdc++

clean:
	rm -rf *.o;

