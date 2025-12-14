# C-SCAN

## Project Description

C-SCAN is a command-line tool written in C that scans a target computer to find which TCP ports are open. It uses non-blocking socket connections and a configurable thread pool to scan many ports concurrently without slowing down. Each connection has a short timeout so closed or filtered ports don't delay the scan. The program reports detected open ports and writes results to timestamped report files. This project demonstrates C programming concepts like dynamic memory, pointers, networking (sockets), multi-threading (pthreads), modular design, and I/O multiplexing.

## Main Features / Functionalities

- Accepts a hostname or IP address and a port range to scan.
- Uses non-blocking sockets (`fcntl`, `select`) to control timeouts per port.
- **Concurrent scanning** with configurable worker threads (`-c` flag).
- Displays results in real-time and saves a timestamped report file.
- Verbose mode (`-v`) shows both open and closed ports.
- Graceful fallback to sequential scanning if thread pool creation fails.

## C Programming Concepts Used

- **Non-Blocking I/O**: Using `fcntl` and `select` for timed socket operations.
- **Networking**: Working with sockets (`socket`, `connect`, `getaddrinfo`, `close`, `select`).
- **Multi-threading**: POSIX threads (`pthread`), mutexes, condition variables, worker thread pool pattern.
- **Dynamic Memory & Pointers**: `malloc`, `free` for flexible data structures.
- **Structures, Enums, and Macros**: Clean, modular code organization.
- **File I/O**: Writing timestamped reports and handling file operations.

## Expected Output / User Interface

Text-based command-line interface showing scanning progress and results. Example:

```
Scanning example.com ports 80-443 with 2000 ms timeout...
[+] example.com:80
[+] example.com:443

Report saved to 'reports/' directory.

Scan complete: 2 port(s) open.
```

Detailed results are also saved to a timestamped file in the `reports/` directory.

## Plan & Implementation

| Feature                              | Status     |
| ------------------------------------ | ---------- |
| Basic port scan & input handling     | ✅ Complete |
| Non-blocking I/O & timeout support   | ✅ Complete |
| Thread pool & concurrent scanning    | ✅ Complete |
| Timestamped reporting                | ✅ Complete |

## Build & Test

### Requirements
- GCC or Clang compiler with pthread support
- POSIX-compatible system (Linux, macOS, or WSL on Windows)

### Build Steps

```sh
make
```

Or manually:
```sh
gcc -Wall -Wextra -std=c11 -O2 -pthread -Iinclude -o c-scan \
    src/main.c src/scanner.c src/utils.c src/threadpool.c
```

## Usage

### Basic Scan (Single-threaded)

```sh
./c-scan <host> <start-port> <end-port> <timeout_ms>
```

Example:
```sh
./c-scan example.com 80 443 3000
```

### Concurrent Scan (Multiple Workers)

```sh
./c-scan <host> <start-port> <end-port> <timeout_ms> -c <concurrency>
```

Example (scan with 8 worker threads):
```sh
./c-scan example.com 1 1024 2000 -c 8
```

### Verbose Mode (Show Closed Ports Too)

```sh
./c-scan <host> <start-port> <end-port> <timeout_ms> -v
```

Example (verbose + concurrent):
```sh
./c-scan localhost 20 100 1500 -c 4 -v
```

### Full CLI Options

| Flag | Description |
|------|-------------|
| `-v`, `--verbose` | Print closed/filtered ports in addition to open ones |
| `-c <N>` | Number of concurrent worker threads (default: 1) |

## Testing

Run the smoke test:

```sh
make test
```

This compiles and runs a minimal test that verifies the scanner can link and execute.

## Implementation Notes

- **Thread Pool**: Uses a circular queue (max 10,000 jobs) and configurable worker threads. Workers process jobs concurrently.
- **Non-blocking Connect**: Each port probe uses `fcntl` to set non-blocking mode, `connect()` to initiate, and `select()` to wait with timeout.
- **Report Files**: Timestamped reports are created in a `reports/` directory (auto-created if needed).
- **Fallback**: If thread pool creation fails, the scanner automatically falls back to sequential (single-threaded) mode.
- **Portability**: Code uses POSIX sockets and threads. On native Windows, requires WSL or MSYS2.

## Important Legal & Ethics Notice

⚠️ **Port scanning can be intrusive and may be illegal if performed without explicit authorization.**

- **Only scan systems you own or have explicit written permission to test.**
- Unauthorized port scanning may violate laws such as the Computer Fraud and Abuse Act (CFAA) in the US and similar laws in other countries.
- This tool is provided for educational and authorized penetration testing purposes only.
- Always respect applicable laws and obtain proper authorization before conducting any security testing.

**If you are unsure whether you have permission to scan a target, do not proceed.**

## Report Files

After each scan, a timestamped report is created in the `reports/` directory. Example filename:
```
reports/scan_20251123_143022.txt
```

## License

This project is licensed under the MIT License. See the [LICENSE](LICENSE) file for details.

## Building on Windows (WSL)

For best experience on Windows, use WSL:

1. Open WSL terminal (Ubuntu).
2. Copy the project into your WSL home directory.
3. Run `make` to build.
4. Use `./c-scan` as described above.

For VS Code users: install the "Remote - WSL" extension and open the project folder in WSL so IntelliSense uses POSIX headers correctly.


Or you can just run the test server by urself 
```sh
python3 -m http.server 8080
nc -l 9090
```
this is more expanded version  
```sh
./c-scan localhost 1 10000 1500 -v
```
this is more clean and minimal 
```sh
./c-scan localhost 1 10000 1500
``` 