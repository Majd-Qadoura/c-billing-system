# C Billing & Stock Management System

> **Disclaimer:** This repository contains an academic project developed for the Algorithms and Data Structures (IAED) course at Instituto Superior Técnico (IST). It is shared for portfolio purposes only. Current students should adhere to academic integrity guidelines.

## Overview

A command-line billing and inventory management system written in C. The project handles dynamic inputs, large datasets of products, and complex client invoice histories, with a strong focus on memory efficiency and fast execution times.

## Key Technical Highlights

- **Dynamic Memory Allocation** — Extensive use of `malloc`, `realloc`, and `free` to manage an expanding catalog of products and invoice history without memory leaks.
- **Custom Parsers & Validation** — Mathematically validates EAN-8 and EAN-13 barcodes, verifies Portuguese Tax Identification Numbers (NIFs), and handles wildcard pattern matching (`*` and `?`) for product searches.
- **Sorting Algorithms** — In-place insertion sort used to order the shopping cart by EAN and to sort invoice history alphabetically by client name, with ID tie-breakers.
- **Modular Architecture** — Clean separation between data structures (`Sistema`, `Produto`, `Fatura`), defined in a header file (`proj.h`), and the core business logic (`proj.c`).

## Tech Stack

- **Language:** C
- **Tools:** GCC compiler, Valgrind (for memory leak detection)
