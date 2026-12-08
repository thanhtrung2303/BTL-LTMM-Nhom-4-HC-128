# Oracle độc lập HC-128 cho TV09

## Nguồn được chọn

Ưu tiên dùng bản C reference do Hongjun Wu công bố trên trang nghiên cứu của tác giả:

- Trang dự án: https://www3.ntu.edu.sg/home/wuhj/research/hc/index.html
- File reference: https://www3.ntu.edu.sg/home/wuhj/research/hc/hc128_ref.h
- Chương trình tạo keystream đi kèm: https://www3.ntu.edu.sg/home/wuhj/research/hc/hc128_TestKeystream.c
- Tác giả: Hongjun Wu.
- Trang nguồn ghi lần cập nhật: 15/12/2009.
- Bài mô tả: *The Stream Cipher HC-128*, LNCS 4986 (2008), tr. 39–47.

Trang của tác giả công bố đây là reference implementation bằng C và cho biết HC-128 được cung cấp tự do, không thuộc patent. Tuy nhiên, trước khi sao chép hoặc phân phối lại file mã nguồn, cần kiểm tra điều khoản license cụ thể của chính file; không tự suy diễn tuyên bố “freely available” thành một license mã nguồn cụ thể.

## Quy trình cố định oracle

Trước khi dùng làm differential oracle:

1. Tải đúng file từ URL nêu trên; không lấy một bản `latest` không rõ nguồn.
2. Lưu bản gốc riêng, không chỉnh sửa thuật toán reference.
3. Ghi SHA-256 của file tải được, ngày tải, URL, compiler và cờ build vào manifest.
4. Kiểm tra reference với các KAT công bố trong tài liệu HC-128 trước khi dùng để sinh expected cho các ca ngẫu nhiên.
5. Adapter của nhóm phải tách biệt với mã reference; mọi thay đổi portability phải được ghi lại và review.

## Lưu ý portability

Reference gốc truy cập key/IV thông qua con trỏ `uint32*`, vì vậy cách diễn giải byte phụ thuộc alignment và endian của máy. Adapter phải cung cấp vùng key/IV căn chỉnh phù hợp, xác nhận little-endian trên môi trường chạy, và không sửa trực tiếp phép toán của reference để “làm cho khớp” với implementation đang kiểm thử.

Không được dùng reference làm oracle nếu KAT độc lập chưa khớp. Không được dùng output của implementation nhóm để tạo expected. Không được ghi PASS nếu thiếu reference, thiếu manifest hoặc adapter chưa được xác minh.

## Trạng thái tích hợp

- Nguồn đã xác định: **có**.
- File reference đã được tải và checksum: **chưa thực hiện trong commit này**.
- License file đã được xác minh: **chưa**.
- Adapter C đã được viết và kiểm tra KAT: **chưa**.
- Differential suite TV09: **chưa chạy**.

Các mục chưa hoàn tất phải được giữ ở trạng thái BLOCKED/NOT RUN, không đổi thành PASS.
