# Distributed & Parallel Matrix Manipulation in C

This repository contains a collection of C programs and Bash helper scripts demonstrating sequential, multi-process, multi-threaded, and distributed (client-server over TCP sockets) matrix manipulation techniques using POSIX system calls.

## Table of Contents
- [Overview](#overview)
- [Project Structure](#project-structure)
- [Prerequisites](#prerequisites)
- [How to Compile and Run](#how-to-compile-and-run)
  - [1. Sequential Execution (`q1.c`)](#1-sequential-execution-q1c)
  - [2. Multi-Process Execution (`q2.c`)](#2-multi-process-execution-q2c)
  - [3. Multi-Threaded Execution (`q3.c`)](#3-multi-threaded-execution-q3c)
  - [4. Distributed Matrix Server & Client (`server10.c` & `clint10.c`)](#4-distributed-matrix-server--client-server10c--clint10c)
  - [5. Simple Even/Odd Client (`clint9.c`)](#5-simple-evenodd-client-clint9c)
  - [6. Helper & Automation Scripts](#6-helper--automation-scripts)
- [System Architecture (`server10.c`)](#system-architecture-server10c)
- [Notes](#notes)

---

## Overview

The project explores core Operating Systems and Systems Programming concepts in C:
* **Process Management:** `fork()`, `waitpid()`, and `exit()`
* **Multithreading & Synchronization:** `pthread_create()`, `pthread_join()`, and `pthread_mutex_t`
* **Inter-Process Communication (IPC):** Anonymous pipes (`pipe()`, `read()`, `write()`)
* **Network Programming:** TCP/IP Sockets (`socket()`, `bind()`, `listen()`, `accept()`, `connect()`)
* **Performance Measurement:** Execution timing using `gettimeofday()`
* **Logging & Time Sync:** Dedicated global time server process and thread-safe transaction logging

---

## Project Structure

| File | Description |
| :--- | :--- |
| `q1.c` | Sequential matrix multiplication, transposition, and average calculation (`100x100` random matrices). |
| `q2.c` | Multi-process version using `fork()` to run multiplication, transposition, and average concurrently with progress reporting. |
| `q3.c` | Multi-threaded version using POSIX threads (`pthread`), including both task-level parallelism and 4-worker data parallelism for multiplication and averaging. |
| `server10.c` | Concurrent TCP matrix server (port `5000`) with a dedicated global time server (port `6000`), IPC time-relay process, worker processes/threads, and thread-safe logging (`server_log.txt`). |
| `clint10.c` | Interactive TCP client for `server10.c` supporting matrix multiplication, transposition, average calculation, and downloading the server log. |
| `clint9.c` | Standalone TCP client (port `1200`) that sends an integer and prints whether it is even or odd. |
| `ipchelper.sh` | Bash script that inspects IPC system calls in `q4.c`, compiles it, and runs it. |
| `simulater.sh` | Automation script that inspects `fork`/`pthread`/`pipe`/`read` usage, compiles server and client, and launches multiple concurrent client instances. |

---

## Prerequisites

* A Linux/Unix environment (or WSL on Windows)
* GCC compiler with POSIX threads support (`-pthread`)
* Bash shell

---

## How to Compile and Run

### 1. Sequential Execution (`q1.c`)
Runs matrix multiplication, transposition, and average calculation sequentially on `100x100` matrices.
```bash
gcc q1.c -o q1
./q1
