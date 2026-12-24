# Đặc tả dự án ChessCpp

## 1. Tổng quan

**ChessCpp** là ứng dụng cờ vua trên máy tính, viết bằng C++ và dùng SFML 3 để hiển thị giao diện đồ họa. Người dùng có thể chơi với máy, chơi hai người trên cùng máy hoặc xem hai thuật toán AI đấu với nhau.

Đặc tả này mô tả phạm vi và hành vi đang được triển khai trong mã nguồn hiện tại.

## 2. Mục tiêu và phạm vi

- Cung cấp bàn cờ đồ họa 8×8 cùng hình ảnh quân cờ.
- Hỗ trợ ba chế độ: người chơi với AI, hai người chơi cục bộ và AI đấu AI.
- Sinh và kiểm tra nước đi hợp lệ, quản lý trạng thái ván cờ và các luật đặc biệt.
- Cung cấp lịch sử nước đi, xem lại ván, hoàn tác, bắt đầu lại và xuất dữ liệu.
- Lưu kết quả các ván hoàn tất để xem trong màn hình lịch sử.

Ứng dụng hiện không có chơi trực tuyến, tài khoản người dùng, đồng bộ dữ liệu qua mạng hoặc đồng hồ tính giờ cho mỗi bên.

## 3. Người dùng và chế độ chơi

### 3.1. Chơi đơn (Singleplayer)

- Một người chơi đấu với AI.
- Mặc định người chơi cầm quân Trắng; màu quân người chơi có thể đổi trong Settings.
- AI dùng tìm kiếm Iterative Deepening kết hợp Alpha-Beta và Quiescence Search.
- Thời gian suy nghĩ của AI có thể đặt ở mức 500, 1500 hoặc 3000 ms.

### 3.2. Hai người chơi (Multiplayer)

- Hai người chơi lần lượt đi trên cùng máy, dùng chung cửa sổ và thiết bị nhập liệu.
- Cả hai bên đều điều khiển bằng chuột.
- Hoàn tác một lần sẽ lùi một nước đi.

### 3.3. AI đấu AI (AI vs AI)

- Trắng dùng NegaMax với cắt tỉa Alpha-Beta.
- Đen dùng Iterative Deepening với Quiescence Search.
- Hai AI tự động lần lượt chọn và thực hiện nước đi.
- Màn hình ván đấu hiển thị tên engine tương ứng với mỗi bên.

## 4. Luật và trạng thái cờ

- Bàn cờ tiêu chuẩn 8×8; Trắng đi trước.
- Các loại quân được hỗ trợ: tốt, xe, mã, tượng, hậu và vua.
- Nước đi được kiểm tra để ngăn người chơi để vua của mình ở trạng thái bị chiếu.
- Hỗ trợ nhập thành hai phía, bắt tốt qua đường và phong tốt.
- Khi phong tốt, người chơi có thể chọn hậu, xe, tượng hoặc mã. Nếu đóng hộp thoại bằng Escape, tốt được phong thành hậu.
- Kết thúc ván khi chiếu bí hoặc hòa do hết nước đi hợp lệ mà không bị chiếu (stalemate).
- Kết quả ván hoàn tất được xác định và lưu trong lịch sử.

**Giới hạn luật hiện tại:** trạng thái kết thúc ván ở luồng chơi chính được xác định bằng chiếu bí và stalemate. Các điều kiện hòa chính thức khác như hòa do lặp thế cờ ba lần, luật 50 nước, thiếu lực lượng chiếu bí hoặc thỏa thuận hòa chưa được triển khai thành điều kiện kết thúc ván cho người chơi.

## 5. Giao diện và thao tác

### 5.1. Kích thước và bố cục

- Cửa sổ có kích thước 762×512 pixel: bàn cờ 512×512 và bảng thông tin 250×512.
- Menu chính có các mục Singleplayer, Multiplayer, AI vs AI, Settings, Quit và Match History.
- Bàn cờ hiển thị ký hiệu cột và hàng; hình ảnh quân cờ được tải từ thư mục `images`.
- Có giao diện sáng/tối, hiệu ứng di chuyển và âm báo nước đi.

### 5.2. Chơi trên bàn cờ

- Nhấp vào ô xuất phát rồi ô đích để chọn nước đi.
- Chỉ nước nằm trong danh sách nước đi hợp lệ mới được thực hiện.
- Có thể nhấp lại ô đang chọn để bỏ chọn.
- Khi có nước đi hợp lệ, quân cờ có thể được làm nổi bật trên bàn cờ.
- Khi ván kết thúc, ứng dụng hiển thị bên thắng hoặc stalemate.

### 5.3. Bảng nước đi

Bảng bên phải hiển thị các nước đi theo cặp Trắng/Đen, tối đa 14 hàng cùng lúc.

- Có thể cuộn danh sách bằng con lăn chuột.
- Nhấp vào một hàng để xem lại vị trí bàn cờ tại thời điểm đó.
- Các nút Prev, Next và Live cho phép lùi, tiến từng lượt hoặc quay về vị trí hiện tại.
- Việc xem lại không thay đổi trạng thái thực của ván.
- Nước đi dùng ký hiệu đại số đơn giản do ứng dụng tạo ra; đây không phải định dạng PGN đầy đủ.

### 5.4. Điều khiển trong ván

