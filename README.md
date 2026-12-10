<div align="center">

# ⚙️ Mini x86 Toolchain

**A from-scratch C toolchain: preprocessor → compiler → assembler → linker**

![Language](https://img.shields.io/badge/language-C99-blue?style=for-the-badge&logo=c)
![Target](https://img.shields.io/badge/target-x86%20(i386)-orange?style=for-the-badge)
![Format](https://img.shields.io/badge/output-ELF32-green?style=for-the-badge)
![Status](https://img.shields.io/badge/status-in%20development-yellow?style=for-the-badge)
![License](https://img.shields.io/badge/license-see%20LICENSE-lightgrey?style=for-the-badge)

*Turn a tiny C subset into a 32-bit x86 program, with every stage written by hand.*

</div>

---

## 📖 Table of Contents

- [Overview](#-overview)
- [Pipeline](#-pipeline)
- [Project Status](#-project-status)
- [Folder Structure](#-folder-structure)
- [Getting Started](#-getting-started)
- [Usage](#-usage)
- [Supported Language](#-supported-language)
- [How Each Stage Works](#-how-each-stage-works)
- [Code Generation Details](#-code-generation-details)
- [Roadmap](#-roadmap)
- [What I'm Learning](#-what-im-learning)

---

## 🔍 Overview

This project builds the same chain of tools that GCC uses behind the scenes, but small enough to read in one sitting. Each stage is its own program, can be tested alone, and passes plain text or bytes to the next stage.

| Tool | Name | Like in GCC | Input | Output |
|:----:|:----:|:-----------:|:-----:|:------:|
| 🧹 Preprocessor | `mpp` | `cpp` | `.c` | `.i` |
| 🧠 Compiler | `mcc` | `cc1` | `.i` | `.s` |
| 🔧 Assembler | `mas` | `as` | `.s` | `.o` |
| 🔗 Linker | `mld` | `ld` | `.o` | executable |

**Key design choices**

| Choice | Decision | Why |
|--------|----------|-----|
| Target CPU | 32-bit x86 (i386) | Fewer registers, simpler encoding than x86-64 |
| OS / format | Linux, ELF32 | Well documented, easy to inspect with `readelf` |
| Language | C99 | Matches the "build it in C" goal, no dependencies |
| Assembly syntax | Intel (NASM-like) | Easier to read than AT&T |
| Host OS | Windows (MinGW) or Linux | Builds with plain `gcc` |

---

## 🔄 Pipeline

```mermaid
flowchart LR
    A[/"📄 source.c"/] --> B["🧹 Preprocessor<br/>(mpp)"]
    B --> C[/"📄 source.i"/]
    C --> D["🧠 Compiler<br/>(mcc)"]
    D --> E[/"📄 source.s"/]
    E --> F["🔧 Assembler<br/>(mas)"]
    F --> G[/"📦 source.o"/]
    G --> H["🔗 Linker<br/>(mld)"]
    H --> I[/"🚀 executable"/]

    style B fill:#d4edda,stroke:#28a745,color:#000
    style D fill:#d4edda,stroke:#28a745,color:#000
    style F fill:#fff3cd,stroke:#ffc107,color:#000
    style H fill:#fff3cd,stroke:#ffc107,color:#000
```

> 🟢 Green = implemented  🟡 Yellow = in progress

### Inside the compiler

```mermaid
flowchart LR
    S[/"source.i<br/>text"/] --> L["Lexer"]
    L -->|tokens| P["Parser"]
    P -->|AST| G["Code Generator"]
    G --> O[/"source.s<br/>assembly"/]
```

### A tiny example, end to end

```mermaid
flowchart TD
    A["return 1 + 2;"] --> B["Tokens:<br/>RETURN NUM(1) + NUM(2) ;"]
    B --> C["AST:<br/>Return → BinOp + → Num 1, Num 2"]
    C --> D["Assembly:<br/>mov eax, 1 / push eax / mov eax, 2 /<br/>mov ecx, eax / pop eax / add eax, ecx"]
```

If your viewer doesn't render Mermaid, the same pipeline in plain text:

```
 source.c ──► [ mpp ] ──► source.i ──► [ mcc ] ──► source.s ──► [ mas ] ──► source.o ──► [ mld ] ──► a.out
             preprocess                 compile                  assemble                   link
```

---

## 🚦 Project Status

| Stage | Component | Status |
|:-----:|-----------|:------:|
| 0 | Common library (`util`, `vec`) | ✅ Done |
| 1 | Preprocessor | ✅ Done |
| 2 | Compiler: lexer | ✅ Done |
| 2 | Compiler: parser + AST | ✅ Done |
| 2 | Compiler: code generator | ✅ Done |
| 3 | Assembler | 🚧 In progress |
| 4 | Linker | 📋 Planned |
| 5 | Driver (`mpp \| mcc \| mas \| mld`) | 📋 Planned |

---

## 📁 Folder Structure

Folders and files are numbered in the order they run, so the structure reads like the pipeline.

```
mini-toolchain/
├── 📄 README.md
├── 📄 build.bat              # Windows build script
├── 📄 LICENSE
│
├── 📂 00-Common/             # shared helpers
│   ├── util.h / util.c       #   errors, safe malloc, file I/O
│   └── vec.h  / vec.c        #   dynamic array + growable string
│
├── 📂 01-Preprocessor/       # mpp
│   ├── pp.h / pp.c           #   comments, #define, #include, #ifdef
│   └── main.c
│
├── 📂 02-Compiler/           # mcc
│   ├── 1_lexer.h / .c        #   text   → tokens
│   ├── 2_parser.h / .c       #   tokens → AST
│   ├── 3_ast.h               #   syntax tree node types
│   ├── 4_codegen.h / .c      #   AST    → x86 assembly
│   └── main.c
│
├── 📂 03-Assembler/          # mas
│   ├── 1_asm_lexer.h / .c    #   assembly text → tokens
│   ├── 2_encoder.h / .c      #   instruction   → machine code
│   ├── 3_symtab.h / .c       #   labels and symbols
│   ├── 4_object.h            #   object file format
│   └── main.c
│
├── 📂 04-Linker/             # mld
│   ├── elf.h                 #   ELF32 structures
│   ├── linker.h / linker.c   #   merge, resolve, relocate
│   └── main.c
│
├── 📂 tests/                 # test inputs per stage
│   ├── 01-pp/
│   ├── 02-compiler/
│   └── 03-asm/
│
├── 📂 examples/              # sample programs (hello.c)
├── 📂 docs/                  # design notes
└── 📂 build/                 # compiled tools (generated)
```

---

## 🚀 Getting Started

### Requirements

| Platform | What you need |
|----------|---------------|
| Windows | [MinGW-w64 / MSYS2](https://www.msys2.org/) `gcc` in your `PATH` |
| Linux / WSL | `sudo apt install build-essential` |

### Build

**Windows (cmd):**

```bat
build.bat
```

**Manual build of one tool (example: compiler):**

```bat
gcc -Wall -Wextra -std=c99 -g -I00-Common -I02-Compiler ^
    02-Compiler\main.c 02-Compiler\1_lexer.c 02-Compiler\2_parser.c ^
    02-Compiler\4_codegen.c 00-Common\util.c 00-Common\vec.c ^
    -o build\mcc.exe
```

> 💡 `-I00-Common` lets every file use `#include "util.h"` and `#include "vec.h"`.

---

## 🧪 Usage

### Run the stages one at a time

```bat
:: 1. Preprocess
build\mpp.exe tests\01-pp\test1.c -o build\test1.i

:: 2. Compile to assembly
build\mcc.exe build\test1.i -o build\test1.s

:: Show the syntax tree instead of assembly
build\mcc.exe build\test1.i --ast
```

### Command-line options

| Tool | Command | Options |
|------|---------|---------|
| `mpp` | `mpp input.c [-o output.i]` | `-o` output file (default: stdout) |
| `mcc` | `mcc input.i [--ast] [-o output.s]` | `--ast` print the syntax tree, `-o` output file |
| `mas` | *coming soon* | |
| `mld` | *coming soon* | |

### Example

**Input** (`examples/sum.c`)

```c
int main() {
    int x = 10;
    if (x >= 5) {
        return x * 2 + 1;
    }
    return 0;
}
```

**Syntax tree** (`mcc --ast`)

```
Func main()
  Block
    Decl x
      Num 10
    If
      BinOp >=
        Var x
        Num 5
      Block
        Return
          BinOp +
            BinOp *
              Var x
              Num 2
            Num 1
    Return
      Num 0
```

**Assembly** (`mcc`, shortened)

```asm
section .text

global main
main:
    push ebp
    mov ebp, esp
    sub esp, 4
    mov eax, 10
    mov [ebp-4], eax
    ...
.Lret_main:
    mov esp, ebp
    pop ebp
    ret
```

---

## 📝 Supported Language

A small, `int`-only subset of C.

| Feature | Supported | Example |
|---------|:---------:|---------|
| `int` variables | ✅ | `int x = 5;` |
| Functions with parameters | ✅ | `int add(int a, int b) { ... }` |
| Function calls | ✅ | `add(1, 2)` |
| `return` | ✅ | `return x;` |
| `if` / `else` | ✅ | `if (x < 3) ... else ...` |
| `while` | ✅ | `while (i < 5) { ... }` |
| Blocks | ✅ | `{ ... }` |
| Assignment | ✅ | `x = x + 1;` |
| Arithmetic | ✅ | `+  -  *  /` |
| Comparison | ✅ | `<  <=  >  >=  ==  !=` |
| Unary | ✅ | `-x`, `!x` |
| Pointers, arrays, `char`, structs | ❌ | planned later |
| `for`, `do-while`, `switch` | ❌ | planned later |
| Block scoping | ❌ | one scope per function |

### Preprocessor features

| Directive | Supported |
|-----------|:---------:|
| `// line` and `/* block */` comments | ✅ |
| `#define NAME value` | ✅ |
| `#undef NAME` | ✅ |
| `#include "file.h"` | ✅ |
| `#ifdef` / `#ifndef` / `#else` / `#endif` | ✅ |
| Function-like macros, `#if` expressions, `#include <...>` | ❌ |

---

## 🧩 How Each Stage Works

| # | Stage | What it does | Key idea |
|:-:|-------|--------------|----------|
| 1 | **Preprocessor** | Strips comments, processes `#` directives, expands macros | Works line by line, keeps line numbers stable |
| 2 | **Lexer** | Splits text into tokens (`INT`, `IDENT`, `NUM`, `+`, ...) | One pass, longest match for `>=`, `==` |
| 3 | **Parser** | Builds an abstract syntax tree | Recursive descent, one function per grammar rule |
| 4 | **Code generator** | Walks the tree, writes assembly | Every expression leaves its result in `eax` |
| 5 | **Assembler** | Converts assembly text into machine-code bytes | Two passes: collect labels, then encode |
| 6 | **Linker** | Joins object files, resolves symbols, writes ELF | Relocation patches addresses |

### Grammar

```
program    = function*
function   = "int" ident "(" [params] ")" block
stmt       = "int" ident ["=" expr] ";"
           | "return" expr ";"
           | "if" "(" expr ")" stmt ["else" stmt]
           | "while" "(" expr ")" stmt
           | block
           | expr ";"
expr       = ident "=" expr | equality
equality   = relational (("==" | "!=") relational)*
relational = add (("<" | "<=" | ">" | ">=") add)*
add        = mul (("+" | "-") mul)*
mul        = unary (("*" | "/") unary)*
unary      = ("-" | "!" | "+") unary | primary
primary    = number | ident ["(" args ")"] | "(" expr ")"
```

The order of the rules is what makes `*` bind tighter than `+`.

---

## 🛠️ Code Generation Details

### Calling convention (cdecl)

| Item | Rule |
|------|------|
| Arguments | Pushed right to left |
| Cleanup | Caller does `add esp, N` |
| Return value | `eax` |
| Parameters | `[ebp+8]`, `[ebp+12]`, ... |
| Local variables | `[ebp-4]`, `[ebp-8]`, ... |

### Stack frame

```
 high addresses
 ┌──────────────────┐
 │  argument 2      │  [ebp+12]
 │  argument 1      │  [ebp+8]
 │  return address  │  [ebp+4]
 │  saved ebp       │  [ebp]     ◄── ebp
 │  local 1         │  [ebp-4]
 │  local 2         │  [ebp-8]   ◄── esp
 └──────────────────┘
 low addresses
```

### Instructions the assembler must support

| Group | Instructions |
|-------|--------------|
| Data movement | `mov`, `push`, `pop`, `movzx` |
| Arithmetic | `add`, `sub`, `imul`, `idiv`, `cdq`, `neg` |
| Comparison | `cmp`, `sete`, `setne`, `setl`, `setle`, `setg`, `setge` |
| Control flow | `jmp`, `je`, `call`, `ret` |
| Operands | `eax`, `ecx`, `ebp`, `esp`, `al`, integers, `[ebp±N]` |

---

## 🗺️ Roadmap

- [x] Common library (error handling, dynamic array, string buffer)
- [x] Preprocessor: comments, `#define`, `#include`, conditionals
- [x] Lexer
- [x] Parser and AST printer
- [x] Code generator (Intel-syntax x86)
- [ ] Assembler: lexer, symbol table, instruction encoder
- [ ] Object file format
- [ ] Linker: merge sections, resolve symbols, relocations
- [ ] Real ELF32 output, runnable on Linux
- [ ] Driver program: `mpp | mcc | mas | mld`
- [ ] Automated test runner
- [ ] Stretch: `for` loops, `char`, pointers, arrays, function-like macros

---

## 🎓 What I'm Learning

- Compiler architecture: lexing, parsing, code generation
- Low-level programming: stack frames, calling conventions, registers
- x86 machine-code encoding and ELF file layout
- Source-code translation across multiple stages
- Writing clean, modular C with a shared library

---

<div align="center">

**Built from scratch in C • Sep 2025 – Present**

</div>
