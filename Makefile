CXX      ?= g++
CXXFLAGS := -std=c++17 -Wall -Wextra -Werror -pedantic -g
TARGET   := nexo
SRCS     := main.cpp analizador_lexico.cpp parser.cpp ast_builder.cpp semantico.cpp codegen.cpp token.cpp diagnostico.cpp
OBJS     := $(SRCS:%.cpp=build/%.o)
DEPS     := $(OBJS:.o=.d)

# Las recetas empiezan con '>' en vez de TAB (mas dificil de romper al editar).
.RECIPEPREFIX := >

.DEFAULT_GOAL := default
.PHONY: default check distcheck clean

default: $(TARGET)

$(TARGET): $(OBJS)
>$(CXX) $(CXXFLAGS) -o $@ $^

build/%.o: %.cpp | build
>$(CXX) $(CXXFLAGS) -MMD -MP -c $< -o $@

build:
>mkdir -p build

check: $(TARGET)
>@echo "Running checks"
>sh tests/run_tests.sh ./$(TARGET)

# Compila desde cero y corre las pruebas: detecta dependencias que solo
# funcionaban porque habia objetos viejos.
distcheck: clean
>@echo "Running distribution checks"
>$(MAKE) check

clean:
>rm -rf build $(TARGET) $(TARGET).exe

-include $(DEPS)
