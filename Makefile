CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra
LDFLAGS = -lboost_context -lboost_coroutine -lpthread

SRC = line_counter.cpp

# Boost.Context submodule sources for segmented stack build
# Segmented stacks require the ucontext backend (fcontext only declares but
# never defines the segmented_stack fiber constructors)
BCTX_DIR = boost-context/src
SPLIT_FLAGS = -fsplit-stack -DBOOST_USE_SEGMENTED_STACKS -DBOOST_USE_UCONTEXT

all: default fixedsize protected pooled segmented fixedsize_small protected_small

default: $(SRC)
	$(CXX) $(CXXFLAGS) -DSTACK_DEFAULT -o line_counter_default $< $(LDFLAGS)

fixedsize: $(SRC)
	$(CXX) $(CXXFLAGS) -DSTACK_FIXEDSIZE -o line_counter_fixedsize $< $(LDFLAGS)

fixedsize_small: $(SRC)
	$(CXX) $(CXXFLAGS) -DSTACK_SMALL -o line_counter_fixedsize_small $< $(LDFLAGS)

protected: $(SRC)
	$(CXX) $(CXXFLAGS) -DSTACK_PROTECTED_FIXEDSIZE -o line_counter_protected $< $(LDFLAGS)

protected_small: $(SRC)
	$(CXX) $(CXXFLAGS) -DSTACK_PROTECTED_SMALL -o line_counter_protected_small $< $(LDFLAGS)

pooled: $(SRC)
	$(CXX) $(CXXFLAGS) -DSTACK_POOLED -o line_counter_pooled $< $(LDFLAGS)

# Build Boost.Context object files with segmented stack + ucontext support
stack_traits.o: $(BCTX_DIR)/posix/stack_traits.cpp
	$(CXX) $(CXXFLAGS) $(SPLIT_FLAGS) -c $< -o $@

fiber.o: $(BCTX_DIR)/fiber.cpp
	$(CXX) $(CXXFLAGS) $(SPLIT_FLAGS) -c $< -o $@

libboost_context_segmented.a: stack_traits.o fiber.o
	ar rcs $@ $^

# Link segmented target against the custom-built library instead of system libboost_context
segmented: $(SRC) libboost_context_segmented.a
	$(CXX) $(CXXFLAGS) $(SPLIT_FLAGS) -DSTACK_SEGMENTED -o line_counter_segmented $< -L. -lboost_context_segmented -lboost_coroutine -lpthread

clean:
	rm -f line_counter_default line_counter_fixedsize line_counter_protected line_counter_pooled line_counter_segmented line_counter_fixedsize_small line_counter_protected_small
	rm -f stack_traits.o fiber.o libboost_context_segmented.a

.PHONY: all default fixedsize protected pooled segmented clean fixedsize_small protected_small
