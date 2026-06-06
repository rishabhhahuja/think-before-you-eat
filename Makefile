CXX      := g++
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra -Isrc
LDFLAGS  :=

# On Windows (MSYS / MinGW) you must link against winsock:
ifeq ($(OS),Windows_NT)
LDFLAGS += -lws2_32
endif

SRCS := \
	src/main.cpp \
	src/maze.cpp \
	src/bfs.cpp \
	src/dfs.cpp \
	src/dijkstra.cpp \
	src/dp.cpp \
	src/greedy.cpp \
	src/hash.cpp \
	src/strmatch.cpp \
	src/server.cpp \
	src/game.cpp

OBJS := $(SRCS:.cpp=.o)

BIN := pacman_server

all: $(BIN)

$(BIN): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $(OBJS) $(LDFLAGS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(BIN)

.PHONY: all clean
