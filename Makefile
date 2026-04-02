# ==============================================================================
# Variables
# ==============================================================================

NAME        := MattDaemon
CXX         := clang++
# -MMD -MP automatically generate dependency files (.d) for the headers
CXXFLAGS    := -std=c++17 -Wall -Wextra -Werror -Iinclude -MMD -MP

SRC_DIR     := src
OBJ_DIR     := obj
INC_DIR     := include

# Grab all .cpp files in the src directory
SRCS        := $(wildcard $(SRC_DIR)/*.cpp)
# Translate src/%.cpp into obj/%.o
OBJS        := $(SRCS:$(SRC_DIR)/%.cpp=$(OBJ_DIR)/%.o)
# Translate obj/%.o into obj/%.d (for header dependency tracking)
DEPS        := $(OBJS:.o=.d)

# ==============================================================================
# Rules
# ==============================================================================

all: $(NAME)

# Link the final executable
$(NAME): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^
	@echo "Build successful: $(NAME)"

# Compile object files. The '| $(OBJ_DIR)' ensures the directory exists first.
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp | $(OBJ_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Create the obj directory if it doesn't exist
$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

# Remove object files and dependency files
clean:
	rm -rf $(OBJ_DIR)

# Remove everything, including the executable
fclean: clean
	rm -f $(NAME) compile_commands.json

# Completely rebuild the project
re: fclean all

# Include the auto-generated dependency files
# The '-' prefix prevents errors if the files don't exist yet
-include $(DEPS)

# Mark these targets as not being physical files
.PHONY: all clean fclean re
