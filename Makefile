CXX      = g++
# -g0 completely disables debug info generation (massive memory saver)
CXXFLAGS = -std=c++17 -Wall -Wextra -O0 -g0 -Isrc
# Linker-specific memory limiters
LDFLAGS  = -s -Wl,--no-keep-memory
BIN      = ll1parser.exe

SRCS = src/main.cpp \
       src/GrammarFileParser.cpp \
       src/GrammarTransformer.cpp \
       src/FirstFollowGenerator.cpp \
       src/ParsingTable.cpp \
       src/LL1Parser.cpp

# Convert .cpp list to .o list
OBJS = $(SRCS:.cpp=.o)

.PHONY: all run clean

all: $(BIN)

# Compile each file individually to save memory
%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Link them all together at the end
$(BIN): $(OBJS)
	$(CXX) $(OBJS) -o $(BIN) $(LDFLAGS)
	@echo "Build successful: ./$(BIN)"

run: all
	./$(BIN) input/grammar1.txt input/input_valid.txt

clean:
	rm -f src/*.o $(BIN)