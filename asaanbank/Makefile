CXX := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -g
SRC := main.cpp account.cpp transaction.cpp fileHandler.cpp validation.cpp ui.cpp utils.cpp bankservice.cpp admin.cpp atm.cpp smartsave.cpp receipts.cpp
OBJ := $(SRC:.cpp=.o)
TARGET := asaanbank

.PHONY: all clean run

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CXX) $(CXXFLAGS) -o $@ $(OBJ)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

run: all
	./$(TARGET)

clean:
	rm -f $(OBJ) $(TARGET)
