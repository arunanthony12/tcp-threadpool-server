# TCP ThreadPool Server — Makefile
# C++17 | Linux | POSIX Threads

#Compiler
CXX      = g++

#Flags
CXXFLAGS = -std=c++17 \
           -Wall \
           -Wextra \
           -Wpedantic \
           -pthread \
           -O2

#Sanitizer flags (for testing only)
SANFLAGS = -fsanitize=thread \
           -fsanitize=address \
           -g

#Directories
SRCDIR   = src
INCDIR   = include
OBJDIR   = obj

#Target binary
TARGET   = tcp_server

#Source and object files
SOURCES  = $(wildcard $(SRCDIR)/*.cpp)
OBJECTS  = $(patsubst $(SRCDIR)/%.cpp, \
                      $(OBJDIR)/%.o, \
                      $(SOURCES))

# Default build
all: $(OBJDIR) $(TARGET)
	@echo "------------------------------"
	@echo "  Build successful!"
	@echo "  Run: ./$(TARGET) 8080 4"
	@echo "------------------------------"

# ── Create obj directory ──
$(OBJDIR):
	mkdir -p $(OBJDIR)

# ── Link final binary ──
$(TARGET): $(OBJECTS)
	$(CXX) $(CXXFLAGS) -o $@ $^
	@echo "[Linked] $(TARGET)"

# ── Compile each source file ──
$(OBJDIR)/%.o: $(SRCDIR)/%.cpp
	$(CXX) $(CXXFLAGS) -I$(INCDIR) -c $< -o $@
	@echo "[Compiled] $<"


# Sanitizer build — catches race conditions
sanitize: $(OBJDIR)
	$(CXX) $(CXXFLAGS) $(SANFLAGS) \
	       -I$(INCDIR) \
	       $(SOURCES) \
	       -o $(TARGET)_san
	@echo "Sanitizer build ready: ./$(TARGET)_san"


# Clean build artifacts
clean:
	rm -rf $(OBJDIR) \
	       $(TARGET) \
	       $(TARGET)_san
	@echo "Cleaned all build artifacts"


# Rebuild from scratch
rebuild: clean all

# Run server with defaults
run: all
	./$(TARGET) 8080 4

# Run test client
test: 
	python3 client/test_client.py

# ── Phony targets (not real files) ──
.PHONY: all clean rebuild run test sanitize