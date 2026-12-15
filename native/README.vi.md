# TritLang Native 0.3.0 — DSL tiếng Việt theo record–field–action

GPL-3.0; kế thừa Morse Lang/M2C; không thay thế Windows Studio 0.2 hay JS VM. Đây là dialect native thử nghiệm, không đồng nhất mọi cú pháp/ngữ nghĩa với phiên bản trước.

## Compiler / VM v0.6.0
Native DSL mặc định đi qua compiler TLBC/1 và stack VM, xem [đặc tả](COMPILER.vi.md). AST interpreter cũ giữ làm reference; giới hạn bước VM khác AST.

## Kiến trúc
C99 kernel (tl_dot_i8, tl_dense_i8) → C ABI 1 → C++17 lexer/parser/AST interpreter → CLI / Object Pascal SDK.
C++ thực thi luồng, UTF-8, kiểm soát I/O; C thực thi neuron và dense layer trọng số -1/0/+1 với int32 activation, int64 accumulator. Delphi/FPC gọi cùng ABI cdecl. Chưa có native codegen JIT, GPU, tensor compiler hay mô hình đã huấn luyện. Native AI runtime ở đây là inference kernel C, không phải LLM hoàn chỉnh.

## Build
```sh
cmake -S native -B build-native -DCMAKE_BUILD_TYPE=Release
cmake --build build-native --config Release
ctest --test-dir build-native -C Release --output-on-failure
# Linux:
./build-native/tritnative native/examples/report.trit --root native/examples
# Windows (Visual Studio multi-config):
.\build-native\Release\tritnative.exe native/examples/report.trit --root native/examples
```
Dùng --root chỉ cho thư mục dữ liệu tin cậy. Không có --root thì mọi thao tác file bị từ chối. DLL/SO đặt cùng EXE trên Windows; Linux CMake build có RPATH. Chạy CLI sẽ ghi baocao.txt trong thư mục ví dụ.

## Cú pháp
- let x=0; x=x+1; print x; // comment
- fn f(a,b) { return a+b; } ; không có dấu ; sau block. Hàm khai báo top-level, gọi trước/sau, recursion tối đa 32, tham số theo giá trị; local function đọc global nhưng chỉ gán biến local. Không có lexical block scope; let khai báo/gán trong scope hiện hành.
- if (x>0) {...} else {...}; while (x<10) {...}; for i in range(0,10) {...} (nửa mở, bước +1).
- scan row in lines("file.txt") {...}; scan row in csv("file.csv") {...}.
- print biểu thức; chuỗi literal UTF-8 thô. Hỗ trợ tương thích hạn chế <expr>; với chuỗi literal Morse. Dùng print cho biểu thức so sánh. Tên biến ASCII; từ khóa tiếng Anh. Số nguyên đối xứng ±(2^63−1), chia cắt về 0, modulo theo dấu số bị chia, logic số 0/sai khác 0/đúng, && || short circuit. + nối hai chuỗi.
- Kiểu động int/string/vector/record/counter. Counter là bảng tổng hợp theo khóa, tham chiếu dùng chung khi gán hoặc truyền hàm. Không có array mutable tổng quát, float, regex, begin/end AWK, pipeline shell, module/import hoặc break/continue. Không tuyên bố tương thích AWK/POSIX.

## Record / field
scan lines: một bản ghi mỗi dòng LF, CRLF được chuẩn hóa, fields tách theo whitespace Unicode; scan csv: dấu phẩy, quote kép, "" escaped quote, CRLF/LF và trường nhiều dòng, không tự suy luận header. NR đếm từ 1 cho mỗi scan, NF số trường, field(row,1) trường đầu, field(row,0)=raw(row), nf(row) số trường. NR/NF thuộc scope hiện hành; scan lồng nhau thay đổi chúng. Không có TSV parser riêng.
read(path) đọc tối đa 1 MiB UTF-8; write(path,text) ghi đè; append(path,text) nối; trả số byte. Không dùng với dữ liệu quan trọng chưa sao lưu. File IO có side effects, lỗi không rollback. Chỉ đường dẫn tương đối dưới root, canonical containment, không ..; **không phải sandbox OS**, không chống được toàn bộ race/symlink/hardlink/device abuse trong root không tin cậy.
Giới hạn: nguồn 1 MiB, 32768 token, độ sâu parser 96, chuỗi kết quả 1 MiB, bước VM 1 triệu, đọc tổng 32 MiB, ghi tổng 8 MiB, vector 4096. Đây là giới hạn tham chiếu, không phải bảo đảm chống DoS hoàn chỉnh.

## Tổng hợp theo khóa kiểu AWK
`let m=counter(); inc(m,"Bến Tre"); inc(m,"Bến Tre",2); print get(m,"Bến Tre"); print report(m);` Kết quả 3 và báo cáo key<TAB>count. get khóa chưa có trả 0; size đếm khóa; inc hỗ trợ delta âm, kiểm tra tràn; report sắp theo byte UTF-8, escape tab/newline/CR/backslash, không phải thứ tự từ điển tiếng Việt. Tối đa 65.536 lần tạo khóa và 8 MiB tổng byte khóa mỗi lần chạy, không hoàn lại khi map hủy. Counter không hỗ trợ so sánh nội dung.

## Builtins
counter/inc/get/size/report, text/str, num, lower, length (Unicode scalar, không phải grapheme), wordcount (whitespace, không phải word segmentation tiếng Việt), contains (exact substring), starts, raw/nf/field, read/write/append, bt/digits/trit, pack/unpack, morse, ring27/ring108/phase/crt, vec/at/rotate, dot/linear/activate. lower hỗ trợ ASCII và bảng chữ Việt dựng sẵn; không NFC/NFD normalization, không tự phục hồi dấu. Dữ liệu nên chuẩn hóa NFC ở upstream. Vector index 0-based; field 1-based.
dot(w,x) và linear(w_flat,x,rows) dùng native C kernel, row-major, input int32. Không có training, quantization tự động, packed trit, scale hay bias dựng sẵn.
Base27 là ánh xạ local n+13; chưa chuẩn hóa CVNSS4.0/BaTrit. M2C, JS và C# vẫn giữ nguyên, không thay thế ngầm.

## Object Pascal / Delphi
native/pascal/TritNative.pas: cdecl imports, NativeUInt ↔ size_t, LongInt ↔ int32, Int64 accumulator. Truyền UTF8String/PAnsiChar, tránh UnicodeString UTF-16 trực tiếp. C ABI dùng buffer caller-owned, không truyền class/string Pascal qua biên ABI.
tl_run_utf8 trả 0 thành công, 1 đối số/buffer, 3 runtime error; needed gồm NUL. Dùng buffer 1 MiB+1. Không retry để lấy kích thước nếu chương trình ghi file (thực thi lại có side effect). Không gọi với source chứa NUL.
FPC Linux smoke trong CI dùng cả unit import và TTritSession (Object Pascal wrapper). Delphi VCL có chương trình mẫu native/delphi/TritDelphi.dpr; mở trong Delphi, thêm native/pascal vào search path, build đúng kiến trúc DLL, đặt DLL cạnh EXE. Chưa audit Delphi IDE/VCL do không có compiler thương mại trong runner. WinForms cũ chưa gọi DLL mới.

## Hướng phát triển
NFC, regex Unicode, associative array tổng quát, TSV/JSONL, CVNSS4.0 adapter có collision/sidecar, packed trit C ABI, SIMD, mô hình TritNet, TinyKk/ViNano adapter, Delphi VCL Studio, benchmark streaming so với AWK. Không tuyên bố đã tích hợp các dự án bên ngoài.
