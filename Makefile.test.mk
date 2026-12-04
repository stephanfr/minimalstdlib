# Copyright 2023 Stephan Friedl. All rights reserved.
# Use of this source code is governed by a BSD-style
# license that can be found in the LICENSE file.

include Makefile.native.mk

# ---------------------------------------------------------------------------
# Source directories
# ---------------------------------------------------------------------------
CORRECTNESS_SRC_DIR := test/correctness
FAILURE_MODE_SRC_DIR := test/failure_modes
PERFORMANCE_SRC_DIR := test/performance
HOST_PERF_SRC_DIR   := test/performance_host
SOAK_SRC_DIR        := test/soak
SHARED_SRC_DIR      := test/shared

# ---------------------------------------------------------------------------
# Build/output directories
# ---------------------------------------------------------------------------
CORRECTNESS_OBJ_DIR := test/build/correctness
FAILURE_MODE_OBJ_DIR := test/build/failure_modes
PERFORMANCE_OBJ_DIR := test/build/performance
HOST_PERF_OBJ_DIR   := test/build/performance_host
SOAK_OBJ_DIR        := test/build/soak
LIB_OBJ_DIR         := test/build/lib
COVERAGE_OBJ_DIR    := test/coverage/correctness
COVERAGE_LIB_OBJ_DIR := test/coverage/lib
ASAN_OBJ_DIR        := test/build-asan/correctness
ASAN_LIB_OBJ_DIR    := test/build-asan/lib
TSAN_OBJ_DIR        := test/build-tsan/correctness
TSAN_LIB_OBJ_DIR    := test/build-tsan/lib

# ---------------------------------------------------------------------------
# Executables
# ---------------------------------------------------------------------------
CORRECTNESS_EXE := $(CORRECTNESS_OBJ_DIR)/cpputest_correctness.exe
LOCKFREE_CORRECTNESS_EXE := $(CORRECTNESS_OBJ_DIR)/cpputest_lockfree_correctness.exe
FAILURE_MODE_EXE := $(FAILURE_MODE_OBJ_DIR)/cpputest_failure_modes.exe
PERFORMANCE_EXE := $(PERFORMANCE_OBJ_DIR)/cpputest_performance.exe
HOST_PERF_EXE   := $(HOST_PERF_OBJ_DIR)/std_containers_perf.exe
SOAK_EXE        := $(SOAK_OBJ_DIR)/cpputest_soak.exe
COVERAGE_EXE    := $(COVERAGE_OBJ_DIR)/cpputest_correctness_coverage.exe
ASAN_CORRECTNESS_EXE          := $(ASAN_OBJ_DIR)/cpputest_correctness_asan.exe
ASAN_LOCKFREE_CORRECTNESS_EXE := $(ASAN_OBJ_DIR)/cpputest_lockfree_correctness_asan.exe
TSAN_CORRECTNESS_EXE          := $(TSAN_OBJ_DIR)/cpputest_correctness_tsan.exe
TSAN_LOCKFREE_CORRECTNESS_EXE := $(TSAN_OBJ_DIR)/cpputest_lockfree_correctness_tsan.exe

# ---------------------------------------------------------------------------
# Compiler / flag settings
# ---------------------------------------------------------------------------
CDEFINES     := -D__MINIMAL_STD_TEST__
FAILURE_MODE_DEFINES := $(CDEFINES) -DMINIMAL_STD_FAILURE_POLICY=MINIMAL_STD_FAILURE_POLICY_TEST -DMINIMAL_STD_ALLOCATION_FAILURE_POLICY=MINIMAL_STD_ALLOCATION_FAILURE_POLICY_TRAP
INCLUDE_DIRS := -I. -Iinclude -Itest/shared -I$(CPPUTEST_PATH)/include $(INCLUDE_DIRS)
DEPFLAGS     := -MMD -MP

