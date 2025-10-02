# Space Ping Pong SDL3

Một game ping pong nâng cao được phát triển bằng SDL3, lấy cảm hứng từ space-ping-pong Python version.

## Tính năng

### Game cơ bản
- **2 chế độ chơi**: vs Computer và vs Human
- **3 mức độ khó**: Easy, Medium, Hard
- **AI thông minh** với khả năng dự đoán và phản ứng khác nhau theo độ khó
- **Hệ thống điểm số** với game over khi đạt 11 điểm

### Hiệu ứng đặc biệt
- **Background stars** di chuyển tạo cảm giác không gian
- **Particle effects** khi bóng va chạm
- **Screen shake** khi ghi điểm
- **Trail effect** cho bóng
- **Menu animation** với gradient và rainbow effects

### Power-ups
- **SPEED_BOOST**: Tăng tốc độ bóng
- **PADDLE_GROW**: Làm paddle to hơn
- **PADDLE_SHRINK**: Làm paddle nhỏ hơn
- **MULTI_BALL**: Tạo thêm bóng
- **SHIELD**: Bảo vệ paddle
- **FREEZE**: Đóng băng game trong 2 giây
- **LASER**: Paddle có thể bắn laser
- **MAGNET**: Bóng bị hút về phía paddle

### Điều khiển
- **Player 1**: Mũi tên lên/xuống
- **Player 2**: W/S (trong chế độ vs Human)
- **Pause**: Space
- **Menu**: ESC

## Cài đặt và chạy

### Yêu cầu
- MinGW-w64 với g++ compiler
- SDL3 development libraries
- Windows 10/11

### Biên dịch
```bash
# Sử dụng Makefile
make -f Makefile_space_pingpong

# Hoặc biên dịch thủ công
g++ -std=c++17 -Wall -Wextra -I"SDL3-devel-3.2.22-mingw/SDL3-3.2.22/x86_64-w64-mingw32/include" -L"SDL3-devel-3.2.22-mingw/SDL3-3.2.22/x86_64-w64-mingw32/lib" space_pingpong_sdl3.cpp -lSDL3 -o space_pingpong_sdl3.exe
```

### Chạy game
```bash
# Copy DLL trước
make -f Makefile_space_pingpong dll

# Chạy game
./space_pingpong_sdl3.exe
```

## Cấu trúc code

### Classes chính
- **Game**: Quản lý game state và main loop
- **Ball**: Xử lý logic bóng và va chạm
- **Paddle**: Xử lý paddle và AI
- **Particle**: Hiệu ứng hạt
- **PowerUp**: Power-ups và hiệu ứng
- **Star**: Background stars
- **Vector2D**: Toán học vector 2D

### Game States
- **MENU**: Menu chính
- **PLAYING**: Đang chơi
- **PAUSED**: Tạm dừng
- **GAME_OVER**: Kết thúc game
- **HIGH_SCORES**: Bảng điểm cao

## So sánh với các game khác

### simple_pingpong.cpp
- Game cơ bản nhất
- Chỉ có paddle, bóng và AI đơn giản
- Không có power-ups

### advanced_pingpong.cpp
- Có menu và pause
- Có particle effects
- Có background stars
- Không có power-ups

### pingpong.cpp
- Game phức tạp nhất
- Có đầy đủ power-ups
- Có nhiều hiệu ứng đặc biệt
- Có high scores

### space_pingpong_sdl3.cpp (Game mới)
- Kết hợp tất cả tính năng tốt nhất
- Thêm power-ups mới (LASER, MAGNET)
- Cải thiện AI và hiệu ứng
- Code được tối ưu hóa cho SDL3

## Phát triển thêm

### Tính năng có thể thêm
- Sound effects
- Music background
- High score system thực sự
- Multiplayer network
- Custom themes
- Level progression
- Achievements

### Tối ưu hóa
- Texture caching
- Object pooling cho particles
- Better collision detection
- Performance profiling

## Lưu ý kỹ thuật

- Sử dụng SDL3 API mới nhất
- Code được viết theo C++17 standard
- Sử dụng smart pointers và RAII
- Tối ưu hóa cho performance
- Cross-platform compatibility

## Credits

- Dựa trên space-ping-pong Python version
- Sử dụng SDL3 library
- Phát triển cho mục đích học tập
