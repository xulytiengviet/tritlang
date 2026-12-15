# TritLang — Ngôn ngữ Morse tam phân

[Đặc tả tiếng Việt](docs/vi/spec.md) · [Trang thực hành](index.html) · [Ví dụ](examples/demo.trit) · [M2C gốc](readme.md)

Lõi thử nghiệm v0.1: lexer, parser có kiểu, TritIR stack VM, tam phân cân bằng, Base27 cục bộ, ring27/108, CRT, TritNet neuron tham chiếu. Node.js 20+ và trình duyệt hiện đại. Không thay thế M2C native C++.

```sh
node tritlang/cli.mjs examples/demo.trit
node tritlang/test.mjs
python -m http.server 8000
```

GPL-3.0; kế thừa [Cyberbee-pro/morse-lang](https://github.com/Cyberbee-pro/morse-lang). Long Ngo, 2026.
