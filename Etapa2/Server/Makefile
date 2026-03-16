# Linux Makefile
#

CC  := gcc
CXX := g++
CFLAGS := -g -c
CXXFLAGS := -g -c -std=c++11
LDFLAGS := -lssl -lcrypto
PTHREAD := -lpthread
DEPS := Socket.h VSocket.h SSLSocket.h Storage.h
OBJS := VSocket.o Socket.o SSLSocket.o Storage.o
TARGETS := Client.out Server.out

all: $(TARGETS)

%.o: %.cc $(DEPS)
	$(CXX) -c $(CXXFLAGS) $< -o $@

Client.out: Client.o $(OBJS)
	$(CXX) $^ $(LDFLAGS) -o $@

Server.out: Server.o $(OBJS)
	$(CXX) $^ $(LDFLAGS) $(PTHREAD) -o $@
clean:
	rm -f *.o *.out

