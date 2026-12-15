# TritLang CVNSS4.0 v0.5.0

Native C/C++ DSL ưu tiên CVNSS4.0. Bảng từ khóa hữu hạn do converter v5.0.0-audit-safe sinh từ thuật ngữ CQN, thay khoảng trắng bằng underscore. SHA-256 nguồn: 8137cdf0949444f5e7cec215befc9391d768701c9dafc5f93adcf3d0e58ba708. Bảng [aliases.json](aliases.json) lưu cả CQN, CVNSS, tên ABI nội bộ. Converter có 56 nhóm mơ hồ; lexer **không** giải mã tự do và không dịch chuỗi, comment, dữ liệu hay tên file. Từ khóa CVNSS được dành riêng; script cũ dùng trùng tên biến/hàm với alias phải đổi tên. English aliases còn hoạt động; trit/morse/crt và tên định dạng JSON/GeoJSON/Markdown/YAML/CBOR giữ nguyên. CSV alias bagz, TSV bagz_tab.

## Mã mẫu
```trit
// CVNSS4.0 5.0.0-audit-safe
haml gapb_doiy(x) { traz x * @"+-"; }
dath togq=0;
laph i trogp zays(1,6) { togq=togq+i; }
xadb gapb_doiy(togq);
xadb thuzk("TIẾNG VIỆT");
xadb @"+-0";
xadb @@"+-0";
xadb tylb_tihj(zays_sob(1,0,-1,-1,1,0),zays_sob(5,3,2),2);
```
@"+-0" là số nguyên tam phân cân bằng (6); @@" +-0" với khoảng trắng là sai; @@"+-0" là chỉ số tryte 0..26 (19). 3 trit ánh xạ n+13. Đây là Base27 local của TritLang, chưa khẳng định ABI alphabet CVNSS4.0/BaTrit. Số thập phân vẫn được hỗ trợ, + đơn ngôi cũng được hỗ trợ. Chuỗi ký tự thường không tự chuyển.

## CLI
```sh
tritnative --troh_jup
tritnative hilf_mas examples/cvnss.trit
tritnative --maul luly hilf_mas examples/cvnss.trit
tritnative examples/cvnss.trit
tritnative luzd --ciwq bagz --tiwy_ded --wuld places.csv --cotf_chonr 1,2 --sob_wyly 2 --zagr json --dikj places.json
```
Màu ANSI: 94 xanh dương sáng (alias CVNSS), 92 xanh lá sáng (tên tiếng Anh/chuẩn kỹ thuật), 93 vàng (toán tử, dấu, 0/trit literal), 91 đỏ (diagnostic stderr), 97 trắng (khác). Không chèn ANSI vào stdout dữ liệu hoặc file export, kể cả --maul luly. Chế độ auto phát hiện TTY, tôn trọng NO_COLOR; luly buộc màu cho hiển thị mã/lỗi, kogy tắt. Windows bật Virtual Terminal Processing khi có console hỗ trợ. hilf_mas chỉ hiển thị nguồn, không chạy; khi pipe không màu mặc định. Lỗi có tiền tố tiếng Việt; thông báo runtime cũ có thể còn tiếng Anh. GUI hiện dùng mẫu CVNSS nhưng không có ANSI color renderer; CLI là phạm vi màu.

## Kiểm tra lại
`node native/cvnss/verify.mjs /path/to/cvnss4_0_converter.js` với converter gốc người dùng cung cấp. Không cần converter hay Node lúc chạy native. CTest kiểm thử cú pháp, màu và JSON/CBOR sạch. Chưa có chuyển đổi toàn văn CVNSS4.0 trong runtime. Ví dụ báo cáo và pipeline ưu tiên bản CVNSS: `../examples/report_cvnss.trit`, `../examples/report.cvnss.stream.tsv`.
