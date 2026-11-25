const crypto = require('crypto');

module.exports = {
    flowFile: 'flows.json',
    uiPort: process.env.PORT || 1880,
    // Mặc định chỉ lắng nghe trên máy local (127.0.0.1) để tránh phơi trang quản trị không mật khẩu ra mạng LAN.
    // Nếu cần mở qua LAN, đặt biến môi trường NODE_RED_HOST=0.0.0.0 và bật adminAuth bên dưới.
    uiHost: process.env.NODE_RED_HOST || "127.0.0.1",
    credentialSecret: process.env.NODE_RED_CREDENTIAL_SECRET || crypto.createHash('sha256').update(__dirname).digest('hex').slice(0, 32),
    contextStorage: {
        default: { module: "localfilesystem" },   // bộ đếm & trạng thái không mất khi khởi động lại
        memory:  { module: "memory" }             // dùng cho timer/handle (không serialize được)
    },
    // Khi triển khai thực tế, bỏ comment 2 mục dưới để khóa mật khẩu cho trang Editor và Dashboard:
    // adminAuth: {
    //     type: "credentials",
    //     users: [{ username: "admin", password: "$2b$08$...hash...", permissions: "*" }]
    // },
    // httpNodeAuth: { user: "nhom19", pass: "$2b$08$...hash..." },
    logging: {
        console: {
            level: "info",
            metrics: false,
            audit: false
        }
    },
    exportGlobalContextKeys: false
};
