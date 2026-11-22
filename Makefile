NAME        := Gomoku
CXX         := g++

# directories
SRCDIR      := src
INCDIR      := include
OBJDIR      := obj
BINDIR      := bin

# sources
SOURCES     := $(shell find $(SRCDIR) -type f -name "*.cpp")
OBJECTS     := $(patsubst $(SRCDIR)/%.cpp,$(OBJDIR)/%.o,$(SOURCES))
DEPENDS     := $(OBJECTS:.o=.d)

# SFML (installed with Homebrew)
SFML_ROOT   := $(shell brew --prefix sfml)

# flags
CPPFLAGS    := -I$(INCDIR) -I$(SFML_ROOT)/include
CXXFLAGS    := -std=c++17 -O2 -Wall -Wextra -Werror
DEPFLAGS    := -MMD -MP
LDFLAGS     := -L$(SFML_ROOT)/lib
LDLIBS      := -lsfml-graphics -lsfml-window -lsfml-system

# tests: Google Test, linked with every object that does not need SFML
TEST_TARGET  := $(BINDIR)/GomokuTests
TEST_SOURCES := $(shell find tests -name "*.cpp")
TEST_HEADERS := $(shell find tests -name "*.hpp")
TEST_OBJECTS := $(filter $(OBJDIR)/core/% $(OBJDIR)/ai/% $(OBJDIR)/app/session.o,$(OBJECTS))
GTEST_ROOT    = $(shell brew --prefix googletest)

# colors
RESET       := \033[0m
GREEN       := \033[32m
CYAN        := \033[36m

.DEFAULT_GOAL := all

all: $(NAME)

$(NAME): $(OBJECTS)
	@echo "$(CYAN)Linking $(NAME)$(RESET)"
	$(CXX) $(OBJECTS) -o $@ $(LDFLAGS) $(LDLIBS)
	@echo "$(GREEN)Built $(NAME)$(RESET)"

$(OBJDIR)/%.o: $(SRCDIR)/%.cpp
	@mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(DEPFLAGS) -c $< -o $@

-include $(DEPENDS)

test: $(TEST_TARGET)
	@echo "$(CYAN)Running tests$(RESET)"
	@./$(TEST_TARGET)

$(TEST_TARGET): $(TEST_SOURCES) $(TEST_HEADERS) $(TEST_OBJECTS)
	@mkdir -p $(@D)
	@echo "$(CYAN)Compiling tests$(RESET)"
	$(CXX) $(CPPFLAGS) -I$(GTEST_ROOT)/include $(CXXFLAGS) $(TEST_SOURCES) $(TEST_OBJECTS) -o $@ \
		-L$(GTEST_ROOT)/lib -lgtest -lgtest_main -lpthread

# arena: two engine settings play each other, to measure playing strength (see tools/arena.cpp)
arena: $(BINDIR)/arena

$(BINDIR)/arena: tools/arena.cpp $(TEST_OBJECTS)
	@mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< $(filter $(OBJDIR)/core/% $(OBJDIR)/ai/%,$(OBJECTS)) -o $@

run: all
	@./$(NAME)

clean:
	@rm -rf $(OBJDIR)
	@echo "$(GREEN)Cleaned objects$(RESET)"

fclean: clean
	@rm -rf $(BINDIR) $(NAME)
	@echo "$(GREEN)Cleaned binaries$(RESET)"

re: fclean all

install-hooks:
	@cp scripts/pre-commit .git/hooks/pre-commit
	@chmod +x .git/hooks/pre-commit
	@echo "$(GREEN)Git hooks installed$(RESET)"

.PHONY: all test arena run clean fclean re install-hooks
