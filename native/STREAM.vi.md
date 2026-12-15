# TritLang Stream 0.4.0 — AWK + Sed + Grep cho tiếng Việt

C++17 CLI, không tải toàn bộ file vào RAM. Giữ nguyên DSL v0.3, C ABI 1, Pascal/Delphi SDK. Stream là đường thực thi riêng không bị giới hạn tổng đọc 32 MiB / output 1 MiB của VM. Mỗi record tối đa 1 MiB, 4096 trường; bộ nhớ phụ thuộc record/schema, không phụ thuộc tổng số dòng. Chưa đo RSS hay benchmark đa GB. UTF-8 nghiêm ngặt; lower tiếng Việt dựng sẵn, không NFC/NFD, không tự bỏ dấu. Không có regex đầy đủ; glob * và ? theo Unicode scalar (whole field), giới hạn 256 scalar; literal filter và replacement phân biệt hoa thường, --ignore-case áp dụng filter. Không tương thích cú pháp AWK/sed/grep hoàn toàn.

## Build
```sh
cmake -S native -B build-native -DCMAKE_BUILD_TYPE=Release
cmake --build build-native --config Release
ctest --test-dir build-native -C Release --output-on-failure
```
Linux: build-native/tritnative; Windows Visual Studio: build-native/Release/tritnative.exe.

## One-liner
```sh
tritnative stream --input corpus.txt --where 1 "Việt Nam" --output filtered.txt
tritnative stream --input logs.txt --exclude 1 "DEBUG" --replace 1 "ERROR" "LOI" --output logs-clean.txt
tritnative stream --from csv --header --input native/examples/places.csv --select 1,2 --int 2 --format json --output places.json
tritnative stream --from csv --header --input native/examples/places.csv --geo 3 4 --select 1,2 --int 2 --format geojson --output places.geojson
tritnative stream --from csv --header --input native/examples/places.csv --format markdown --output places.md
tritnative stream --from csv --header --input native/examples/places.csv --format yaml --output places.yaml
tritnative stream --from csv --header --input native/examples/places.csv --int 2 --format cbor --output places.cbor
tritnative stream --plan native/examples/report.stream.tsv --input native/examples/places.csv --output report.json
```

## Pipeline
Read record → strict UTF-8 → schema → AND filters (original record) → replace fields in order → project → serializer.
--from lines (default, whole line col1), csv (quoted fields, escaped quotes, multiline), tsv (tabs, no quoting); --header first record names, otherwise col1..colN. Fixed width, reject duplicates/empty header/ragged rows. --where COL LITERAL, --exclude COL LITERAL, --glob COL PATTERN; COL=0 raw record, else 1-based field. --ignore-case affects all filters only. --replace COL OLD NEW literal global, original nonempty; --select 1,3 ordered unique; --int 2,4 strict signed int64 in JSON/YAML/CBOR (no auto-coercion, leading zeros normalized); text/Markdown preserve source strings. --geo LON LAT indexes original input, validates WGS84 decimal coordinate range. --input/- stdout stdin binary on Windows, no implicit shell. --output path refuses existing file, deletes new partial file on caught error; stdout can be partial on error, check exit code. No in-place editing; avoid shell redirection to same input. Not an OS sandbox; use trusted local paths, no concurrent manipulation.

## Six output formats
- text: escaped TSV (backslash, tab, CR, LF), no header; one field line for default lines.
- JSON: array of objects, UTF-8, names from schema, strings default.
- GeoJSON: RFC 7946 FeatureCollection of Point only, longitude then latitude, WGS84 decimal degrees; no CRS reprojection or geometry inference; properties projected fields.
- Markdown: table with escaped markup, multiline as br; no markdown execution.
- YAML: YAML 1.2 sequence of JSON flow maps, empty sequence []; no anchors, tags or implicit typing.
- CBOR: RFC 8949 indefinite-length array of definite maps, text strings and signed integers; binary not JSON text; not deterministic canonical CBOR.
All streamed directly to output, no full JSON DOM.

## Reusable plan
UTF-8 .stream.tsv, one option per line separated by literal TAB, # at start comment. Example:
```text
--from<TAB>csv
--header
--where<TAB>1<TAB>Bến
--select<TAB>1,2
--int<TAB>2
--format<TAB>json
```
No input/output paths in plan; user supplies CLI paths. No nested plan. This is declarative script, not full AST DSL. Native DSL v0.3 also gets replace(text,old,new) and glob(text,pattern); existing read/write/scan limits unchanged.

## Benchmark tái lập (tùy chọn, không phải kết quả đã đo)
`python native/tests/stream_bench.py /path/to/tritnative --mib 1024` sinh dữ liệu theo block, chạy stream lọc toàn bộ bản ghi và ghi file mới; in thời gian, throughput và số byte. Linux nếu có /usr/bin/time sẽ in RSS tiến trình. Cần đủ dung lượng đĩa khoảng 2 lần input. Không phải benchmark đối chiếu AWK; không chạy mặc định trong CI.

## References
Original implementation, no copied third-party code. Learning resources: [Command-line-text-processing](https://github.com/learnbyexample/Command-line-text-processing), [learn_gnuawk](https://github.com/learnbyexample/learn_gnuawk), [learn_gnused](https://github.com/learnbyexample/learn_gnused), [awesome-awk](https://github.com/freznicek/awesome-awk), [structured-text-tools](https://github.com/dbohdan/structured-text-tools), [x-cmd](https://github.com/x-cmd/x-cmd). Standards: [RFC 7946](https://www.rfc-editor.org/rfc/rfc7946), [RFC 8949](https://www.rfc-editor.org/rfc/rfc8949), YAML 1.2. References are learning links, not dependencies.
