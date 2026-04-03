CXX := clang++
CXXFLAGS := -std=c++17 -Wall -Wextra -Wpedantic -O2
CPPFLAGS := -Iinclude -I/opt/homebrew/include -I/usr/local/include
LDFLAGS := -L/opt/homebrew/lib -L/usr/local/lib

PORTAUDIO_PKG := $(shell pkg-config --exists portaudio-2.0 && echo portaudio-2.0 || echo portaudio)
PKG_DEPS := fftw3 sqlite3 $(PORTAUDIO_PKG)
PKG_CFLAGS := $(shell pkg-config --cflags $(PKG_DEPS))
PKG_LIBS := $(shell pkg-config --libs $(PKG_DEPS))

WX_CXXFLAGS := $(shell wx-config --cxxflags)
WX_LIBS := $(shell wx-config --libs)

SRC_DIR := src
BUILD_DIR := build
TARGET := lightweight_shazam

MAIN_SRC := $(SRC_DIR)/main.cpp
ALL_SOURCES := $(sort $(wildcard $(SRC_DIR)/*.cpp))
CORE_SOURCES := $(filter-out $(MAIN_SRC),$(ALL_SOURCES))
CORE_OBJECTS := $(patsubst $(SRC_DIR)/%.cpp,$(BUILD_DIR)/%.o,$(CORE_SOURCES))
MAIN_OBJECT := $(patsubst $(SRC_DIR)/%.cpp,$(BUILD_DIR)/%.o,$(MAIN_SRC))
OBJECTS := $(CORE_OBJECTS) $(MAIN_OBJECT)
DEPS := $(OBJECTS:.o=.d)

CPPFLAGS += $(PKG_CFLAGS) $(WX_CXXFLAGS)
LDLIBS := $(PKG_LIBS) $(WX_LIBS) \
	-framework CoreAudio \
	-framework AudioToolbox \
	-framework AudioUnit \
	-framework CoreFoundation

.PHONY: all run clean info

all: $(TARGET)

run: $(TARGET)
	./$(TARGET)

$(TARGET): $(OBJECTS)
	$(CXX) $(LDFLAGS) $^ -o $@ $(LDLIBS)

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.cpp | $(BUILD_DIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -MMD -MP -c $< -o $@

$(BUILD_DIR):
	mkdir -p $@

info:
	@echo "Compiler  : $(CXX)"
	@echo "CXXFLAGS  : $(CXXFLAGS)"
	@echo "CPPFLAGS  : $(CPPFLAGS)"
	@echo "LDFLAGS   : $(LDFLAGS)"
	@echo "LDLIBS    : $(LDLIBS)"

clean:
	rm -rf $(BUILD_DIR) $(TARGET)

-include $(DEPS)
