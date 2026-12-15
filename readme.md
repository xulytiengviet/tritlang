# TritLang — DSL xử lý dữ liệu tiếng Việt có cấu trúc

[Trang chủ tiếng Việt](https://xulytiengviet.github.io/tritlang/) · [Bản phát hành Windows](https://github.com/xulytiengviet/tritlang/releases) · [CI audit](https://github.com/xulytiengviet/tritlang/actions)

**Phân vai:** TritLang chuyên schema, record, field, stream, pipeline, đóng gói và native execution. [V](https://github.com/xulytiengviet/ngonnguV) chuyên toán rời rạc và Prolog. [Hợp đồng Base27/CRT v1](interop/PROFILE.md) có test vector chung; không dùng chung compiler.

**TritLang v1.0 RC1:** [Đặc tả và cổng nghiệm thu](native/STANDARD.vi.md) · [SSA/AOT](native/src/scalar_ir.h) · [Tensor model](native/src/model.c) · [SDK](native/include/trit_native.h). RC, không phải stable.

**TritLang Compiler / VM / Kernel v0.6.0:** [Đặc tả TLBC/1 và ABI](native/COMPILER.vi.md) · [Compiler](native/src/compiler_vm.h) · [VM](native/src/bytecode_vm.h). Native DSL mặc định compile → verify → execute.

**TritLang CVNSS4.0 v0.5.0:** [Từ khóa, literal tam phân, màu CLI](native/cvnss/README.vi.md) · [Bảng ánh xạ](native/cvnss/aliases.json) · [Ví dụ](native/examples/cvnss.trit).

**TritLang Stream v0.4.0:** [Hướng dẫn TXT/CSV/TSV và sáu định dạng xuất](native/STREAM.vi.md) · [Pipeline C++](native/src/stream.cpp) · [Plan mẫu](native/examples/report.stream.tsv). Streaming CLI độc lập với giới hạn VM.

**TritLang Native v0.3.0:** [DSL xử lý tiếng Việt theo AWK](native/README.vi.md) · [C/C++ kernel](native/src) · [Object Pascal SDK](native/pascal) · [Delphi VCL mẫu](native/delphi) · [Ví dụ CSV](native/examples/report.trit). Native dialect độc lập, audit riêng.

**Windows Studio & Stream v1.0.0-rc.1:** [Hướng dẫn cài đặt](windows/README.vi.md) · [Audit CI](https://github.com/xulytiengviet/tritlang/actions) · [Releases](https://github.com/xulytiengviet/tritlang/releases). Bộ cài chỉ phát hành khi kiểm thử đạt.

**Lõi thử nghiệm v0.1.0:** [Hướng dẫn tiếng Việt](README.vi.md) · [Đặc tả kỹ thuật](docs/vi/spec.md) · [Playground HTML](legacy.html) · [Ví dụ](examples/demo.trit).

```sh
node tritlang/cli.mjs examples/demo.trit
node tritlang/test.mjs
python -m http.server 8000
```

Lõi TritLang chạy Node/browser; trình biên dịch M2C C++ nguyên bản được giữ bên dưới. GPL-3.0. Upstream: [Cyberbee-pro/morse-lang](https://github.com/Cyberbee-pro/morse-lang).

---

# M2C Compiler

M2C is a modular Morse-flavored compiler that reads `.cym2c` programs, tokenizes them, parses a small statement-level IR, generates GNU assembly, links against an assembly runtime library, and produces a native executable.

## End-To-End Pipeline

```text
CLI input
  -> main.cpp
  -> Lexer
  -> std::vector<Token>
  -> Parser
  -> std::vector<Statement>
  -> CodeGenerator
  -> temp.s
  -> runtime/io.s + runtime/math.s
  -> gcc -no-pie
  -> executable
```

## Main Modules

### Root

- [main.cpp](main.cpp)
- [build.sh](build.sh)
- [run.sh](run.sh)

### Lexer

- [lexer/include/lexer.h](lexer/include/lexer.h)
- [lexer/include/token_types.h](lexer/include/token_types.h)
- [lexer/include/morse.h](lexer/include/morse.h)
- [lexer/source/lexer.cpp](lexer/source/lexer.cpp)
- [lexer/source/morse.cpp](lexer/source/morse.cpp)

### Syntaxer

- [syntaxer/include/parser.h](syntaxer/include/parser.h)
- [syntaxer/source/parser.cpp](syntaxer/source/parser.cpp)

### Generators

- [generators/include/code_generator.h](generators/include/code_generator.h)
- [generators/source/code_generator.cpp](generators/source/code_generator.cpp)

### Runtime

- [runtime/io.s](runtime/io.s)
- [runtime/math.s](runtime/math.s)

## Core Data Nodes

The current pipeline is built around these concrete data shapes:

### `CliOptions`

Produced in `main.cpp` from:

```text
m2c <input.cym2c> -o <output_binary>
```

### `Token`

Produced by the lexer:

```cpp
struct Token
{
    TokenType type;
    std::string value;
    int line;
};
```

### `Operand`

Produced by the parser inside statements.

### `Statement`

The current parsed IR node:

- `PrintString`
- `PrintValue`
- `VariableAssignment`
- `ArithmeticAssignment`

## What Works Today

- root build and run flow
- file-based lexing
- Morse decoding for quoted strings
- token stream production
- parser validation for print and assignment statements
- simple declaration-before-use checks
- pure assembly output
- runtime-backed printing and arithmetic
- automatic assembly/link step

## Supported Syntax

### Print

```text
<".... . .-.. .-.. ---">;
<x>;
<42>;
```

### Assignment

```text
let x = 5;
let y = x;
```

### Arithmetic

```text
let a = 5 + 3;
let b = a * 2;
let c = b - 4;
let d = c / 2;
```

## Build

```bash
bash build.sh
```

This produces:

```text
./m2c_bin
```

## Run

```bash
bash run.sh m2c_files/test_math.cym2c demo_math
```

Or directly:

```bash
./m2c_bin m2c_files/test_math.cym2c -o demo_math
```

## Runtime Assembly Library

The generator links against:

### `runtime/io.s`

- `m2c_print`
- `m2c_print_int`

### `runtime/math.s`

- `m2c_add`
- `m2c_sub`
- `m2c_mul`
- `m2c_div`

This keeps generated assembly smaller and gives the codebase real reusable assembly modules.

## Documentation Map

- deep technical walkthrough: [working.md](working.md)
- contributor guide: [contribution.md](contribution.md)
- alternate contributor entry: [CONTRIBUTING.md](CONTRIBUTING.md)
- lexer internals: [lexer/readme.md](lexer/readme.md)
- parser internals: [syntaxer/readme.md](syntaxer/readme.md)
- generator internals: [generators/readme.md](generators/readme.md)
- semantic-analysis plan: [semanter/readme.md](semanter/readme.md)
- optimizer plan: [optimizers/readme.md](optimizers/readme.md)


