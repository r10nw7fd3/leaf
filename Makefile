OUT := leaf
CXXFLAGS := -Wall -Wextra -std=c++20 -O2 -MMD -MP

SRC := $(wildcard src/*.cpp)
OBJ := $(subst src/,build/,$(SRC:.cpp=.o))
DEPS := $(OBJ:.o=.d)

_ := $(if $(filter clean,$(MAKECMDGOALS)), \
	$(info rm -rf build $(OUT) fibonacci fibonacci.lf.c) \
	$(shell rm -rf build $(OUT) fibonacci fibonacci.lf.c))

all: $(OUT)

$(OUT): $(OBJ)
	$(CXX) -o $(OUT) $(OBJ)

$(OBJ): | build

build:
	mkdir $@

build/%.o: src/%.cpp
	$(CXX) $(CXXFLAGS) -c -o $@ $<

clean:
	@:

fibonacci: fibonacci.lf $(OUT)
	./$(OUT) -out $@ -with-c src/libc_wrapper.c fibonacci.lf

.PHONY: all clean
.SUFFIXES:

-include $(DEPS)
