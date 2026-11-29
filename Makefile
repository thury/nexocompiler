.DEFAULT_GOAL := default

.PHONY: default configure check distcheck

default: configure

configure:
	@echo "Running default configuration"

check: configure
	@echo "Running checks"
	g++ -o main main.cpp -std=c++17 -Wall -Wextra -Werror -pedantic -g

distcheck: check
	@echo "Running distribution checks"
