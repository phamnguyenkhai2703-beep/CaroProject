# So sánh Project hiện tại với bản gốc của Bảo - giờ tui sẽ gọi nó là caroV2



> Project hiện tại đã **gộp đầy đủ 100% tính năng mới của `caroV2`** (nhạc nền `ueotan - Mario Paint.mp3`, các màn hình `LoadGame`, `ShowSettings`, `ShowCredit`, `ChoosingMode`, và đổi click nút sang `IsMouseButtonPressed`), đồng thời bổ sung thêm hệ thống đồ họa, font chữ và tự động scale cửa sổ theo độ phân giải màn hình.

---

## 1. Các file tài nguyên khác biệt trong `resources/`

| File trong `resources/` | `caroV2` | Project hiện tại | Mục đích |
| :--- | :---: | :---: | :--- |
| `ueotan - Mario Paint.mp3` | Có | Có (đã copy sang) | Nhạc nền game |
| `menu_bg.png` (`800×800`) | Không | **Mới thêm** | Ảnh nền Main Menu & các màn hình phụ theo chủ đề **MrBest \$1000** |
| `game_bg.png` (`800×800`) | Không | **Mới thêm** | Ảnh nền màn hình chơi game (chừa khung sáng `600×600` cho bàn cờ & dải trắng dưới đáy) |
| `piece_o.png` (`60×60`) | Không | **Mới thêm** | Icon quân cờ **O** (nền trong suốt) |
| `piece_x.png` (`60×60`) | Không | **Mới thêm** | Icon quân cờ **X** (nền trong suốt) |
| `btn_normal.png` | Không | **Mới thêm** | Texture nút trạng thái bình thường (9-patch) |
| `btn_hover.png` | Không | **Mới thêm** | Texture nút khi di chuột (9-patch) |
| `btn_pressed.png` | Không | **Mới thêm** | Texture nút khi nhấn giữ (9-patch) |
| `btn_disabled.png` | Không | **Mới thêm** | Texture nút khi bị khóa trong lúc đang chơi (9-patch) |
| `game_font.ttf` | Không | **Mới thêm** | Font **Fredoka Bold** (Google Fonts, OFL) |

---

## 2. Các file build khác biệt ở thư mục gốc

- `Makefile`, `CaroProject.make`, `raylib.make`, `CaroProject.exe`: được sinh ra để build trực tiếp bằng `mingw32-make` (MinGW-W64), trong khi `caroV2` chỉ có file project Visual Studio (`.slnx`, `.vcxproj`).
- `CHANGES_VS_CAROV2.md`: file ghi chú so sánh này.

---

## 3. Các thay đổi chi tiết trong `src/main.c`

Toàn bộ logic trò chơi cốt lõi (luật kiểm tra thắng 5 ô ngang/dọc/chéo, hòa 100 ô, trạng thái `AppState` 1–6, tọa độ bàn cờ `100..700`, tọa độ các nút bấm, bật/tắt nhạc nền) được **giữ nguyên hoàn toàn** so với `caroV2`. Các phần mở rộng chỉ nằm ở lớp hiển thị và cửa sổ:

### 3.1. Quản lý tài nguyên (`Texture2D` & `Font`)
- Khai báo thêm 8 biến `Texture2D` (`MenuBgTex`, `GameBgTex`, `PieceOTex`, `PieceXTex`, `BtnNormalTex`, `BtnHoverTex`, `BtnPressedTex`, `BtnDisabledTex`) và 1 biến `Font` (`GameFont`).
- Trong `main()`:
  - Gọi `SearchAndSetResourceDir("resources")` để tự tìm thư mục `resources/` dù chạy file `.exe` từ thư mục gốc hay `bin/Debug/`.
  - **Lưu ý quan trọng về đường dẫn nhạc**: Do `SearchAndSetResourceDir("resources")` đã đổi thư mục làm việc vào thẳng `resources/`, lệnh nạp nhạc được đổi từ:
    - `caroV2`: `LoadMusicStream("resources/ueotan - Mario Paint.mp3")`
    - Hiện tại: `LoadMusicStream("ueotan - Mario Paint.mp3")`
  - Nạp 8 texture + `LoadFontEx("game_font.ttf", 64, 0, 0)` (bật lọc `TEXTURE_FILTER_BILINEAR`), và giải phóng toàn bộ (`UnloadTexture`, `UnloadFont`) trước `CloseWindow()`.
  - Tất cả các chỗ vẽ ảnh/font đều có **fallback an toàn**: nếu xóa/thiếu file trong `resources/`, game tự quay về vẽ hình học + chữ mặc định như `caroV2` mà không bị lỗi.

