## fuck it links on an empty build. it should not 

## fuck perhaps -fomit-frame-pointer
ifeq ($(CXX),g++)
	com_cflags = -std=c++2a -fno-stack-protector -Wall -Werror -Wno-sign-compare
else ifeq ($(CXX),clang)
	com_cflags = -std=c++2a -fno-stack-protector -Wall -Werror -Wno-c99-designator 
endif

### fuck what about -flto

# com_cflags  = -std=c++2a -Wall -fno-stack-protector 
# com_cflags  = -std=gnu++20 -Wall -Werror -fno-stack-protector 
dbg_cflags  = -g -O0 -DDEBUG
ndgb_cflags = -O3

# LDFLAGS = -lglfw -lvulkan -ldl -lpthread -lX11 -lXxf86vm -lXrandr -lXi
# LDFLAGS = -lm -lvulkan -lglfw #-lpthread 
LDFLAGS = -lvulkan -lglfw

HEADERS = $(wildcard *.h)
#### fuck:
## http://www.microhowto.info/howto/automatically_generate_makefile_dependencies.html
#### do it!
OBJ := $(patsubst %.cpp, %.o, $(wildcard *.cpp))

SHADERSRC := $(wildcard *.vert *.frag)
SHADEROBJ := $(patsubst %.frag, %.spv, $(patsubst %.vert, %.spv, $(SHADERSRC)))

all: release $(SHADEROBJ) 

%.spv: %.frag
	glslc $^ -o $@

%.spv: %.vert
	glslc $^ -o $@

release: CFLAGS   = $(com_cflags) $(ndbg_cflags)
release: CXXFLAGS = $(com_cflags) $(ndbg_cflags)
release: xy 

debug: CFLAGS   = $(com_cflags) $(dbg_cflags)
debug: CXXFLAGS = $(com_cflags) $(dbg_cflags)
debug: xy

## braucht man hier die CFLAGS ueberhaupt?
xy: $(OBJ)
	g++ -o xy $(CFLAGS) $(OBJ) $(LDFLAGS)

## I don't get why I do not have to put any source files here. but it works
$(OBJ): $(HEADERS) Makefile

clean:
	rm -f *.o *.spv xy a.out
