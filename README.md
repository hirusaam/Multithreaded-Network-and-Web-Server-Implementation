# Multi-threaded Network and Web Server Implementation  


## Introduction  

This project implements **TCP servers** and a **C-based HTTP server** with **multi-threaded request handling**.  

Focus areas:  
- I/O multiplexing with **`select()`** and **`epoll()`**  
- **Thread pool management** with Pthreads  
- **Dynamic URL routing** and query parameter parsing  
- Load testing & **performance benchmarking**  

### Objectives  
- Learn TCP socket programming & client-server communication  
- Implement **single-threaded, select(), and epoll() TCP servers**  
- Develop multi-threaded programs using **Pthreads** (thread pools + synchronization)  
- Build a **C-based HTTP server (cFlask)** with dynamic URL routing  
- Perform load testing & analyze server performance under concurrency  

---

## Project Scope  

1. **TCP Servers**  
   - Implemented **single-threaded**, **select()**, and **epoll()** servers for concurrent connections  

2. **Multi-threaded Task Handling**  
   - Thread pools, task queues, mutex-based synchronization  
   - Safe concurrent updates, avoiding race conditions  

3. **C-based HTTP Server (cFlask)**  
   - URL → function mapping  
   - Query parameter parsing  
   - Multi-threaded request handling  

4. **Performance Evaluation**  
   - Load generation with `load-gen.sh` and `stress-loadgen.sh`  
   - Measured completion time, concurrency, connection refusal thresholds  

---

## System Design & Implementation  

### TCP Server Implementations  
- **Single-threaded Server (`kserver.c`)**  
  - Accepts a connection, reads `"Hello"`, replies `"World"`, closes connection  
- **select()-based Server (`kserver_select.c`)**  
  - Uses `select()` for handling multiple sockets concurrently  
- **epoll()-based Server (`kserver_epoll.c`)**  
  - Uses `epoll()` for scalable high-concurrency I/O multiplexing  
- **Queue Management**  
  - Backlog queue limited (5–10 connections)  
  - Stress testing determines thresholds for refusal  

### Multi-threading with Pthreads  
- **Race Condition Fixing**  
  - `addmillion.c` → race issue  
  - `addmillion10.c` → fixed with mutexes  
- **Thread Pool Implementation**  
  - Worker threads fetch tasks from shared queue  
  - Mutex + condition variables → safe & efficient execution  
- **Task Server**  
  - Reads tasks from file, executes via thread pool  
- **Multi-threaded TCP Server**  
  - Thread pool handles connections → `"Hello"` → `"World"` responses concurrently  

### C-based HTTP Server (cFlask)  
- **functions.h** → Defines URL paths, maps to function IDs  
- **functions.c** → Implements endpoints:  
  - `/square`  
  - `/cube`  
  - `/pingpong`  
  - `/helloworld`  
  - `/arithmetic/prime`  
  - `/arithmetic/fibonacci`  
- **functionslist.h** → Function pointer array for dispatch  
- **cflask.c** → Core HTTP server:  
  - Parses requests & query params  
  - Dispatches requests using thread pool  
- **URL Handling**  
  - Supports **single & multi-level paths**  
  - Dynamic arguments + fast in-memory mapping  

---

## Programs Implemented  

| Program | Functionality |
|---------|---------------|
| `kserver.c` | Single-threaded TCP server ("Hello" → "World") |
| `kserver_select.c` | TCP server using `select()` for concurrency |
| `kserver_epoll.c` | TCP server using `epoll()` for scalable I/O |
| `stress-client.c` / `stress-loadgen.sh` | Load generators for stress testing |
| `addmillion10.c` | Race condition fix with mutexes |
| `taskqueue_threadpool.c` | Thread pool-based task server |
| `cflask.c` | C-based HTTP server with multi-threaded handling |
| `functions.c` / `functions.h` / `functionslist.h` | URL-to-function mapping & endpoint implementations |

---

## Tools & Environment  

- **Language:** C  
- **OS:** Linux / Unix  
- **Libraries:** Pthreads, LibHTTP  
- **Compiler:** GCC  
- **Scripts:** `load-gen.sh`, `stress-loadgen.sh`  
- **Debugging:** `gdb`, server/client logs  
- **References:** LibHTTP examples, CS744 lab instructions  

---

## Challenges & Solutions  

- **Concurrent Connections** → Efficiently managed via `select()` & `epoll()`  
- **Race Conditions** → Solved using pthread mutex locks  
- **Thread Pool Design** → Used condition variables to avoid busy-waiting  
- **Dynamic URL Parsing** → Implemented multi-level path & query handling  
- **Load Testing** → Identified refusal thresholds, optimized backlog & pool size  

---
