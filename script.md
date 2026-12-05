HDSD Nhanh trên Wokwi:
 + Lúc mới khởi động: cả 4 cảm biến siêu âm HC-SR04 mặc định ở 150cm -> cả 3 ô đều TRỐNG (3/3), đèn LED tắt, Barie đóng (0°).
 + Kéo cảm biến siêu âm tại ô bất kỳ (us_slot1 / us_slot2 / us_slot3) xuống < 100cm -> Ô đó CÓ XE (Đèn LED đỏ sáng, LCD cập nhật ký tự X, Dashboard cập nhật tức thời).
 + Kéo cảm biến siêu âm tại ô đang có xe lên > 110cm -> Ô đó TRỐNG (Đèn LED đỏ tắt, Barie tự mở cho xe ra, phát sự kiện EXIT, Dashboard cập nhật).
 + Cảm biến siêu âm tại cổng vào (ultrasonic): kéo < 100cm để mô phỏng xe tiến vào cổng (Barie mở 90° và giữ mở chống kẹp xe cho tới khi kéo > 110cm; nếu xe chạy tiếp vào 1 ô trống thì khớp lượt vào, không đếm trùng ENTRY).
