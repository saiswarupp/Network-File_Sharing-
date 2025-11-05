
CXX = g++
CXXFLAGS = -std=c++17 -pthread

all: server client

server: server.cpp common.h
	$(CXX) $(CXXFLAGS) -o server server.cpp

client: client.cpp common.h
	$(CXX) $(CXXFLAGS) -o client client.cpp

clean:
	rm -f server client

.PHONY: all clean