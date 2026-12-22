CC      := zig cc
CFLAGS  := -std=c11 -Wall -Wextra -Wpedantic -Werror -g -fsanitize=address,undefined
BUILD   := .build

SRC := $(shell find src -name '*.c')
OBJ := $(SRC:src/%.c=$(BUILD)/%.o)

.PHONY: clean

$(BUILD)/main: $(OBJ)
	$(CC) $(CFLAGS) $^ -o $@

$(BUILD)/%.o: src/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf $(BUILD)
