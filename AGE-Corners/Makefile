# AGE-Corners Build Configuration

# ── VARIABLES ──────────────────────────────────────────────────

PLUGIN_NAME = AGE-Corners
TARGET      = $(PLUGIN_NAME).so
SOURCES     = main.cpp CornersDecoration.cpp
HEADERS     = CornersDecoration.hpp globals.hpp
CXX        ?= g++

# -g is omitted on purpose: it made the .so ~33x larger (3.3 MB vs ~100 KB) with
# no codegen benefit. Use `make debug` when you actually need symbols.
CXXFLAGS   += -shared -fPIC -fno-gnu-unique -std=c++26 -O2 \
              $(shell pkg-config --cflags pixman-1 libdrm hyprland)

# ── TARGETS ────────────────────────────────────────────────────

all: $(TARGET)

$(TARGET): $(SOURCES) $(HEADERS)
	$(CXX) $(CXXFLAGS) $(SOURCES) -o $@
	strip --strip-unneeded $@

debug: CXXFLAGS += -g
debug: clean
	$(CXX) $(CXXFLAGS) $(SOURCES) -o $(TARGET)

clean:
	rm -f $(TARGET)

.PHONY: all clean debug
