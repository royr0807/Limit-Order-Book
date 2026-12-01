CXX := clang++

# Debug & sanitizer build: catches UB, out-of-bounds, and bad implicit conversions
DBG_FLAGS := -std=c++20 -Iincludes -Wall -Wextra -Werror -O0 -gdwarf-4 \
             -fsanitize=address,undefined,implicit-conversion,local-bounds \
             -fsanitize-address-use-after-return=always \
             -fno-omit-frame-pointer -fno-optimize-sibling-calls

# Release & benchmark build: optimized for speed measurements (no sanitizers)
REL_FLAGS := -std=c++20 -Iincludes -Wall -Wextra -Werror -O3 -DNDEBUG

LIB_SRCS := src/order_book.cpp
LIB_OBJS := obj/order_book.o

EXEC_SRC := src/main.cpp
EXEC_OBJ := obj/main.o
EXEC_BIN := bin/exec

TEST_SRC := src/tests/tests.cpp
TEST_OBJ := obj/tests.o
TEST_BIN := bin/tests

BENCH_BIN := bin/bench

all: $(EXEC_BIN)

exec: $(EXEC_BIN)
tests: $(TEST_BIN)
bench: $(BENCH_BIN)

# Object files (debug)
obj/order_book.o: src/order_book.cpp includes/order_book.hpp | obj
	$(CXX) $(DBG_FLAGS) -c $< -o $@

obj/main.o: src/main.cpp includes/order_book.hpp | obj
	$(CXX) $(DBG_FLAGS) -c $< -o $@

obj/tests.o: src/tests/tests.cpp includes/order_book.hpp | obj
	$(CXX) $(DBG_FLAGS) -c $< -o $@

# Binaries (debug)
$(EXEC_BIN): $(LIB_OBJS) $(EXEC_OBJ) | bin
	$(CXX) $(DBG_FLAGS) $^ -o $@

$(TEST_BIN): $(LIB_OBJS) $(TEST_OBJ) | bin
	$(CXX) $(DBG_FLAGS) $^ -o $@

# Optimized benchmark binary (compiles fresh with REL_FLAGS)
$(BENCH_BIN): $(LIB_SRCS) $(EXEC_SRC) includes/order_book.hpp | bin
	$(CXX) $(REL_FLAGS) $(LIB_SRCS) $(EXEC_SRC) -o $@

bin obj:
	mkdir -p $@

.DEFAULT_GOAL := exec
.PHONY: all exec tests bench run-tests run-bench clean

run-tests: $(TEST_BIN)
	./$(TEST_BIN)

run-bench: $(BENCH_BIN)
	./$(BENCH_BIN)

clean:
	rm -rf bin/* obj/*
