TARGET = lab3
CXX = clang++
CXXFLAGS = -std=c++17 -Wall -Wextra -g -Iinclude

SOURCES = main.cpp \
          cell.cpp \
          game_field.cpp \
          robot.cpp \
          robot_factory.cpp \
          level.cpp \
          console_renderer.cpp \
          console_input.cpp \
          level_generator.cpp \
          ability.cpp \
          status.cpp \
          item.cpp

OBJDIR = objdir
OBJECTS := $(addprefix $(OBJDIR)/,$(SOURCES:.cpp=.o))

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CXX) $(CXXFLAGS) -o $@ $^

$(OBJECTS): | $(OBJDIR)

$(OBJDIR):
	mkdir -p $@

$(OBJDIR)/%.o: src/%.cpp
	$(CXX) $(CXXFLAGS) -o $@ -c $<

clean:
	rm -rf $(TARGET) $(OBJDIR)

.PHONY: all clean