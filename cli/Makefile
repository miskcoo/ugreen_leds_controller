
CC = g++
CFLAGS = -I. -O2 -Wall -static -std=c++17
TEST_CFLAGS = -I. -O2 -Wall -std=c++17
DEPS = i2c.h ugreen_leds.h dxp480t.h dxp480t_cli.h
OBJ = i2c.o i2c_discovery.o dxp480t.o dxp480t_cli.o ugreen_leds.o

%.o: %.cpp $(DEPS)
	$(CC) -c -o $@ $< $(CFLAGS)

ugreen_leds_cli: $(OBJ) ugreen_leds_cli.o
	$(CC) -o $@ $^ $(CFLAGS)

test_dxp480t: tests/dxp480t_test.cpp dxp480t.cpp dxp480t.h i2c.h
	$(CC) -o $@ tests/dxp480t_test.cpp dxp480t.cpp $(TEST_CFLAGS)

test_i2c_discovery: tests/i2c_discovery_test.cpp i2c_discovery.cpp i2c.h
	$(CC) -o $@ tests/i2c_discovery_test.cpp i2c_discovery.cpp $(TEST_CFLAGS)

.PHONY: test clean
test: ugreen_leds_cli test_dxp480t test_i2c_discovery
	./test_dxp480t
	./test_i2c_discovery
	sh tests/cli_smoke_test.sh

clean:
	rm -f $(OBJ) ugreen_leds_cli.o ugreen_leds_cli test_dxp480t test_i2c_discovery
