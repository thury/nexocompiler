.DEFAULT_GOAL := default

.PHONY: default configure check distcheck

default: configure

configure:
	@echo "Running default configuration"

check: configure
	@echo "Running checks"

distcheck: check
	@echo "Running distribution checks"
