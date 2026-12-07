# Changelog

Tất cả các thay đổi quan trọng của dự án **CaroProject** (*Giải thưởng \$1000 của MrBest*) được ghi nhận tại file này theo chuẩn [Keep a Changelog](https://keepachangelog.com/).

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
