## fuck it links on an empty build. it should not 

## fuck -fomit-frame-pointer? march=asdf?
ifeq ($(CXX),g++)
	common_cflags   = -Wall -fno-stack-protector
	common_cxxflags = -std=c++2a -fno-stack-protector -Wall -Wno-sign-compare
else ifeq ($(CXX),clang)
	common_cflags   = -Wall -fno-stack-protector
	common_cxxflags = -std=c++2a -fno-stack-protector -Wall -Wno-c99-designator 
endif

### fuck what about -flto

dbg_flags  = -g -O0 -DDEBUG
ndgb_flags = -O3

# LDFLAGS = -lglfw -lvulkan -ldl -lpthread -lX11 -lXxf86vm -lXrandr -lXi
# LDFLAGS = -lm -lvulkan -lglfw #-lpthread 
LDFLAGS = -lvulkan -lglfw

HEADERS = $(wildcard *.h)
#### fuck:
## http://www.microhowto.info/howto/automatically_generate_makefile_dependencies.html
#### do it!
CPPOBJ := $(patsubst %.cpp, %.o, $(wildcard *.cpp))

COBJ = load_gltf.o

SHADERSRC := $(wildcard *.vert *.frag)
SHADEROBJ := $(patsubst %.frag, %.spv, $(patsubst %.vert, %.spv, $(SHADERSRC)))

all: release  $(SHADEROBJ) 
d: debug  $(SHADEROBJ) 

%.spv: %.frag
	glslc $^ -o $@

%.spv: %.vert
	glslc $^ -o $@

release: CFLAGS   = $(common_cflags) $(ndbg_cflags)
release: CXXFLAGS = $(common_cxxflags) $(ndbg_cflags)
release: xy

debug: CFLAGS   = $(common_cflags) $(dbg_flags)
debug: CXXFLAGS = $(common_cxxflags) $(dbg_flags)
debug: xy

## braucht man hier die CFLAGS ueberhaupt?
xy: $(CPPOBJ) $(COBJ)
	g++ -o xy $(CXXFLAGS) $(CPPOBJ) $(COBJ) $(LDFLAGS)

## I don't get why I do not have to put any source files here. but it works
$(CPPOBJ): $(HEADERS) Makefile

load_gltf.o: load_gltf.h load_gltf.c
	gcc $(CFLAGS) -c -o load_gltf.o load_gltf.c

clean:
	rm -f *gch *.o *.spv xy a.out
