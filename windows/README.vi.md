# -0+ TritLang Studio & Stream 1.0.0-rc.1
WinForms native Windows, C/C++ native DSL và streaming CLI đóng gói chung, giao diện terminal nền xanh đậm, chữ ngà và xanh mint; icon -0+. Lõi C# chuyển ngữ từ TritIR/0.1 (BigInteger, parser kiểu, VM), M2C C++ nguyên bản giữ nguyên; Pascal Script trong Inno Setup. Không dùng Node, webview, mạng hay tải runtime khi người dùng chạy. Bộ portable mới là ZIP gồm TritLang.exe, tritnative.exe, tritnative.dll; giải nén cả thư mục. .NET 10 self-contained. GPL-3.0.

## Người dùng
Khi [release](https://github.com/xulytiengviet/tritlang/releases) được công bố sau audit, tải TritLang-Studio-Setup.exe; một bộ cài tự chọn x86/x64/ARM64, cài theo người dùng không yêu cầu admin, tạo shortcut Start Menu, tùy chọn desktop và mở app. Muốn ghim taskbar: mở app, chuột phải biểu tượng → Pin to taskbar. Không tự ghim trái ý người dùng. Portable từng kiến trúc cũng được phát hành khi audit đạt.
Windows 10/11 x86/x64/ARM64 tùy phiên bản được Microsoft hỗ trợ; không cam kết Windows 7/8/8.1, mọi build Windows 10, hoặc mọi cấu hình. .NET 10 hỗ trợ theo vòng đời Microsoft. Bộ cài unsigned; SmartScreen/Defender có thể cảnh báo; không tắt bảo mật.

## Thực hành
F5 chạy VM tham chiếu; F6 IR; F7 chạy native DSL; Stream mở hộp thoại chuyển đổi dữ liệu; CLI mở CMD tại thư mục app; Thư mục cấp quyền I/O cho native script; Mẫu native nạp ví dụ hàm/vòng lặp. F1 hàm; Ctrl+O mở; Ctrl+S lưu; Ctrl+Shift+S lưu mới; Ctrl+N tạo mới.
-0+ chuyển toàn bộ UTF-8 thành 6 ký hiệu mỗi byte, '-'=0, '0'=1, '+'=2; đây là mã vận chuyển cơ số 3 không dấu, không phải literal balanced ternary. Chỉ chấp nhận chuỗi đúng nhóm và UTF-8 hợp lệ. Lưu .trit0; mở lại sẽ tự nhận mode. Nút -0+ đổi lại .trit. VM không thực thi shell, file hay mạng từ chương trình. Giới hạn mã và đầu ra. Cú pháp gốc và toàn bộ 15 builtin theo docs/vi/spec.md.
- Chú ý bản desktop có giới hạn đầu ra 1 Mi ký tự, decode UTF-8 nghiêm ngặt; không tuyên bố byte-for-byte tương đương cho mọi chuỗi Unicode lỗi.
- VM F5 không có control flow; F7 dùng dialect native có fn/if/while/for/scan/counter. F6 chỉ áp dụng VM tham chiếu. Không phải trình biên dịch Delphi; SDK Object Pascal gọi C ABI.

## Build trên Windows
Cài .NET SDK 10 và Inno Setup 6.7.0 nếu tự build.
```powershell
powershell -ExecutionPolicy Bypass -File windows/make-icon.ps1
dotnet publish windows/TritLang.csproj -c Release -r win-x64 --self-contained true -o dist/win-x64
```
Lặp win-x86, win-arm64. Với từng kiến trúc, CMake build native bằng -A Win32/x64/ARM64; chép tritnative.exe và tritnative.dll vào dist/win-*. Sau đó chạy ISCC windows/setup.iss. Xem workflow Windows để tái lập đầy đủ.
Audit:
```powershell
$p=Start-Process ./dist/win-x64/TritLang.exe -ArgumentList '--audit audit.txt' -Wait -PassThru
Get-Content audit.txt
$p.ExitCode
```
[Actions](https://github.com/xulytiengviet/tritlang/actions) kiểm tra JS reference, C# audit, PE machine, chạy đúng kiến trúc, GUI smoke, parity demo, cài/gỡ x64 và ARM64. x86 process chạy trên host x64, chưa phải Windows 32-bit thực. Release chỉ sau các gate đạt. Không có mã ký Authenticode hay chứng nhận AV. Tệp SHA256 kiểm tra toàn vẹn, không thay thế chữ ký.

## CVNSS4.0
Studio mở mặc định mẫu CVNSS4.0, F7 chạy native. F5/F6 giữ VM tham chiếu; dùng nút Ví dụ để nạp lại mã cũ. CLI: `tritnative hilf_mas examples/cvnss.trit`, `tritnative --maul luly hilf_mas examples/cvnss.trit`; xem [đặc tả](../native/cvnss/README.vi.md). Màu ANSI chỉ cho hiển thị mã/lỗi, không chèn vào dữ liệu.

## Compiler / VM / Kernel
F7 đi qua compiler TLBC/1 và verifier, stack VM C++. CLI `tritnative bily_zikr examples/cvnss.trit demo.tlbc`, `tritnative civq_tra demo.tlbc`, `tritnative jaiz_mas demo.tlbc`, `tritnative thuch_thi demo.tlbc`. F6 chỉ là IR của VM tham chiếu cũ, không phải disassembly TLBC. Xem [đặc tả](../native/COMPILER.vi.md).

## v1.0 RC1
Native F7 chạy TLBC/1. CLI codegen hỗ trợ tập con TSSA/1 scalar; profile/trace không cấp quyền I/O, model đọc TLM1. Xem [STANDARD.vi.md](../native/STANDARD.vi.md). RC chưa phải bản ổn định.