| Thao tác | Hành vi |
|---|---|
| Nhấp hai ô trên bàn | Chọn và thực hiện nước đi hợp lệ |
| `Z` hoặc nút Undo | Hoàn tác; ở Singleplayer lùi qua nước AI và nước người chơi trước đó nếu có |
| `R` hoặc nút New | Bắt đầu lại ván hiện tại |
| `F` hoặc nút Flip | Lật hướng bàn cờ |
| `T` hoặc nút Theme | Chuyển giao diện sáng/tối |
| `S` hoặc nút Sound | Bật/tắt âm báo |
| `E` hoặc nút Export | Xuất lịch sử ra tệp văn bản |
| Mũi tên trái/phải hoặc Prev/Next | Xem lại từng lượt |
| Escape | Thoát xem lại; nhấn tiếp để rời ván về menu chính |
| Đóng cửa sổ | Thoát ứng dụng |

### 5.5. Settings

Settings cho phép cấu hình:

- Màu quân người chơi trong Singleplayer (Trắng/Đen).
- Thời gian suy nghĩ AI: 500, 1500 hoặc 3000 ms.
- Hoạt ảnh: Off, Fast, Normal hoặc Slow.
- Chủ đề bàn cờ: Light hoặc Dark.
- Hướng bàn cờ: On hoặc Off.
- Âm thanh: On hoặc Off.

Các thiết lập này được giữ trong bộ nhớ của tiến trình; hiện chưa có cơ chế lưu cấu hình sang lần chạy tiếp theo.

## 6. AI

- Đánh giá thế cờ dựa trên giá trị quân và điểm vị trí; có thêm đánh giá hỗ trợ chiếu bí trong tàn cuộc.
- Engine NegaMax sử dụng Alpha-Beta và độ sâu tìm kiếm cố định được định nghĩa trong mô-đun AI.
- Engine Iterative Deepening dùng giới hạn thời gian và độ sâu tối đa, kết hợp Quiescence Search cho các tình huống bắt quân/phong tốt và khi đang bị chiếu.
- Việc tính nước đi chạy trên luồng riêng để giao diện tiếp tục phản hồi.
- Khi AI không trả về nước đi nhưng vẫn có nước hợp lệ, ứng dụng dùng nước đi ngẫu nhiên dự phòng.

## 7. Lịch sử và xuất dữ liệu

### 7.1. Lịch sử ván

- Lưu trong `match_history.txt`, tương đối với thư mục làm việc khi chạy ứng dụng.
- Mỗi dòng có cấu trúc `mode|timestamp|result`.
- `mode` là `singleplayer`, `multiplayer` hoặc `aivsai`; thời gian có dạng `YYYY-MM-DD HH:MM`.
- Kết quả được ghi khi ván kết thúc bằng chiếu bí hoặc stalemate.
- Màn hình Match History chia dữ liệu thành ba nhóm theo chế độ, hiển thị tối đa 12 bản ghi mới nhất mỗi nhóm và thống kê tỷ lệ thắng/hòa của hai AI.
- Nếu tệp lịch sử không tồn tại, màn hình hiển thị danh sách trống.

### 7.2. Xuất lịch sử

- Tạo tệp `chess_history_YYYYMMDD_HHMMSS.txt` trong thư mục làm việc.
- Tệp gồm lịch sử các ván đã lưu và danh sách nước đi của ván hiện tại.
- Trạng thái thành công hoặc lỗi ghi tệp được hiển thị ở bảng thông tin trong ván.

## 8. Kiến trúc và công nghệ

| Thành phần | Trách nhiệm |
|---|---|
| `main.cpp` | Cửa sổ, menu, giao diện, nhập liệu, luồng ván, lịch sử và xuất dữ liệu |
| `ChessModel.h/.cpp` | Trạng thái bàn cờ, sinh nước đi, luật cờ, make/undo |
| `ChessAI.h/.cpp` | Đánh giá thế cờ và tìm kiếm nước đi cho AI |
| `images/` | Hình quân cờ và hình nền menu |

- Ngôn ngữ: C++17.
- Đồ họa/cửa sổ: SFML 3 (Graphics, Window, System).
- Đồng bộ và luồng: thư viện Threads của hệ thống.
- Hệ thống build: CMake; tệp thực thi mục tiêu là `ChessCpp`.
- Font được tìm kiếm qua một danh sách đường dẫn phổ biến; ảnh nền menu là tùy chọn. Tài nguyên quân cờ nằm trong `images/`.

## 9. Yêu cầu vận hành

- Cần môi trường C++17, CMake và SFML 3 với các thành phần Graphics, Window, System.
- Cần có quyền đọc thư mục ảnh và quyền ghi thư mục làm việc để lưu lịch sử/xuất tệp.
- Khi build, CMake cấu hình sao chép thư mục `images` và thư viện SFML runtime khả dụng cạnh chương trình.
- Ứng dụng được thiết kế cho giao diện cửa sổ desktop; âm báo dùng `Beep` trên Windows và chuông terminal trên nền tảng khác.

## 10. Tiêu chí nghiệm thu chức năng

1. Ứng dụng khởi chạy và hiển thị menu với các chế độ chơi, Settings, Match History và Quit.
2. Có thể bắt đầu cả ba chế độ; Singleplayer cho phép chọn màu người chơi.
3. Nước đi không hợp lệ bị từ chối; các nước đi hợp lệ và luật đặc biệt nêu ở mục 4 được xử lý.
4. Undo, New, Flip, Theme, Sound và xem lại nước đi hoạt động trong ván.
5. Chiếu bí và stalemate kết thúc ván, hiển thị kết quả và ghi một bản ghi lịch sử.
6. Match History phân nhóm dữ liệu và hiển thị thống kê AI vs AI.
7. Export tạo tệp có lịch sử đã lưu cùng nước đi của ván hiện tại; lỗi tạo/ghi tệp được báo cho người dùng.