MINIMALCLIB_DIR ?= ../minimalclib
LDLIBS   := -L$(MINIMALCLIB_DIR)/lib/$(NATIVE_BUILD_DIR) -lminimalclib
TEST_LIB := -L$(CPPUTEST_PATH)/lib -lCppUTest -lCppUTestExt

# ---------------------------------------------------------------------------
# Source file lists
# ---------------------------------------------------------------------------
SHARED_SRC      := $(wildcard $(SHARED_SRC_DIR)/*.cpp)
ALL_CORRECTNESS_SRC := $(wildcard $(CORRECTNESS_SRC_DIR)/*.cpp)
FAILURE_MODE_SRC := $(wildcard $(FAILURE_MODE_SRC_DIR)/*.cpp)
PERFORMANCE_SRC := $(wildcard $(PERFORMANCE_SRC_DIR)/*.cpp)
SOAK_SRC        := $(wildcard $(SOAK_SRC_DIR)/*.cpp)
HOST_PERF_SRC   := $(wildcard $(HOST_PERF_SRC_DIR)/*.cpp)

# Library sources (compiled into every test binary)
LIB_SRC := $(CPP_SRC)

# ---------------------------------------------------------------------------
# Object file lists — each binary gets its own object directory to avoid
# conflicts when the same shared source is compiled with different flags.
# ---------------------------------------------------------------------------
LOCKFREE_CORRECTNESS_SRC := \
	$(CORRECTNESS_SRC_DIR)/lockfree_single_arena_memory_resource_test.cpp \
	$(CORRECTNESS_SRC_DIR)/lockfree_single_arena_memory_resource_multithread_test.cpp
CORRECTNESS_SRC     := $(filter-out $(LOCKFREE_CORRECTNESS_SRC), $(ALL_CORRECTNESS_SRC))

CORRECTNESS_OBJ := $(patsubst $(CORRECTNESS_SRC_DIR)/%.cpp,$(CORRECTNESS_OBJ_DIR)/%.o,\
	                  $(CORRECTNESS_SRC)) \
	               $(patsubst $(SHARED_SRC_DIR)/%.cpp,$(CORRECTNESS_OBJ_DIR)/shared_%.o,\
	                  $(SHARED_SRC))

LOCKFREE_CORRECTNESS_OBJ := $(patsubst $(CORRECTNESS_SRC_DIR)/%.cpp,$(CORRECTNESS_OBJ_DIR)/%.o,\
	                          $(LOCKFREE_CORRECTNESS_SRC)) \
	                        $(CORRECTNESS_OBJ_DIR)/cpputest_correctness_main.o \
	                        $(patsubst $(SHARED_SRC_DIR)/%.cpp,$(CORRECTNESS_OBJ_DIR)/shared_%.o,$(SHARED_SRC))
FAILURE_MODE_OBJ := $(patsubst $(FAILURE_MODE_SRC_DIR)/%.cpp,$(FAILURE_MODE_OBJ_DIR)/%.o,\
	                  $(FAILURE_MODE_SRC))
PERFORMANCE_OBJ := $(patsubst $(PERFORMANCE_SRC_DIR)/%.cpp,$(PERFORMANCE_OBJ_DIR)/%.o,\
	                  $(PERFORMANCE_SRC)) \
	               $(patsubst $(SHARED_SRC_DIR)/%.cpp,$(PERFORMANCE_OBJ_DIR)/shared_%.o,\
	                  $(SHARED_SRC))

# External reference-implementation runners append to PERFORMANCE_OBJ.
include test/performance/external/Makefile
SOAK_OBJ        := $(patsubst $(SOAK_SRC_DIR)/%.cpp,$(SOAK_OBJ_DIR)/%.o,\
	                  $(SOAK_SRC)) \
	               $(patsubst $(SHARED_SRC_DIR)/%.cpp,$(SOAK_OBJ_DIR)/shared_%.o,\
	                  $(SHARED_SRC))
HOST_PERF_OBJ   := $(patsubst $(HOST_PERF_SRC_DIR)/%.cpp,$(HOST_PERF_OBJ_DIR)/%.o,$(HOST_PERF_SRC))

LIB_OBJ         := $(patsubst $(CPP_SRC_DIR)/%.cpp,$(LIB_OBJ_DIR)/%.o,$(LIB_SRC))

COVERAGE_OBJ    := $(patsubst $(CORRECTNESS_SRC_DIR)/%.cpp,$(COVERAGE_OBJ_DIR)/%.o,\
	                  $(ALL_CORRECTNESS_SRC)) \
	               $(patsubst $(SHARED_SRC_DIR)/%.cpp,$(COVERAGE_OBJ_DIR)/shared_%.o,\
	                  $(SHARED_SRC))
COVERAGE_LIB_OBJ := $(patsubst $(CPP_SRC_DIR)/%.cpp,$(COVERAGE_LIB_OBJ_DIR)/%.o,$(LIB_SRC))

ASAN_CORRECTNESS_OBJ          := $(patsubst $(CORRECTNESS_OBJ_DIR)/%,$(ASAN_OBJ_DIR)/%,$(CORRECTNESS_OBJ))
ASAN_LOCKFREE_CORRECTNESS_OBJ := $(patsubst $(CORRECTNESS_OBJ_DIR)/%,$(ASAN_OBJ_DIR)/%,$(LOCKFREE_CORRECTNESS_OBJ))
ASAN_LIB_OBJ                  := $(patsubst $(CPP_SRC_DIR)/%.cpp,$(ASAN_LIB_OBJ_DIR)/%.o,$(LIB_SRC))

TSAN_CORRECTNESS_OBJ          := $(patsubst $(CORRECTNESS_OBJ_DIR)/%,$(TSAN_OBJ_DIR)/%,$(CORRECTNESS_OBJ))
TSAN_LOCKFREE_CORRECTNESS_OBJ := $(patsubst $(CORRECTNESS_OBJ_DIR)/%,$(TSAN_OBJ_DIR)/%,$(LOCKFREE_CORRECTNESS_OBJ))
TSAN_LIB_OBJ                  := $(patsubst $(CPP_SRC_DIR)/%.cpp,$(TSAN_LIB_OBJ_DIR)/%.o,$(LIB_SRC))

DEP_FILES := $(CORRECTNESS_OBJ:.o=.d) \
	$(LOCKFREE_CORRECTNESS_OBJ:.o=.d) \
	$(FAILURE_MODE_OBJ:.o=.d) \
	$(PERFORMANCE_OBJ:.o=.d) \
	$(SOAK_OBJ:.o=.d) \
	$(HOST_PERF_OBJ:.o=.d) \
	$(LIB_OBJ:.o=.d) \
	$(COVERAGE_OBJ:.o=.d) \
	$(COVERAGE_LIB_OBJ:.o=.d) \
	$(ASAN_CORRECTNESS_OBJ:.o=.d) \
	$(ASAN_LOCKFREE_CORRECTNESS_OBJ:.o=.d) \
	$(ASAN_LIB_OBJ:.o=.d) \
	$(TSAN_CORRECTNESS_OBJ:.o=.d) \
	$(TSAN_LOCKFREE_CORRECTNESS_OBJ:.o=.d) \
	$(TSAN_LIB_OBJ:.o=.d)

# ---------------------------------------------------------------------------
# Phony targets
# ---------------------------------------------------------------------------
.PHONY: test test-correctness test-compile-checks test-failure-modes test-config-matrix test-performance test-performance-comparison test-performance-host-std test-soak test-coverage clean_test test-correctness-asan test-correctness-tsan test-correctness-clang

# ---------------------------------------------------------------------------
# Aggregate targets
# ---------------------------------------------------------------------------
test: test-correctness test-performance test-soak

test-correctness: lib $(CORRECTNESS_EXE) $(LOCKFREE_CORRECTNESS_EXE) test-compile-checks
	./$(CORRECTNESS_EXE)
	./$(LOCKFREE_CORRECTNESS_EXE)

#  Code that must not compile
COMPILE_CHECKS := $(wildcard test/compile_checks/*.cpp)

test-compile-checks:
	@for file in $(COMPILE_CHECKS); do \
		test/compile_checks/run_compile_checks.sh $$file $(CC) $(INCLUDE_DIRS) $(CPP_FLAGS) -Werror=unused-result || exit 1; \
	done

#  allocator_may_return_null: the allocator model asks malloc-backed resources for impossible sizes and expects
#      nullptr, as malloc returns; by default the sanitizers abort on such a request instead.
test-correctness-asan: $(ASAN_CORRECTNESS_EXE) $(ASAN_LOCKFREE_CORRECTNESS_EXE)
	ASAN_OPTIONS=detect_leaks=0:allocator_may_return_null=1 ./$(ASAN_CORRECTNESS_EXE)
	ASAN_OPTIONS=detect_leaks=0:allocator_may_return_null=1 ./$(ASAN_LOCKFREE_CORRECTNESS_EXE)

test-correctness-tsan: $(TSAN_CORRECTNESS_EXE) $(TSAN_LOCKFREE_CORRECTNESS_EXE)
	TSAN_OPTIONS=allocator_may_return_null=1 setarch $$(uname -m) -R ./$(TSAN_CORRECTNESS_EXE)
	TSAN_OPTIONS=allocator_may_return_null=1 setarch $$(uname -m) -R ./$(TSAN_LOCKFREE_CORRECTNESS_EXE)

#  The correctness suites built with clang (CLANG_CXX), in their own object directories
CLANG_CXX       ?= clang++
CLANG_BUILD_DIR := test/build-clang

test-correctness-clang:
	$(MAKE) -f Makefile.test.mk CC=$(CLANG_CXX) LD=$(CLANG_CXX) \
		CPPUTEST_PATH=$(CPPUTEST_PATH) MINIMALCLIB_DIR=$(MINIMALCLIB_DIR) \
		CORRECTNESS_OBJ_DIR=$(CLANG_BUILD_DIR)/correctness LIB_OBJ_DIR=$(CLANG_BUILD_DIR)/lib \
		$(CLANG_BUILD_DIR)/correctness/cpputest_correctness.exe $(CLANG_BUILD_DIR)/correctness/cpputest_lockfree_correctness.exe
	./$(CLANG_BUILD_DIR)/correctness/cpputest_correctness.exe
	./$(CLANG_BUILD_DIR)/correctness/cpputest_lockfree_correctness.exe

test-failure-modes: lib $(FAILURE_MODE_EXE)
	./$(FAILURE_MODE_EXE)

#  The correctness suites under each non-default build setting (see test/run_config_matrix.sh)
test-config-matrix: lib
	MAKE_ARGS="CPPUTEST_PATH=$(CPPUTEST_PATH) MINIMALCLIB_DIR=$(MINIMALCLIB_DIR)" test/run_config_matrix.sh

#  The lock-free vs. std comparison takes ~15 minutes and is run on demand (test-performance-comparison), not in CI.
test-performance: lib $(PERFORMANCE_EXE)
	./$(PERFORMANCE_EXE) -xg LockfreeVsStdComparisonPerformanceTests

test-performance-comparison: lib $(PERFORMANCE_EXE)
	./$(PERFORMANCE_EXE) -g LockfreeVsStdComparisonPerformanceTests

test-performance-host-std: $(HOST_PERF_EXE)
	./$(HOST_PERF_EXE)

test-soak: lib $(SOAK_EXE)
	./$(SOAK_EXE)

test-coverage:
	$(MAKE) -f Makefile.test.mk clean_test
	$(MAKE) -f Makefile.test.mk $(COVERAGE_EXE)
	cd $(COVERAGE_OBJ_DIR) && \
	gcov ../../$(CORRECTNESS_SRC_DIR)/cpputest_correctness_main.cpp --object-directory . > /dev/null ; \
	lcov --capture --directory . --output-file test_coverage.info --ignore-errors mismatch,negative ; \
	lcov --remove test_coverage.info '/usr/include/*' '$(CPPUTEST_PATH)/*' \
	     --output-file test_coverage_filtered.info --ignore-errors unused ; \
	genhtml test_coverage_filtered.info --output-directory coverage_report ; \
	rm -f test_coverage.info test_coverage_filtered.info *.gcov
	find $(COVERAGE_OBJ_DIR) $(COVERAGE_LIB_OBJ_DIR) -name "*.o" -o -name "*.gcno" -o -name "*.gcda" | xargs rm -f
	rm -f $(COVERAGE_EXE)
	rm -f *.gcov *##*.gcov

# ---------------------------------------------------------------------------
# Link rules
# ---------------------------------------------------------------------------
$(CORRECTNESS_EXE): $(LIB_OBJ) $(CORRECTNESS_OBJ)
	$(LD) $(TEST_LDFLAGS) $(LIB_OBJ) $(CORRECTNESS_OBJ) $(LDLIBS) $(TEST_LIB) -o $@

$(LOCKFREE_CORRECTNESS_EXE): $(LIB_OBJ) $(LOCKFREE_CORRECTNESS_OBJ)
	$(LD) $(TEST_LDFLAGS) $(LIB_OBJ) $(LOCKFREE_CORRECTNESS_OBJ) $(LDLIBS) $(TEST_LIB) -o $@

$(FAILURE_MODE_EXE): $(LIB_OBJ) $(FAILURE_MODE_OBJ)
	$(LD) $(TEST_LDFLAGS) $(LIB_OBJ) $(FAILURE_MODE_OBJ) $(LDLIBS) $(TEST_LIB) -o $@

$(PERFORMANCE_EXE): $(LIB_OBJ) $(PERFORMANCE_OBJ)
	$(LD) $(TEST_LDFLAGS) $(LIB_OBJ) $(PERFORMANCE_OBJ) $(LDLIBS) $(TEST_LIB) -o $@

$(SOAK_EXE): $(LIB_OBJ) $(SOAK_OBJ)
	$(LD) $(TEST_LDFLAGS) $(LIB_OBJ) $(SOAK_OBJ) $(LDLIBS) $(TEST_LIB) -o $@

$(HOST_PERF_EXE): $(HOST_PERF_OBJ)
	$(LD) $(TEST_LDFLAGS) $(HOST_PERF_OBJ) -lpthread -o $@

$(COVERAGE_EXE): $(COVERAGE_LIB_OBJ) $(COVERAGE_OBJ)
	$(LD) $(COVERAGE_LIB_OBJ) $(COVERAGE_OBJ) $(LDLIBS) $(TEST_LIB) -lgcov -o $@
	./$(COVERAGE_EXE)

$(ASAN_CORRECTNESS_EXE): $(ASAN_LIB_OBJ) $(ASAN_CORRECTNESS_OBJ)
	$(LD) $(ASAN_LDFLAGS) $(ASAN_LIB_OBJ) $(ASAN_CORRECTNESS_OBJ) $(LDLIBS) $(TEST_LIB) -o $@

$(ASAN_LOCKFREE_CORRECTNESS_EXE): $(ASAN_LIB_OBJ) $(ASAN_LOCKFREE_CORRECTNESS_OBJ)
	$(LD) $(ASAN_LDFLAGS) $(ASAN_LIB_OBJ) $(ASAN_LOCKFREE_CORRECTNESS_OBJ) $(LDLIBS) $(TEST_LIB) -o $@

$(TSAN_CORRECTNESS_EXE): $(TSAN_LIB_OBJ) $(TSAN_CORRECTNESS_OBJ)
	$(LD) $(TSAN_LDFLAGS) $(TSAN_LIB_OBJ) $(TSAN_CORRECTNESS_OBJ) $(LDLIBS) $(TEST_LIB) -o $@

$(TSAN_LOCKFREE_CORRECTNESS_EXE): $(TSAN_LIB_OBJ) $(TSAN_LOCKFREE_CORRECTNESS_OBJ)
	$(LD) $(TSAN_LDFLAGS) $(TSAN_LIB_OBJ) $(TSAN_LOCKFREE_CORRECTNESS_OBJ) $(LDLIBS) $(TEST_LIB) -o $@

# ---------------------------------------------------------------------------
# Compile rules — correctness
# ---------------------------------------------------------------------------
$(CORRECTNESS_OBJ_DIR)/%.o: $(CORRECTNESS_SRC_DIR)/%.cpp
	@/bin/mkdir -p $(CORRECTNESS_OBJ_DIR)
	$(CC) $(INCLUDE_DIRS) $(CPP_FLAGS) $(TEST_OPTIMIZATION_FLAGS) $(TEST_CPP_FLAGS) $(CDEFINES) $(DEPFLAGS) -c $< -o $@

$(CORRECTNESS_OBJ_DIR)/shared_%.o: $(SHARED_SRC_DIR)/%.cpp
	@/bin/mkdir -p $(CORRECTNESS_OBJ_DIR)
	$(CC) $(INCLUDE_DIRS) $(CPP_FLAGS) $(TEST_OPTIMIZATION_FLAGS) $(TEST_CPP_FLAGS) $(CDEFINES) $(DEPFLAGS) -c $< -o $@

# ---------------------------------------------------------------------------
# Compile rules — failure modes
# ---------------------------------------------------------------------------
$(FAILURE_MODE_OBJ_DIR)/%.o: $(FAILURE_MODE_SRC_DIR)/%.cpp
	@/bin/mkdir -p $(FAILURE_MODE_OBJ_DIR)
	$(CC) $(INCLUDE_DIRS) $(CPP_FLAGS) $(TEST_OPTIMIZATION_FLAGS) $(TEST_CPP_FLAGS) $(FAILURE_MODE_DEFINES) $(DEPFLAGS) -c $< -o $@

# ---------------------------------------------------------------------------
# Compile rules — performance
# ---------------------------------------------------------------------------
$(PERFORMANCE_OBJ_DIR)/%.o: $(PERFORMANCE_SRC_DIR)/%.cpp
	@/bin/mkdir -p $(PERFORMANCE_OBJ_DIR)
	$(CC) $(INCLUDE_DIRS) $(CPP_FLAGS) $(TEST_OPTIMIZATION_FLAGS) $(TEST_CPP_FLAGS) $(CDEFINES) $(DEPFLAGS) -c $< -o $@

$(PERFORMANCE_OBJ_DIR)/shared_%.o: $(SHARED_SRC_DIR)/%.cpp
	@/bin/mkdir -p $(PERFORMANCE_OBJ_DIR)
	$(CC) $(INCLUDE_DIRS) $(CPP_FLAGS) $(TEST_OPTIMIZATION_FLAGS) $(TEST_CPP_FLAGS) $(CDEFINES) $(DEPFLAGS) -c $< -o $@

# ---------------------------------------------------------------------------
# Compile rules — soak
# ---------------------------------------------------------------------------
$(SOAK_OBJ_DIR)/%.o: $(SOAK_SRC_DIR)/%.cpp
	@/bin/mkdir -p $(SOAK_OBJ_DIR)
	$(CC) $(INCLUDE_DIRS) $(CPP_FLAGS) $(TEST_OPTIMIZATION_FLAGS) $(TEST_CPP_FLAGS) $(CDEFINES) $(DEPFLAGS) -c $< -o $@

$(SOAK_OBJ_DIR)/shared_%.o: $(SHARED_SRC_DIR)/%.cpp
	@/bin/mkdir -p $(SOAK_OBJ_DIR)
	$(CC) $(INCLUDE_DIRS) $(CPP_FLAGS) $(TEST_OPTIMIZATION_FLAGS) $(TEST_CPP_FLAGS) $(CDEFINES) $(DEPFLAGS) -c $< -o $@

# ---------------------------------------------------------------------------
# Compile rules — host-only std performance
# Avoid -Iinclude and -I../minimalclib/include to keep host STL independent
# from minimalstdlib header overlays.
# ---------------------------------------------------------------------------
$(HOST_PERF_OBJ_DIR)/%.o: $(HOST_PERF_SRC_DIR)/%.cpp
	@/bin/mkdir -p $(HOST_PERF_OBJ_DIR)
	$(CC) -I. $(CPP_FLAGS) $(TEST_OPTIMIZATION_FLAGS) $(TEST_CPP_FLAGS) $(DEPFLAGS) -c $< -o $@

# ---------------------------------------------------------------------------
# Compile rules — library (shared across all test binaries)
# ---------------------------------------------------------------------------
$(LIB_OBJ_DIR)/%.o: $(CPP_SRC_DIR)/%.cpp
	@/bin/mkdir -p $(LIB_OBJ_DIR)
	$(CC) $(INCLUDE_DIRS) $(CPP_FLAGS) $(TEST_OPTIMIZATION_FLAGS) $(TEST_CPP_FLAGS) $(CDEFINES) $(DEPFLAGS) -c $< -o $@

# ---------------------------------------------------------------------------
# Compile rules — coverage (correctness only)
# ---------------------------------------------------------------------------
$(COVERAGE_OBJ_DIR)/%.o: $(CORRECTNESS_SRC_DIR)/%.cpp
	@/bin/mkdir -p $(COVERAGE_OBJ_DIR)
	$(CC) $(INCLUDE_DIRS) $(CPP_FLAGS) $(COVERAGE_OPTIMIZATION_FLAGS) $(COVERAGE_CPP_FLAGS) $(CDEFINES) $(DEPFLAGS) -c $< -o $@

$(COVERAGE_OBJ_DIR)/shared_%.o: $(SHARED_SRC_DIR)/%.cpp
	@/bin/mkdir -p $(COVERAGE_OBJ_DIR)
	$(CC) $(INCLUDE_DIRS) $(CPP_FLAGS) $(COVERAGE_OPTIMIZATION_FLAGS) $(COVERAGE_CPP_FLAGS) $(CDEFINES) $(DEPFLAGS) -c $< -o $@

$(COVERAGE_LIB_OBJ_DIR)/%.o: $(CPP_SRC_DIR)/%.cpp
	@/bin/mkdir -p $(COVERAGE_LIB_OBJ_DIR)
	$(CC) $(INCLUDE_DIRS) $(CPP_FLAGS) $(COVERAGE_OPTIMIZATION_FLAGS) $(COVERAGE_CPP_FLAGS) $(CDEFINES) $(DEPFLAGS) -c $< -o $@

-include $(DEP_FILES)


# ---------------------------------------------------------------------------
# Compile rules — sanitizers
# ---------------------------------------------------------------------------
$(ASAN_OBJ_DIR)/%.o: $(CORRECTNESS_SRC_DIR)/%.cpp
	@/bin/mkdir -p $(ASAN_OBJ_DIR)
	$(CC) $(INCLUDE_DIRS) $(CPP_FLAGS) $(ASAN_OPTIMIZATION_FLAGS) $(ASAN_CPP_FLAGS) $(CDEFINES) $(DEPFLAGS) -c $< -o $@

$(ASAN_OBJ_DIR)/shared_%.o: $(SHARED_SRC_DIR)/%.cpp
	@/bin/mkdir -p $(ASAN_OBJ_DIR)
	$(CC) $(INCLUDE_DIRS) $(CPP_FLAGS) $(ASAN_OPTIMIZATION_FLAGS) $(ASAN_CPP_FLAGS) $(CDEFINES) $(DEPFLAGS) -c $< -o $@

$(ASAN_LIB_OBJ_DIR)/%.o: $(CPP_SRC_DIR)/%.cpp
	@/bin/mkdir -p $(ASAN_LIB_OBJ_DIR)
	$(CC) $(INCLUDE_DIRS) $(CPP_FLAGS) $(ASAN_OPTIMIZATION_FLAGS) $(ASAN_CPP_FLAGS) $(CDEFINES) $(DEPFLAGS) -c $< -o $@

$(TSAN_OBJ_DIR)/%.o: $(CORRECTNESS_SRC_DIR)/%.cpp
	@/bin/mkdir -p $(TSAN_OBJ_DIR)
	$(CC) $(INCLUDE_DIRS) $(CPP_FLAGS) $(TSAN_OPTIMIZATION_FLAGS) $(TSAN_CPP_FLAGS) $(CDEFINES) $(DEPFLAGS) -c $< -o $@

$(TSAN_OBJ_DIR)/shared_%.o: $(SHARED_SRC_DIR)/%.cpp
	@/bin/mkdir -p $(TSAN_OBJ_DIR)
	$(CC) $(INCLUDE_DIRS) $(CPP_FLAGS) $(TSAN_OPTIMIZATION_FLAGS) $(TSAN_CPP_FLAGS) $(CDEFINES) $(DEPFLAGS) -c $< -o $@

$(TSAN_LIB_OBJ_DIR)/%.o: $(CPP_SRC_DIR)/%.cpp
	@/bin/mkdir -p $(TSAN_LIB_OBJ_DIR)
	$(CC) $(INCLUDE_DIRS) $(CPP_FLAGS) $(TSAN_OPTIMIZATION_FLAGS) $(TSAN_CPP_FLAGS) $(CDEFINES) $(DEPFLAGS) -c $< -o $@

# ---------------------------------------------------------------------------
# Clean
# ---------------------------------------------------------------------------
clean_test:
	/bin/rm -rf test/build test/build-asan test/build-tsan test/coverage > /dev/null 2> /dev/null || true
	/bin/mkdir -p $(CORRECTNESS_OBJ_DIR) > /dev/null 2> /dev/null || true
	/bin/mkdir -p $(FAILURE_MODE_OBJ_DIR) > /dev/null 2> /dev/null || true
	/bin/mkdir -p $(PERFORMANCE_OBJ_DIR) > /dev/null 2> /dev/null || true
	/bin/mkdir -p $(HOST_PERF_OBJ_DIR) > /dev/null 2> /dev/null || true
	/bin/mkdir -p $(SOAK_OBJ_DIR) > /dev/null 2> /dev/null || true
	/bin/mkdir -p $(LIB_OBJ_DIR) > /dev/null 2> /dev/null || true
	/bin/mkdir -p $(COVERAGE_OBJ_DIR) > /dev/null 2> /dev/null || true
	/bin/mkdir -p $(COVERAGE_LIB_OBJ_DIR) > /dev/null 2> /dev/null || true
	/bin/mkdir -p build/x64 > /dev/null 2> /dev/null || true
	/bin/mkdir -p lib/x64 > /dev/null 2> /dev/null || true
	/bin/mkdir -p test/performance/reports > /dev/null 2> /dev/null || true

echo:
	@echo "Correctness sources:  " $(CORRECTNESS_SRC)
	@echo "Performance sources:  " $(PERFORMANCE_SRC)
	@echo "Soak sources:         " $(SOAK_SRC)
	@echo "Library sources:      " $(LIB_SRC)

