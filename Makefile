# OpenGL + SFML Project Makefile for macOS
CXX = clang++
CC = gcc
CXXFLAGS = -std=c++17 -Wall -Wextra -O3 -march=native -flto
CFLAGS = -std=c99 -Wall -Wextra -O3 -march=native -flto

# Directories
SRCDIR = src
DEPDIR = dependencies
BUILDDIR = build
INCDIR = $(DEPDIR)/include
LIBDIR = $(DEPDIR)/library/lib-universal

# Include paths (OpenGL + SFML + GLM)
INCLUDES = -I$(INCDIR) $(shell pkg-config --cflags sfml-all) $(shell pkg-config --cflags glm)

# Libraries for macOS (OpenGL + SFML)
OPENGL_LIBS = -L$(LIBDIR) -lglfw3 -framework OpenGL -framework Cocoa -framework IOKit -framework CoreVideo
SFML_LIBS = $(shell pkg-config --libs sfml-all)
LIBS = $(OPENGL_LIBS) $(SFML_LIBS)

# Source files
OPENGL_SOURCES = $(SRCDIR)/main.cpp $(DEPDIR)/src/gl.c
OPENGL_OBJECTS = $(BUILDDIR)/main.o $(BUILDDIR)/gl.o

SFML_SOURCES = $(SRCDIR)/sfml_demo.cpp $(DEPDIR)/src/gl.c
SFML_OBJECTS = $(BUILDDIR)/sfml_demo.o $(BUILDDIR)/gl.o

TERRAIN_SOURCES = $(SRCDIR)/terrain_demo.cpp $(SRCDIR)/terrain.cpp $(SRCDIR)/voxel_renderer.cpp $(DEPDIR)/src/gl.c
TERRAIN_OBJECTS = $(BUILDDIR)/terrain_demo.o $(BUILDDIR)/terrain.o $(BUILDDIR)/voxel_renderer.o $(BUILDDIR)/gl.o

ISOMETRIC_SOURCES = $(SRCDIR)/isometric_demo.cpp $(SRCDIR)/terrain.cpp $(SRCDIR)/isometric_terrain.cpp
ISOMETRIC_OBJECTS = $(BUILDDIR)/isometric_demo.o $(BUILDDIR)/terrain.o $(BUILDDIR)/isometric_terrain.o
PERFORMANCE_OBJECTS = $(BUILDDIR)/performance_profiler.o

# Target executables
OPENGL_TARGET = $(BUILDDIR)/opengl_app
SFML_TARGET = $(BUILDDIR)/sfml_demo
TERRAIN_TARGET = $(BUILDDIR)/terrain_demo
ISOMETRIC_TARGET = $(BUILDDIR)/isometric_demo
TARGET = $(OPENGL_TARGET)

# Default target
all: $(TARGET)

# Create build directory
$(BUILDDIR):
	mkdir -p $(BUILDDIR)

# Compile main.cpp
$(BUILDDIR)/main.o: $(SRCDIR)/main.cpp | $(BUILDDIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

# Compile sfml_demo.cpp
$(BUILDDIR)/sfml_demo.o: $(SRCDIR)/sfml_demo.cpp | $(BUILDDIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

# Compile terrain_demo.cpp
$(BUILDDIR)/terrain_demo.o: $(SRCDIR)/terrain_demo.cpp | $(BUILDDIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

# Compile terrain.cpp
$(BUILDDIR)/terrain.o: $(SRCDIR)/terrain.cpp | $(BUILDDIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

# Compile voxel_renderer.cpp
$(BUILDDIR)/voxel_renderer.o: $(SRCDIR)/voxel_renderer.cpp | $(BUILDDIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

# Compile isometric_demo.cpp
$(BUILDDIR)/isometric_demo.o: $(SRCDIR)/isometric_demo.cpp | $(BUILDDIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

# Compile isometric_terrain.cpp
$(BUILDDIR)/isometric_terrain.o: $(SRCDIR)/isometric_terrain.cpp | $(BUILDDIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

# Compile performance_profiler.h (header-only, but we can create a dummy object if needed)
# Note: performance_profiler.h is header-only, so no compilation needed

# Compile gl.c
$(BUILDDIR)/gl.o: $(DEPDIR)/src/gl.c | $(BUILDDIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

# Link OpenGL executable
$(OPENGL_TARGET): $(OPENGL_OBJECTS)
	$(CXX) $(OPENGL_OBJECTS) $(OPENGL_LIBS) -o $@

# Link SFML executable
$(SFML_TARGET): $(SFML_OBJECTS)
	$(CXX) $(SFML_OBJECTS) $(LIBS) -o $@

# Link Terrain executable
$(TERRAIN_TARGET): $(TERRAIN_OBJECTS)
	$(CXX) $(TERRAIN_OBJECTS) $(LIBS) -o $@

# Link Isometric executable
$(ISOMETRIC_TARGET): $(ISOMETRIC_OBJECTS)
	$(CXX) $(ISOMETRIC_OBJECTS) $(SFML_LIBS) -o $@

# Default target (OpenGL)
$(TARGET): $(OPENGL_OBJECTS)
	$(CXX) $(OPENGL_OBJECTS) $(OPENGL_LIBS) -o $@

# Run the OpenGL application
run: $(TARGET)
	./$(TARGET)

# Run the SFML application
run-sfml: $(SFML_TARGET)
	./$(SFML_TARGET)

# Run the terrain demo
run-terrain: $(TERRAIN_TARGET)
	./$(TERRAIN_TARGET)

# Run the isometric demo
run-isometric: $(ISOMETRIC_TARGET)
	./$(ISOMETRIC_TARGET)

# Build SFML demo
sfml: $(SFML_TARGET)

# Build terrain demo
terrain: $(TERRAIN_TARGET)

# Build isometric demo
isometric: $(ISOMETRIC_TARGET)

# Build all applications
all-demos: $(OPENGL_TARGET) $(SFML_TARGET) $(TERRAIN_TARGET)

# Clean build files
clean:
	rm -rf $(BUILDDIR)

# Rebuild
rebuild: clean all

# Debug build
debug: CXXFLAGS += -g -DDEBUG
debug: CFLAGS += -g -DDEBUG
debug: $(TARGET)

# Test SFML
test-sfml:
	@echo "Testing SFML installation..."
	@pkg-config --exists sfml-all && echo "✓ SFML is properly installed" || echo "✗ SFML not found"
	@pkg-config --modversion sfml-all

# Check libraries
check-libs:
	@echo "OpenGL libraries: $(OPENGL_LIBS)"
	@echo "SFML libraries: $(SFML_LIBS)"

# Help
help:
	@echo "Available targets:"
	@echo "  all         - Build the OpenGL application (default)"
	@echo "  run         - Build and run the OpenGL application"
	@echo "  sfml        - Build the SFML demo"
	@echo "  run-sfml    - Build and run the SFML demo"
	@echo "  terrain     - Build the terrain demo"
	@echo "  run-terrain - Build and run the terrain demo"
	@echo "  all-demos   - Build all applications"
	@echo "  clean       - Remove build files"
	@echo "  rebuild     - Clean and build"
	@echo "  debug       - Build with debug information"
	@echo "  test-sfml   - Test SFML installation"
	@echo "  check-libs  - Show library information"
	@echo "  help        - Show this help message"

.PHONY: all run clean rebuild debug help
