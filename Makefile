CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -O2 -pthread
INCLUDE = -Iinclude
SRC = src/main.c src/scanner.c src/utils.c src/threadpool.c
TARGET = c-scan

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) $(INCLUDE) -o $(TARGET) $(SRC)

clean:
	rm -f $(TARGET) *.o src/*.o test/test_scan

test: $(TARGET)
	@echo "Building and running smoke test..."
	gcc -Wall -Wextra -std=c11 -O2 -pthread -Iinclude -o test/test_scan test/test_scan.c src/scanner.c src/utils.c src/threadpool.c
	./test/test_scan
