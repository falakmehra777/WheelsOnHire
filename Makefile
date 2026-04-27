# WheelsOnHire Backend - Makefile
# Linux/macOS: make
# Windows CMD:  see README for g++ command

CXX      = g++
CXXFLAGS = -std=c++17 -Wall -O2
TARGET   = wheelsonhire
SRCS     = main.cpp server.cpp algorithms.cpp auth.cpp cars.cpp bookings.cpp reviews.cpp admin.cpp

all: $(TARGET)

$(TARGET): $(SRCS)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(SRCS) -lm

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET) $(TARGET).exe

.PHONY: all run clean
