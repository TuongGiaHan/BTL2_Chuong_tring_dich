# Trình biên dịch UPL – BTL2

Dự án tiếp tục phát triển trình biên dịch UPL từ BTL1. Trong dự án bao gồm phân tích ngữ nghĩa, sinh mã trung gian Three-Address Code, sinh mã Jasmin để lắp ráp thành Java bytecode, và một bước tối ưu TAC cơ bản.

## 1. Cấu trúc thư mục

```text
BTL2_work/
├── BTL1.l                  # Lexer (Flex): token, vị trí dòng/cột, lỗi từ vựng
├── BTL1.y                  # Parser (Bison): văn phạm, dựng AST, hàm main điều phối
├── BTL1.h / BTL1.c         # Cấu trúc ASTNode; tạo, in, giải phóng AST
├── semantic.h / .c         # Bảng ký hiệu, kiểm tra ngữ nghĩa
├── tac.h / .c              # Sinh và xuất TAC (quadruple)
├── diag.h / .c
├── optimize.h / .c         # Lan truyền và gấp hằng số trên TAC
├── jasmin.h / .c           # Dịch TAC sang Jasmin (.j)
├── Makefile                # build, test, assemble
├── README.md
├── UPLProgram.class        # file .class mẫu (sinh bởi Jasmin)
└── tests/
    ├── lexical/            # lỗi từ vựng
    │   ├── invalid_character.upl
    │   ├── unterminated_comment.upl
    │   └── unterminated_string.upl
    ├── syntax/
    │   └── missing_semicolon.upl
    ├── semantic/
    │   ├── multiple_semantic_errors.upl
    │   ├── valid_nested_scope.upl          # + .tac.before, .tac, .j mẫu
    │   ├── test_semantic.c                 # unit test ngữ nghĩa
    │   └── README.md
    ├── tac/
    │   ├── tac_features.upl                # + .tac.before, .tac, .j mẫu
    │   └── test_tac.c                      # unit test TAC + tối ưu
    ├── jasmin/
    │   └── test_jasmin.c                   # unit test backend Jasmin
    └── extra_test/                         # test bổ sung (test1–test4.upl)
```

Các file sinh ra khi build (`BTL1.tab.c`, `BTL1.tab.h`, `lex.yy.c`, `upl_compiler`, `semantic_test`, `tac_test`, `jasmin_test`) không nằm trong cây trên; chạy `make clean` để xoá chúng.

Với mỗi chương trình `x.upl`, compiler tạo thêm: `x.upl.tac.before` (TAC trước tối ưu), `x.upl.tac` (TAC sau tối ưu) và `x.upl.j` (mã Jasmin).

## 2. Môi trường, build/chạy

Thực hiện các lệnh trong Ubuntu/WSL, tại thư mục chứa `Makefile`. Các công cụ được chạy trong terminal Ubuntu.

```bash
sudo apt update
sudo apt install -y build-essential flex bison make default-jdk jasmin-sable
```

Kiểm tra cài đặt:

```bash
gcc --version
flex --version
bison --version
java -version
jasmin -help
```

Để build và chạy, ta dùng:

```bash
make clean
make (hoặc make all)
```

Biên dịch một chương trình UPL:

```bash
./upl_compiler tests/tac/tac_features.upl
./upl_compiler tests/extra_test/test1.upl
```

Nếu thành công, compiler tạo các file:

- `tests/tac/tac_features.tac`: TAC nguyên bản, trước tối ưu.
- `tests/tac/tac_features.opt.tac`: TAC sau tối ưu.
- `tests/tac/tac_features.j`: mã Jasmin được sinh từ TAC đã tối ưu.
- `tests/tac/tac_features.class`

## 3. Kiểm thử

Chạy từng nhóm kiểm thử:

```bash
make check-semantic
make check-tac
make check-jasmin
```

Chạy toàn bộ kiểm thử:

```bash
make test
```

`make test` bao gồm kiểm thử đơn vị cho phân tích ngữ nghĩa, sinh TAC, tối ưu TAC, backend Jasmin và kiểm thử tích hợp các chương trình UPL. Các chương trình trong thư mục `tests/lexical`, `tests/syntax` và một số chương trình `tests/semantic` cố ý chứa lỗi; compiler phải báo lỗi và trả về mã thoát khác 0.

## 4. Phân tích ngữ nghĩa

Bảng ký hiệu lưu tên biến, kiểu dữ liệu, phạm vi, mã định danh duy nhất và vị trí khai báo. Phân tích ngữ nghĩa kiểm tra:

- Biến phải được khai báo trước khi sử dụng.
- Không khai báo trùng tên trong cùng phạm vi; cho phép che khuất tên ở phạm vi lồng nhau.
- Tương thích kiểu trong khởi tạo, phép gán, biểu thức số học, so sánh, điều kiện và `print`.
- Điều kiện của `if`, `do-while` và `for` phải có kiểu `bool`.
- Cố gắng tiếp tục phát hiện nhiều lỗi ngữ nghĩa trong một lần phân tích.

Các nút AST lưu thông tin vị trí nguồn, mã symbol và kiểu suy luận để dùng ở các giai đoạn sau.

## 5. Sinh mã trung gian TAC

