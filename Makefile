TARGET = battleship 
SRCS = client.cpp filed.cpp sever.cpp 
OBJS = $(SRCS:.cpp=.o)
CXX = g++
CXXFLAGS = -c -Wall -std=c++17

LDFLAGS = 
$(TARGET): $(OBJS)
	$(CXX) $^ -o $@ $(LDFLAGS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) $< -o $@
.PHONY: clean
clean:
	rm -f $(TARGET) $(OBJS)