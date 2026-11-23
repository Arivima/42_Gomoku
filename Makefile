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

# Libraries: found with pkg-config when it knows them (Linux, or macOS with pkg-config),
# otherwise in their Homebrew folder (macOS).
#   $(call lib_flags,<pkg-config names>,<brew formula>,<-l flags>)
lib_flags = $(shell pkg-config --cflags --libs $(1) 2>/dev/null || \
              { p=`brew --prefix $(2) 2>/dev/null` && echo "-I$$p/include -L$$p/lib $(3)"; })

SFML_FLAGS  := $(call lib_flags,sfml-graphics sfml-window sfml-system,sfml,-lsfml-graphics -lsfml-window -lsfml-system)
ifeq ($(strip $(SFML_FLAGS)),)
$(error SFML 3 introuvable. macOS : brew install sfml. Linux : installer SFML 3 et pkg-config)
endif

# flags
CPPFLAGS    := -I$(INCDIR) $(filter -I% -D%,$(SFML_FLAGS))
CXXFLAGS    := -std=c++17 -O2 -Wall -Wextra -Werror
DEPFLAGS    := -MMD -MP
LDLIBS      := $(filter-out -I% -D%,$(SFML_FLAGS)) -lpthread

# tests: Google Test, linked with every object that does not need SFML
TEST_TARGET  := $(BINDIR)/GomokuTests
TEST_SOURCES := $(shell find tests -name "*.cpp")
TEST_HEADERS := $(shell find tests -name "*.hpp")
TEST_OBJECTS := $(filter $(OBJDIR)/core/% $(OBJDIR)/ai/% $(OBJDIR)/app/session.o,$(OBJECTS))
GTEST_FLAGS   = $(call lib_flags,gtest_main,googletest,-lgtest -lgtest_main)

# colors
RESET       := \033[0m
GREEN       := \033[32m
CYAN        := \033[36m

.DEFAULT_GOAL := all

all: $(NAME)

$(NAME): $(OBJECTS)
	@echo "$(CYAN)Linking $(NAME)$(RESET)"
	$(CXX) $(OBJECTS) -o $@ $(LDLIBS)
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
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(TEST_SOURCES) $(TEST_OBJECTS) -o $@ $(GTEST_FLAGS) -lpthread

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