TAC được lưu nội bộ dưới dạng danh sách quadruple tương đương `(op, arg1, arg2, result)`. Mã biến nội bộ `v<ID>` dựa trên symbol ID nên hai biến cùng tên ở các phạm vi khác nhau vẫn được phân biệt. Temporary có dạng `t0`, `t1`, ...; nhãn điều khiển có dạng `L0`, `L1`, ... .

Các cấu trúc được hỗ trợ gồm biểu thức số học và so sánh, phép gán, `print`, `if/else`, `do-while` và `for`. TAC có thể được xuất ra file văn bản và được dùng làm đầu vào cho backend Jasmin.

## 6. Sinh Java bytecode qua Jasmin
Compiler dịch TAC đã tối ưu sang mã hợp ngữ Jasmin (`<tên_file>.j`), không sinh mã nguồn Java và không gọi `javac` để thay thế bước dịch TAC. Backend trích xuất tên lớp Java từ tên tệp đầu vào (bỏ phần mở rộng `.upl`, ví dụ `tac_features.upl` sinh ra `.class public tac_features`) với phương thức `public static main(String[])`, ánh xạ biến và temporary sang các JVM local-variable slot, khởi tạo giá trị mặc định cho biến cục bộ, đồng thời phát sinh lệnh tải/lưu, số học, so sánh, nhảy và in[cite: 18].

Ngay sau khi tạo tệp `.j`, trình biên dịch tự động gọi trình lắp ráp `jasmin` để biên dịch thành tệp `<tên_file>.class` đặt trong **cùng thư mục với tệp nguồn** (có thể chỉ định đường dẫn công cụ khác qua biến môi trường `UPL_JASMIN`; nếu lắp ráp thất bại, lỗi mã `JVM` sẽ được ghi vào `.log`)[cite: 18].

Chạy chương trình sau khi biên dịch:

```bash
./upl_compiler tests/tac/tac_features.upl
java -cp tests/tac tac_features

## 7. Tối ưu TAC cơ bản

Dự án cài đặt một bước **lan truyền hằng số và gấp hằng số (constant propagation and constant folding)** trên TAC trước khi xuất TAC cuối cùng và sinh Jasmin. Đây là lựa chọn nhỏ, có phạm vi rõ ràng, không thay đổi AST và không cần triển khai các tối ưu phức tạp như loại bỏ mã chết hay phân tích luồng dữ liệu toàn cục.

### 7.1 Gấp hằng số

Nếu hai toán hạng của một phép toán là hằng số số nguyên, optimizer tính kết quả ngay trong lúc biên dịch. Ví dụ:

```text
# TAC trước tối ưu
 t0 = 2 + 3
 v7 = t0
 print v7

# TAC sau tối ưu
 t0 = 5
 v7 = 5
 print 5
```

Các phép toán được xét gồm `+`, `-`, `*`, `/`, `%`, `==`, `!=`, `<`, `<=`, `>` và `>=`. Trường hợp chia/modulo cho 0 hoặc phép tính tràn số không được gấp; biểu thức được giữ lại để xử lý ở thời gian chạy theo backend. Kết quả kiểu `int` chỉ được gấp khi nằm trong miền `int`.

### 7.2 Lan truyền hằng số

Khi TAC gán một hằng số cho biến hoặc temporary, optimizer ghi nhận giá trị đó và thay thế các lần sử dụng tiếp theo trong cùng đoạn mã tuyến tính. Khi đích được gán giá trị không hằng, thông tin hằng số tương ứng bị loại bỏ.

Để tránh lan truyền không hợp lệ qua vòng lặp hoặc nhánh, optimizer xóa các thông tin hằng số tại nhãn và lệnh nhảy có điều kiện/vô điều kiện. Vì vậy đây là tối ưu cục bộ, bảo thủ; nó ưu tiên tính đúng đắn hơn mức tối ưu.

### 7.3 Xem kết quả trước và sau

Mỗi lần biên dịch thành công, compiler lưu TAC trước tối ưu vào file `.tac` và TAC sau tối ưu vào file `.opt.tac`. File `.j` được sinh từ TAC sau tối ưu và file `.class` . Có file `.log` để xem lỗi.

## 8. Cấu trúc thư mục chính

- `BTL1.l`, `BTL1.y`: lexer và parser.
- `BTL1.h`, `BTL1.c`: cấu trúc AST và các hàm AST.
- `semantic.c`, `semantic.h`: phân tích ngữ nghĩa và bảng ký hiệu.
- `tac.c`, `tac.h`: sinh và xuất TAC.
- `diag.c`, `diag.h`: lưu lại lỗi cho vào file.log
- `optimize.c`, `optimize.h`: tối ưu TAC cơ bản cho Yêu cầu 4.
- `jasmin.c`, `jasmin.h`: dịch TAC sang Jasmin.
- `tests/`: chương trình kiểm thử và kiểm thử đơn vị.
- `Makefile`: build, test và assemble.

## 9. Giới hạn và ghi chú

Optimizer hiện chỉ thực hiện lan truyền/gấp hằng số trong các đoạn TAC tuyến tính; không thực hiện phân tích dữ liệu liên khối, loại bỏ mã chết, tối ưu vòng lặp hay tái cấu trúc AST. Một số cảnh báo Flex/Bison/GCC có thể xuất hiện khi build nhưng không nhất thiết là lỗi biên dịch; cần xác nhận bằng mã thoát của `make` và các lệnh test.
