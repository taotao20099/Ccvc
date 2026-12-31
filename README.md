# Câu Cá Vạn Cân - GBA Homebrew

Phiên bản GBA gần giống bản cập nhật đầu của game gốc (khoảng 75%), có thêm hệ thống **Skill câu**.

## Tính năng chính

- Thả cần → chờ cá cắn (tỉ lệ phụ thuộc mồi + skill)
- Thanh lực (kéo quá mạnh / quá yếu = đứt dây)
- 6 loại cá từ thường đến Thủy Quái (vạn cân)
- 3 vùng nước: Nông → Trung → Sâu
- Nâng cấp: Cần câu, Dây câu, Mồi câu
- 4 Skill câu:
  1. **Thập Bát Điếu** – tăng tỉ lệ cá hiếm
  2. **Cửu Điếu Độc Cô** – giảm độ khó thanh lực
  3. **Thái Cực Câu** – tăng lực kéo
  4. **May Mắn Ông Trời** – tăng tỉ lệ cá boss
- Bán cá lấy vàng
- Giao diện text + thanh lực đơn giản (Mode 3)

## Điều khiển

| Nút       | Chức năng                          |
|-----------|------------------------------------|
| START     | Bắt đầu / Quay lại menu            |
| A         | Đi câu / Kéo cá / Xác nhận         |
| B         | Nâng cấp / Hủy câu                 |
| L         | Mở menu Skill                      |
| R         | Bán cá / Mở vùng sâu               |
| SELECT    | Đổi vùng nước (cần Dây Lv3+)       |

## Cách biên dịch ra file .gba

### Cách dễ nhất: Dùng GitHub Actions (không cần cài gì trên máy)

1. Tạo tài khoản GitHub (nếu chưa có).
2. Tạo repository mới (ví dụ tên `cau-ca-van-can-gba`).
3. Upload toàn bộ thư mục project này lên repo (kéo thả hoặc dùng GitHub Desktop / git).
4. Đảm bảo file `.github/workflows/build-gba.yml` đã có trong repo.
5. Vào tab **Actions** → chọn workflow **Build Câu Cá Vạn Cân GBA** → bấm **Run workflow**.
6. Đợi khoảng 1-2 phút, khi chạy xong bấm vào job → phần **Artifacts** → tải file `cau-ca-van-can-rom.zip` về.
7. Giải nén sẽ có file `.gba` sẵn để chơi.

Bạn cũng có thể bật tự động build mỗi lần push code lên nhánh main.

### Trên máy tính (nếu muốn tự build)

1. Cài **devkitPro**:
   - https://devkitpro.org/wiki/Getting_Started
   - Sau khi cài chạy: `sudo dkp-pacman -S gba-dev`

2. Vào thư mục project và chạy:
   ```bash
   make
   ```

3. File `cau_ca_van_can.gba` sẽ được tạo ra.

### Trên điện thoại

Không thể biên dịch trực tiếp ổn định trên Android.  
Cách tốt nhất: đẩy code lên GitHub → dùng Actions để build → tải file `.gba` về điện thoại chơi bằng My Boy!, Pizza Boy, John GBA...

## Cấu trúc thư mục

```
cau_ca_van_can_gba/
├── .github/
│   └── workflows/
│       └── build-gba.yml   ← Tự động build trên GitHub
├── Makefile
├── README.md
└── source/
    └── main.c              ← toàn bộ code game
```

## Ghi chú

- Đây là homebrew thuần, không phải ROM thương mại.
- Đồ họa cực đơn giản vì GBA hạn chế và để dễ biên dịch.
- Có thể mở rộng thêm sprite, âm thanh, map lớn hơn nếu bạn muốn.

Chúc bạn câu được nhiều Thủy Quái vạn cân!
