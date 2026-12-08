-- ============================================================================
-- SQLITE BACKUP SCHEMA — TRẠM BARIE THÔNG MINH NHÓM 23 (ĐẶNG NHẬT MINH)
-- Dùng làm cơ sở dữ liệu dự phòng cục bộ khi Supabase gặp sự cố / mất mạng
-- ============================================================================

-- 1. Bảng users (đồng bộ cấu trúc với public.users trên Supabase)
CREATE TABLE IF NOT EXISTS users (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    username TEXT UNIQUE NOT NULL,
    password TEXT NOT NULL,
    role TEXT DEFAULT 'operator',
    email TEXT,
    created_at TEXT DEFAULT (datetime('now', 'localtime'))
);

-- Chỉ mục duy nhất không phân biệt hoa/thường cho các email khác NULL
CREATE UNIQUE INDEX IF NOT EXISTS idx_users_email_unique
    ON users (LOWER(email))
    WHERE email IS NOT NULL;

-- 2. Bảng sensor_logs (dự phòng lưu lịch sử cục bộ khi ThingSpeak gặp sự cố)
CREATE TABLE IF NOT EXISTS sensor_logs (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    event TEXT NOT NULL,
    lux REAL DEFAULT 0,
    busy INTEGER DEFAULT 0,
    created_at TEXT DEFAULT (datetime('now', 'localtime'))
);

-- 3. Tài khoản mẫu để test đăng nhập ngay lập tức
INSERT OR IGNORE INTO users (username, password, role, email)
VALUES ('admin', '123456', 'admin', 'dangminh15052006@gmail.com');

UPDATE users
SET email = 'dangminh15052006@gmail.com'
WHERE username = 'admin';

INSERT OR IGNORE INTO users (username, password, role)
VALUES ('baove', '123456', 'operator');
