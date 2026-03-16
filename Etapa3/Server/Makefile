CC  := gcc
CXX := g++
CFLAGS := -g -c
CXXFLAGS := -g -c -std=c++11
LDFLAGS := -lssl -lcrypto
PTHREAD := -lpthread
DEPS := Socket.h VSocket.h Storage.h
OBJS := VSocket.o Socket.o Storage.o
TARGETS := Server.out

all: $(TARGETS)

%.o: %.cc $(DEPS)
	$(CXX) -c $(CXXFLAGS) $< -o $@

Server.out: Server.o $(OBJS)
	$(CXX) $^ $(LDFLAGS) $(PTHREAD) -o $@

clean:
	rm -f *.o *.out