### 3.2. Hiển thị nút bấm, quân cờ và chữ (`DrawGameText`, `DrawGameTextCentered`, `ButtonProcessing`, `DisplayGridContent`)
- Thêm 2 hàm phụ trợ:
  - `DrawGameText(...)`: vẽ chữ bằng `GameFont` (fallback `DrawText`).
  - `DrawGameTextCentered(...)`: tự đo kích thước chữ bằng `MeasureTextEx`, tự căn giữa vào khung và tự co nhẹ cỡ chữ nếu dài hơn `maxWidth`.
- `ButtonProcessing(...)`: vẽ nút bằng `DrawTextureNPatch` theo 4 trạng thái (`normal`, `hover`, `pressed`, `disabled`) và căn giữa chữ bằng `GameFont`.
- `DisplayGridContent(...)`: vẽ quân cờ bằng `PieceOTex` / `PieceXTex` thay cho chữ `"O"` / `"X"`.

### 3.3. Hiển thị trạng thái lượt chơi & kết quả (`DisplayCurrentPlayer`, `DisplayOWins`, `DisplayXWins`, `DisplayDraw`)
- `caroV2`: vẽ chữ cố định tại `x = 100, y = 720, fontSize = 60`.
- Hiện tại: căn giữa tự động trong dải banner dưới đáy (`y = 755`), dùng `GameFont` cỡ `46–48`, và hiển thị trực tiếp icon `PieceOTex`/`PieceXTex` ngay cạnh dòng `"Current player:"`.

### 3.4. Giao diện các màn hình (`ShowMainMenu`, `PlayingGame`, `LoadGame`, `ShowSettings`, `ShowCredit`, `ChoosingMode`)
- `ShowMainMenu`, `LoadGame`, `ShowSettings`, `ShowCredit`, `ChoosingMode` đều vẽ nền `MenuBgTex`.
- `PlayingGame` vẽ nền `GameBgTex`.
- `ShowSettings`: thêm nền trắng bán trong suốt (`Fade(WHITE, 0.9f)`) cho ô nhãn `"Audio"` và căn giữa chữ bằng `GameFont` để nổi bật trên nền màu.
- `ChoosingMode`: thêm khung bo góc bán trong suốt (`DrawRectangleRounded` + viền `GOLD`) phía sau 5 dòng chữ hướng dẫn `PvP` / `PvE` để đọc rõ trên nền `MenuBgTex`.

### 3.5. Tự động scale cửa sổ theo độ phân giải màn hình
- `caroV2`: cố định cửa sổ `800×800`, không thể resize (trên màn hình `1366×768` bị khuất dải chữ dưới đáy `y = 720..780`).
- Hiện tại:
  - Bật `FLAG_WINDOW_RESIZABLE` và tự kiểm tra `GetMonitorWidth` / `GetMonitorHeight` khi khởi động; nếu màn hình nhỏ hơn `800×800` thì tự thu nhỏ cửa sổ vừa khít (ví dụ `678×678` trên màn `1366×768`) và căn giữa màn hình.
  - Vẽ toàn bộ game vào `RenderTexture2D` kích thước `800×800` rồi scale tỷ lệ 1:1 ra cửa sổ bằng `DrawTexturePro` (lọc `TEXTURE_FILTER_BILINEAR`).
  - Quy đổi ngược tọa độ chuột `MousePosition` theo `scale` và `offset` để click vào nút và ô bàn cờ luôn chính xác ở mọi kích thước cửa sổ.
