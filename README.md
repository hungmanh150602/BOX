# BOX

## Cấu hình trên thẻ SD

Sao chép [`config.example.json`](./config.example.json) vào thư mục gốc của thẻ SD
và đổi tên thành `config.json`. Thêm các SSID/mật khẩu WiFi vào mảng `wifi`
(tối đa 20 mạng) và điền API key trên thẻ trước khi khởi động. API key có thể để
trống nếu không dùng dịch vụ tương ứng.

Mở mục WiFi trong menu để quét và hiển thị các SSID đang phát sóng. Chọn mạng
rồi nhấn đúp để kết nối nếu SSID có trong `config.json`; SSID chưa cấu hình sẽ
không thực hiện kết nối. Nếu mật khẩu sai, sau thời gian chờ thiết bị trở lại
danh sách mà không hiện thông báo lỗi.

Khi khởi động, thiết bị khởi tạo OLED, mount thẻ SD rồi đọc và kiểm tra
`/config.json`. Nếu không mount được thẻ hoặc cấu hình thiếu/sai, lỗi sẽ hiển thị
trên OLED và thiết bị dừng tại đó. Các chân phần cứng vẫn được khai báo trong mã
vì chúng cần thiết để khởi tạo OLED và giao tiếp với thẻ SD trước khi đọc cấu hình.

ESP-NOW dùng `espNowReceivers` để khai báo danh sách thiết bị (mỗi thiết bị có
`id` và `mac`). Mỗi câu lệnh trong bảng lệnh của firmware được gắn với một ID:
lệnh bật/tắt bơm được gửi riêng tới thiết bị có ID `pump`. Để thêm thiết bị,
thêm mục vào danh sách rồi ánh xạ lệnh tương ứng tới ID đó trong code. Chỉ dùng
`espNowReceivers`; mỗi thiết bị phải có `id` duy nhất và một địa chỉ `mac` hợp lệ
dạng chuỗi hex, ví dụ `"50:02:91:76:38:58"`. Mảng 6 số thập phân cũ vẫn được
chấp nhận để không làm hỏng cấu hình hiện có.