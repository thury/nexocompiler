.DEFAULT_GOAL := default

.PHONY: default configure check distcheck

default: configure

configure:
	@echo "Running default configuration"

check: configure
	@echo "Running checks"
	gcc -o main main.cpp -std=c++11

distcheck: check
	@echo "Running distribution checks"
