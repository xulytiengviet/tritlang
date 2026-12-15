# TritLang Compiler / VM / Kernel v0.6.0

## Kiến trúc và quyền sở hữu
CVNSS4.0/English lexer → AST → compiler C++17 → TLBC/1 → verifier → stack VM → host services → C99 kernel. tl_run_utf8 mặc định compile + verify + VM, không duyệt AST khi chạy. AST interpreter cũ giữ làm reference (tl_run_reference_utf8). Stream CLI là pipeline độc lập, không thay đổi sáu serializers. Không cần LLVM, JVM, Node hay .NET để chạy CLI. Không phải kernel hệ điều hành, không có JIT hay native machine-code compiler.

## TLBC/1 (định dạng tự sở hữu, độc lập endianness)
Magic bytes 54 4c 42 43 01 00 00 00. Mọi số u32 little endian.
- u32 số constant; mỗi constant u32 độ dài byte + UTF-8.
- u32 số function (entry đầu tiên, tên rỗng); mỗi function u32 name index, u32 param count + param indexes, u32 loop count + (u32 name index, u8 kind: range=0, lines=1, csv=2), u32 instruction count.
- Mỗi instruction 13 byte: opcode u8, operand a u32, operand b u32, source line u32.
- Opcodes 1..20 theo enum trong compiler_vm.h: Int, Text, Load, Let, Set, Pop, Print, Unary, Binary, Bool, Jump, Jz, Jnz, Call, Ret, Halt, ForInit, ForNext, ScanInit, ScanNext.
- Pool chứa literal, identifier, operator. Int lưu decimal string. Compiler fold literal bt/pack hợp lệ thành Int; không fold literal lỗi để giữ lỗi runtime ở nhánh không thực thi. Jump là instruction index trong function; Call a=name pool index, b=arity. Init a=loop slot; Next a=exit target, b=loop slot. Entry Halt kết thúc; function Halt báo thiếu return. VM frame local scope, đọc global; return giải phóng scan streams. Builtin ưu tiên trước user function như runtime cũ.
- Verifier kiểm tra magic/version, kích thước, UTF-8, index, opcode, toán tử, arity, jump target, stack height qua CFG, terminal stack. Không chạy code để verify. Loop initialization được kiểm tra động. Không chứng minh an toàn tuyệt đối hoặc termination; bytecode không ký, không có checksum/authentication.
- Giới hạn: module 8 MiB, 32768 constants, 256 functions, 65536 instructions tổng, 1024 loop slots/function, 4096 stack values/frame; runtime 1 triệu instruction ticks (khác cách đếm AST cũ), call depth 32, file/output caps kế thừa. Không phải sandbox OS. Compiler kiểm tra cả lời gọi trong code không tới được; code cũ chứa hàm không định nghĩa ở nhánh không chạy có thể bị từ chối sớm.

## CLI
```sh
tritnative bily_zikr examples/cvnss.trit demo.tlbc
tritnative civq_tra demo.tlbc
tritnative jaiz_mas demo.tlbc
tritnative thuch_thi demo.tlbc
tritnative thuch_thi demo.tlbc --gocb_tepf examples
```
Alias compile/verify/disasm/exec; file output không ghi đè. Compile deterministic cùng source, không side effect script. Verify trước execute mỗi lần. Disasm không chạy. Tên CLI mới lấy từ converter v5.0 audit-safe.

## Kernel packed trit
2-bit: 00=-1, 01=0, 10=+1, 11=invalid. Low bits first; tail padding zero. tl_pack_i8, tl_dot_packed; DSL dot đi qua packed kernel, dense vẫn int8. 4 weights/byte (storage packed, chưa phải entropy packing hay SIMD); không tuyên bố tăng tốc. ABI version 1 giữ tương thích; tl_bytecode_version=1. tl_compile_utf8 pure, query kích thước bằng NULL/0; tl_run_bytecode có side effects, không retry để resize. Pascal import bổ sung. Không có OS syscall tùy ý; file capability --root vẫn cần. Chưa có native codegen, SSA, register allocator, GC, model loader, full CVNSS text conversion. Stack verifier kiểm tra độ cao, không phải static type checker; giới hạn stack đếm giá trị, chưa phải bộ cấp phát với hard heap quota.

## Nghiệm thu
CTest native_test, cvnss_test, stream_test, bytecode_test. Test deterministic encoding, call/loop/short circuit/scan, malformed module, stack underflow, no root, runaway loop, packed kernel, AST parity. CI x86/x64/ARM64/Linux, FPC. Xem Actions để xác nhận kết quả đúng commit.
