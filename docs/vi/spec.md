# TritLang v0.1.0 — đặc tả lõi thử nghiệm

Phát triển trên fork [Morse Lang/M2C](https://github.com/Cyberbee-pro/morse-lang), giữ GPL-3.0 và lịch sử tác giả. Lõi mới là JavaScript ES module độc lập, không thay thế trình biên dịch C++ nguyên bản. Không yêu cầu npm install. Node.js 20+ hoặc Chrome/Edge hiện đại.

## 1. Hai đường thực thi
- M2C legacy: CLI → main.cpp → Lexer → vector<Token> → Parser → vector<Statement> → CodeGenerator → temp.s → runtime/io.s + runtime/math.s → gcc -no-pie → ELF x86-64 Linux.
- TritLang: UTF-8 → lexer → token có số dòng → parser biểu thức + kiểm tra kiểu → TritIR/0.1 (stack instructions) → VM → kết quả. Browser và Node dùng cùng lõi.
- Backend GNU ASM cho TritIR, WASM và C ABI TritCore là kế hoạch, không phải chức năng đã xong.

## 2. Cài và chạy
```sh
git clone https://github.com/xulytiengviet/tritlang.git
cd tritlang
node tritlang/cli.mjs examples/demo.trit
node tritlang/cli.mjs examples/demo.trit --ir
node tritlang/test.mjs
python -m http.server 8000
```
Mở http://localhost:8000/ để chạy playground. Không mở trực tiếp file:// vì ES module có thể bị chặn.
M2C cũ trên Linux x86-64 (GCC, G++ C++17):
```sh
bash build.sh
bash run.sh m2c_files/test_math.cym2c demo_math
./demo_math
./m2c_bin m2c_files/test_math.cym2c -o demo_math
```

## 3. Cú pháp và ngữ nghĩa
```ebnf
program   = { statement } ;
statement = "let" identifier "=" expr ";" | "<" expr ">" ";" ;
expr      = term { ("+" | "-") term } ;
term      = atom { ("*" | "/") atom } ;
atom      = "-" atom | integer | string | identifier | "(" expr ")" |
            identifier "(" [ argument { "," argument } ] ")" ;
argument  = string | expr ;
```
Tên biến ASCII, phân biệt hoa thường; comment //; chuỗi JSON trong dấu nháy kép. Chuỗi đứng trực tiếp là Morse; chuỗi trực tiếp trong đối số hàm là văn bản thô. Dùng text("Tiếng Việt") cho Unicode. Tái gán bằng let chỉ cùng kiểu; phải khai báo trước khi dùng; tên hàm được dành riêng. Không có vòng lặp/if/hàm tự định nghĩa/scope. Số nguyên BigInt miền đối xứng ±(2^63−1), chia cắt về 0; lỗi khi tràn/chia 0. Giới hạn 65.536 đơn vị UTF-16, 8.192 token, 64 mức atom, vector tối đa 256 phần tử. Một lần chạy không có truy cập file, mạng hoặc eval từ chương trình nguồn.
Morse A–Z và 0–9, một khoảng trắng giữa ký tự, hai khoảng trắng hoặc / giữa từ. Mã sai báo lỗi. Không biểu diễn trực tiếp tiếng Việt có dấu bằng Morse quốc tế.

## 4. Hệ tam phân
Trit ∈ {-1,0,+1}, ký hiệu -,0,+. Giá trị chuỗi MSB trước: n = Σ tᵢ3ⁱ. N trit có 3ᴺ trạng thái, miền cân bằng ±(3ᴺ−1)/2. Tryte = 3 trit, miền -13..13, ánh xạ Base27 cục bộ bằng index=n+13; không khẳng định trùng alphabet Base27 của hệ thống khác. pack/unpack là song ánh 27 trạng thái.
Morse là mã độ dài biến thiên, không đồng nhất với số tam phân; dấu chấm/gạch và khoảng cách thuộc lớp tín hiệu, không phải chữ số số học.
Ví dụ bt("+-0")=6, digits(6)="+-0"; pack("+-0")=19, unpack(19)="+-0".

## 5. Kiến trúc vòng
R27=Z/27Z, R108=Z/108Z. ring27/ring108 chuẩn hóa số âm. phase(e,p,k)=(e+p+k) mod 108; biểu diễn phasor exp(2πi phase/108) là hướng mở rộng, chưa tính số phức trong VM.
CRT: Z/108Z ≅ Z/4Z × Z/27Z vì gcd(4,27)=1; crt(a,b)=(81a+28b) mod 108. rotate(v,k) dịch trái k vị trí theo vòng, k âm dịch phải. Đây là vòng đại số và chỉ số vòng, không phải khẳng định có phần cứng vòng hay recurrent network.
Ví dụ crt(2,5)=86; 86 mod 4=2; 86 mod 27=5.

## 6. TritNet
dot(w,x)=Σ wᵢxᵢ, wᵢ ∈ {-1,0,+1}. Kernel tham chiếu dùng BigInt; activate(z)=sign(z), trả -1/0/+1. vec tạo vector số nguyên. Kiểm tra chiều, miền trọng số, miền kết quả. Chưa có training, gradient, packed SIMD, mô hình học sẵn hoặc benchmark hiệu năng.
Ví dụ w=[1,0,-1], x=[5,3,2], dot=3, activate=1. Đây là một neuron tham chiếu; không phải tích hợp runtime TritNet bên ngoài.

## 7. Danh mục hàm
| Hàm | Kiểu | Công dụng |
|---|---|---|
| text(s), morse(s) | text→text | Unicode / giải Morse |
| bt(s), digits(i) | text→int / int→text | đổi tam phân |
| trit(i) | int→int | kiểm tra miền |
| pack(s), unpack(i) | text→int / int→text | tryte ↔ index |
| ring27(i), ring108(i) | int→int | modulo |
| phase(e,p,k), crt(a,b) | int…→int | vòng 108 / CRT |
| vec(i,...) | int…→vector | vector |
| rotate(v,k) | vector,int→vector | dịch vòng |
| dot(w,x), activate(i) | vector,vector→int / int→int | neuron tam phân |

## 8. TritIR/0.1
compile(source) trả {version,instructions,symbols}; instruction={op,arg,line}. PUSH_INT mang literal thập phân dạng string; PUSH_TEXT mang Unicode; LOAD/STORE dùng tên biến; ADD/SUB/MUL/DIV/NEG dùng stack; CALL mang {name,n}; PRINT lấy phần tử đỉnh. Kiểu i/s/v là số nguyên/chuỗi/vector. IR là dữ liệu quan sát để debug; execute chỉ nhận IR tin cậy do compile tạo, chưa có validator cho bytecode ngoài. Không sử dụng IR làm định dạng trao đổi không tin cậy.

## 9. M2C Compiler nguyên bản: bản đồ chi tiết
- main.cpp: CliOptions(inputFileName,outputBinaryName); orchestration, shellQuote, gọi gcc.
- lexer/include/lexer.h, token_types.h, morse.h; lexer/source/lexer.cpp, morse.cpp: Token(type,value,line), phân loại từ khóa, toán tử, giải Morse.
- syntaxer/include/parser.h và syntaxer/source/parser.cpp: Operand(type,value,line), Statement(type,target,firstOperand,secondOperand,operatorSymbol,text,line). Bốn loại PrintString, PrintValue, VariableAssignment, ArithmeticAssignment.
- generators/include/code_generator.h và generators/source/code_generator.cpp: cấp stack slot 4 byte, căn 16 byte, GNU AT&T x86-64.
- runtime/io.s: m2c_print, m2c_print_int; runtime/math.s: m2c_add/sub/mul/div.
- build.sh: tạo m2c_bin; run.sh: wrapper build/run; working.md: walkthrough; contribution.md, CONTRIBUTING.md: đóng góp; lexer/readme.md, syntaxer/readme.md, generators/readme.md: chi tiết; semanter/readme.md, optimizers/readme.md: kế hoạch.
- Lưu ý legacy: số học 32-bit, chia 0 trả 0, INT_MIN/-1 có thể trap, temp.s dùng chung, runtime dùng đường dẫn tương đối. Marker loop/conditional tồn tại trong lexer nhưng parser chưa triển khai điều khiển luồng. Không chạy binary có sẵn chưa kiểm chứng; build từ nguồn.
- Ví dụ legacy: <".... . .-.. .-.. ---">; hoặc let a = 5 + 3; sau đó <a>; mỗi dòng kết thúc ;. Legacy chỉ một phép nhị phân mỗi assignment; không mặc định tương thích mọi chương trình .cym2c với TritIR.

## 10. Lộ trình và liên kết
[CVNSS4.0](https://github.com/xulytiengviet/CVNSS4.0): adapter văn bản tiếng Việt có kiểm tra va chạm và sidecar phục hồi; [BaTrit](https://github.com/xulytiengviet/BaTrit): đối chiếu ABI; [TritCore](https://github.com/xulytiengviet/TritCore): kernel native; [TinyKk](https://github.com/xulytiengviet/TinyKk), [ViNano](https://github.com/xulytiengviet/vinano): inference; [JEPA](https://github.com/xulytiengviet/JEPA): latent predictor. Các URL là tham chiếu thiết kế, chưa import phụ thuộc hoặc kiểm tra tương thích ABI/giấy phép. Không sao chép thành phần không tương thích GPL.
Mốc tiếp: semantic analyzer tách riêng + validator IR → optimizer có kiểm thử tương đương → C ABI packed trit → native/WASM → benchmark, TritNet training và adapter. Không tuyên bố giảm compute khi chưa đo.

## 11. Kiểm thử
node tritlang/test.mjs kiểm tra Morse, Unicode, precedence, signed division, lỗi kiểu, overflow, ring, CRT toàn bộ 108 trạng thái, pack/unpack 27 trạng thái, balanced round-trip 2.001 số, neuron và vector. Test là assertion count, không phải số benchmark.
