.PHONY: all build test runtime-test api-test clean
all: build
build:
	$(MAKE) -C compiler all
test: build
	$(MAKE) -C compiler test
runtime-test: build
	$(MAKE) -C compiler runtime-test
api-test: build
	python3 -m api.test_api
clean:
	$(MAKE) -C compiler clean
