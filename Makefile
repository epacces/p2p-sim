CXX = clang++
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra -fPIC
INCLUDES = -I include

UNAME_S := $(shell uname -s)
ifeq ($(UNAME_S),Darwin)
    SHARED_EXT = dylib
    SHARED_FLAGS = -dynamiclib
else
    SHARED_EXT = so
    SHARED_FLAGS = -shared
endif

LIB_NAME = libp2psim.$(SHARED_EXT)

SRCS = src/node.cpp src/network.cpp src/simulator.cpp src/api.cpp
OBJS = $(SRCS:.cpp=.o)

.PHONY: all clean test

all: $(LIB_NAME)

$(LIB_NAME): $(OBJS)
	$(CXX) $(SHARED_FLAGS) -o $@ $^

src/%.o: src/%.cpp
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c -o $@ $<

clean:
	rm -f $(OBJS) $(LIB_NAME)

test: $(LIB_NAME)
	python3 python/main.py --nodes 100 --buddies 10 --loss 5.0 --duration 1000
