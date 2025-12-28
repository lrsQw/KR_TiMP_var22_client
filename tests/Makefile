CXX = g++
CXXFLAGS = -std=c++11 -I.. -I/usr/include -Wall -Wextra -DUNIT_TEST
LDFLAGS = -lUnitTest++ -lcryptopp

TARGET = test_client
SOURCES = test_client.cpp ../client.cpp
OBJECTS = $(SOURCES:.cpp=.o)

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CXX) -o $(TARGET) $(OBJECTS) $(LDFLAGS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(TARGET) $(OBJECTS) *.tmp

test: $(TARGET)
	./$(TARGET)

.PHONY: all clean test
