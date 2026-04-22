# AtomC Compiler

A compiler for **AtomC** — a small, C-like language. This repository currently implements the **lexical analysis** (lexer/tokenizer) stage.

## Language Overview

AtomC is a subset of C supporting:

- **Types**: `int`, `double`, `char`, `void`, `struct`
- **Control flow**: `if`/`else`, `for`, `while`, `break`, `return`
- **Operators**: arithmetic (`+ - * /`), comparison (`< <= > >= == !=`), logical (`&& ||`), assignment (`=`)
- **Literals**: decimal/hex/octal integers, real numbers (scientific notation), character and string literals with escape sequences
- **Built-in I/O**: `put_i`, `put_d`, `put_c`, `put_s`, `get_i`, `get_d`, `get_c`

## Project Structure

```
AtomC-compiler/
├── src/
│   └── lexer.c        # Lexer / tokenizer implementation
├── tests/
│   ├── 00_performance.c   # Loop + function call benchmark
│   ├── 01_hello_world.c   # Basic string output
│   ├── 02_input_output.c  # Integer I/O
│   ├── 03_if_else.c       # Conditional branching
│   ├── 04_char_isdigit.c  # Char type & user-defined functions
│   ├── 05_mean.c          # Double arithmetic & I/O
│   ├── 06_array_reverse.c # Integer arrays
│   ├── 07_circle.c        # Floating-point math
│   ├── 08_literals.c      # Hex/octal literals & escape sequences
│   └── 09_struct.c        # Structs and arrays of structs
├── Makefile
├── .gitignore
└── README.md
```

## Building

Requires a C99-compatible compiler (e.g. GCC or Clang).

```bash
make
```

This produces the `atomc` binary.

## Usage

Run the lexer on any AtomC source file to print its token stream:

```bash
./atomc tests/01_hello_world.c
```

Example output:

```
1: VOID
1: ID:main
1: LPAR
1: RPAR
...
```

## Running All Tests

```bash
make test
```

This passes every file in `tests/` through the lexer and prints the resulting token streams.

## Token Types

| Category   | Tokens |
|------------|--------|
| Identifiers | `ID` |
| Keywords | `BREAK CHAR DOUBLE ELSE FOR IF INT RETURN STRUCT VOID WHILE` |
| Constants | `CT_INT CT_REAL CT_CHAR CT_STRING` |
| Delimiters | `COMMA SEMICOLON LPAR RPAR LBRACKET RBRACKET LACC RACC` |
| Operators | `ADD SUB MUL DIV DOT AND OR NOT NOTEQ ASSIGN EQUAL LESS LESSEQ GREATER GREATEREQ` |
| End | `END` |

## Roadmap

- [ ] Parser (syntax analysis)
- [ ] Semantic analysis & symbol table
- [ ] Intermediate code generation
- [ ] Code generation / virtual machine
