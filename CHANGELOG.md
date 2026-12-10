# Changelog

Tất cả các thay đổi quan trọng của dự án **CaroProject** (*Giải thưởng \$1000 của MrBest*) được ghi nhận tại file này theo chuẩn [Keep a Changelog](https://keepachangelog.com/).

---

## [2.3.1] - 2026-12-10

### Changed (Cập nhật)
- **Màn hình Credit (`ShowCredit()`)**:
  - Bổ sung đầy đủ thông tin đồ án (song ngữ Anh / Việt): môn **Cơ sở lập trình**, GVHD **Trương Toàn Thịnh**, **Nhóm 02 (K26)** — **Khoa Công nghệ Thông tin** — **Trường ĐH Khoa học Tự nhiên, ĐHQG-HCM**, cùng danh sách 5 thành viên (*Phạm Nguyên Khải, Đào Trọng Phú, Nguyễn Gia Bảo, Đoàn Gia Huy, Đỗ Văn Thức*), giữ nguyên thông tin `C & Raylib` và nhạc nền `Mario Paint (ueotan)`.

---

## [2.3.0] - 2026-12-09

### Added (Tính năng mới)
- **Hệ thống Lưu/Tải không giới hạn & Đặt tên ván lưu (Unlimited Saves & Custom Name)**:
  - Nâng cấp định dạng lưu lên `CARO_SAVE_V2` (tương thích ngược hoàn toàn với các file `slot1..3.txt` cũ).
  - Cho phép nhập tên tùy chọn cho ván lưu ngay trong hộp thoại **Lưu**; nếu để trống sẽ tự dùng tên mặc định kèm chế độ chơi và thời gian lưu (`DD/MM/YYYY HH:MM`).
  - Hỗ trợ **Lưu ván mới** (tạo file mới tự động) hoặc **Ghi đè** ván cũ, danh sách tự sắp xếp mới nhất lên đầu kèm lăn chuột và nút chuyển trang `< / >`.
  - Màn hình **Load Game** hiển thị tổng số ván đã lưu, phân trang/lăn chuột, và bổ sung nút **Xóa (Del/Xóa)** kèm hộp thoại xác nhận tránh xóa nhầm.
- **3 thanh kéo âm lượng trong Settings (Master / BGM / SFX)**:
  - Thêm thanh **Master (Âm lượng chung)** nằm trên cùng điều chỉnh tổng thể cả hai kênh, kèm 2 thanh riêng biệt bên dưới cho **Nhạc nền (BGM)** và **Hiệu ứng bấm nút (SFX)** (0%–100%).
  - Đồng bộ với nút bật/tắt **Audio (ON/OFF)** và phát âm thanh mẫu khi thả thanh kéo Master/SFX.
- **Tự động lưu & khôi phục cài đặt (`saves/settings.txt`)**:
  - Tự động ghi nhớ Ngôn ngữ (`EN/VI`), trạng thái bật/tắt âm thanh và mức âm lượng của cả 3 thanh kéo giữa các lần mở game.

### Changed (Cải tiến UX)
- **Luồng `Main menu → Lưu trước`**: Khi chọn **Lưu trước** từ hộp thoại xác nhận thoát giữa ván, ngay sau khi lưu mới hoặc ghi đè thành công, game sẽ **tự động thoát thẳng về Main Menu** (kèm thông báo xác nhận đã lưu) thay vì quay lại bàn cờ.

---

## [2.2.0] - 2026-12-09

### Added (Tính năng mới)
- **Thoát / Chơi lại ngay giữa ván game (Mid-game Exit & Restart)**:
  - Mở khóa 2 nút **Main menu / Menu chính** và **Restart / Chơi lại** ngay trong lúc đang đánh (`IsPlayingGame == true`).
  - Khi bàn cờ đã có nước đi, bấm **Main menu** sẽ mở hộp thoại xác nhận (*"Thoát ván hiện tại?"*) với 3 lựa chọn: **Lưu trước** (mở bảng Save 3 slot), **Thoát**, hoặc **Hủy**; bấm **Restart** sẽ mở hộp thoại xác nhận **Chơi lại** / **Hủy**. Khi bàn cờ còn trống hoặc ván đã kết thúc, bấm là thực thi ngay.
- **Vẽ đường thắng 5 ô (Winning 5-in-a-row Line)**:
  - Bổ sung `CheckWinnerEx()` tách biệt khỏi AI `Minimax()` để ghi nhận tọa độ ô đầu–cuối của chuỗi 5 ô thắng (ngang, dọc, chéo chính, chéo phụ) mà không bị nhiễu khi AI tính nước.
  - Tô highlight 5 ô thắng viền vàng kèm đường kẻ đậm 3 lớp (bóng mờ + viền trắng + lõi đỏ/xanh theo phe thắng, bo tròn hai đầu) bằng `DrawLineEx`.
  - Hỗ trợ hiển thị lại đường thắng tự động khi tải (`Load Game`) một ván đã kết thúc.
- **Đánh dấu ô vừa đánh gần nhất (Last Move Highlight)**:
  - Đánh dấu nổi bật ô mới đánh gần nhất (cả nước của người chơi lẫn nước của máy trong PvE) bằng nền vàng nhạt và viền cam (`ORANGE`).
  - Lưu kèm tọa độ nước đi gần nhất vào file save (`saves/slot*.txt`) và vẫn tương thích ngược hoàn toàn với file save cũ từ `v2.1.0`.

---

## [2.1.0] - 2026-12-07

### Added (Tính năng & tài nguyên mới)
- **Âm thanh bấm nút (Button SFX)**:
  - Thêm hiệu ứng âm thanh [resources/btn_click.wav](resources/btn_click.wav), chỉ phát khi nhấn các nút bấm (không phát khi đánh quân `O`/`X` trên bàn cờ).
  - Nút **Audio (ON/OFF)** trong `Settings` bật/tắt đồng bộ cả nhạc nền (BGM) và âm thanh bấm nút (SFX).
- **Chế độ PvE với 3 mức độ khó (Easy / Medium / Hard)**:
  - Thêm màn hình chọn độ khó (`AppState = 8`) khi chọn `PvE`.
  - **Easy (Dễ)**: AI đánh thiên về các ô lân cận ngẫu nhiên, thỉnh thoảng mới chặn/ăn nước rõ.
  - **Medium (Vừa)**: AI chấm điểm tấn công/phòng thủ theo chuỗi 2–3–4 ô, biết ăn ngay và chặn nước nguy hiểm.
  - **Hard (Khó)**: AI dùng **Minimax + Alpha-Beta Pruning** kết hợp đánh giá mẫu Caro 10×10.
- **Chọn nhân vật (Cảm hứng Squid Game)**:
  - Thêm màn hình chọn nhân vật (`AppState = 7`) với 4 nhân vật kèm ảnh đại diện `128×128`:
    - `Player 456` ([resources/char_456.png](resources/char_456.png))
    - `Player 067` ([resources/char_067.png](resources/char_067.png))
    - `Player 218` ([resources/char_218.png](resources/char_218.png))
    - `Front Man` ([resources/char_frontman.png](resources/char_frontman.png))
  - Hỗ trợ cả **PvP** (Player 1 chọn → Player 2 chọn) và **PvE** (Người chơi chọn nhân vật, máy tự chọn đối thủ khác).
  - Hiển thị **Avatar + Tên nhân vật** ở dải trạng thái lượt chơi và thông báo người thắng.
- **Lưu & Tải màn chơi (Save / Load Game — 3 slot)**:
  - Thêm nút **Save / Lưu** ngay trên thanh công cụ trong màn hình chơi (hoạt động cả khi ván đang diễn ra), mở bảng chọn 1 trong 3 ô lưu (`saves/slot1.txt` – `slot3.txt`) kèm tùy chọn quay về Menu chính hoặc Tiếp tục.
  - Lưu đầy đủ trạng thái: chế độ chơi (`PvP`/`PvE`), độ khó AI, lượt đi hiện tại, nhân vật P1 & P2, trạng thái ván và toàn bộ bàn cờ `10×10`.
  - Hoàn thiện màn hình **Load Game** (`AppState = 3`) hiển thị tóm tắt từng slot để bấm tải lại và chơi tiếp ngay.
- **Đa ngôn ngữ Anh / Việt (EN / VI)**:
  - Thêm nút chuyển ngôn ngữ **`Language: English / Tiếng Việt`** trong màn hình **Settings** (`AppState = 4`).
  - Việt hóa đầy đủ giao diện menu, nút bấm, hướng dẫn, độ khó, nhân vật, save/load và thông báo thắng/thua/hòa.

### Changed (Thay đổi)
- **Font chữ tiếng Việt**: Đổi [resources/game_font.ttf](resources/game_font.ttf) từ *Fredoka Bold* (thiếu dấu tiếng Việt) sang **Baloo 2 Bold** (hỗ trợ 100% tiếng Việt) và nạp đầy đủ bảng mã Unicode tiếng Việt trong `LoadVietnameseFont()` tại [src/main.c](src/main.c).
- **Tái cấu trúc kiểm tra thắng/hòa**: Gộp 8 vòng lặp kiểm tra thắng rời rạc trong `DisplayBoardContent()` thành hàm `CheckWinner()` dùng chung cho cả người chơi và AI (loại bỏ toàn bộ cảnh báo `-Wshadow` khi biên dịch).
- **`.gitignore`**: Bổ sung bỏ qua thư mục `saves/` (và `/*.exe`, `*.make` trong khi vẫn giữ `build/premake5.exe`).

---

## [2.0.0] - 2026-12-06

### Added
- Gộp toàn bộ tính năng từ nhánh `caroV2`: nhạc nền `resources/ueotan - Mario Paint.mp3`, các màn hình `LoadGame`, `ShowSettings`, `ShowCredit`, `ChoosingMode`, và đổi click nút sang `IsMouseButtonPressed`.
- Tích hợp bộ đồ họa chủ đề **MrBest \$1000** (`menu_bg.png`, `game_bg.png`, `piece_o.png`, `piece_x.png`, 4 trạng thái nút 9-patch `btn_*.png`).
- Tự động scale cửa sổ `800×800` bằng `RenderTexture2D` (kèm `FLAG_WINDOW_RESIZABLE` và quy đổi tọa độ chuột) để hiển thị trọn vẹn trên màn hình `1366×768`.
