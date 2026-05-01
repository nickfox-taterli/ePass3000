# ePass3000 密钥管理工具

基于 Qt6 的 Feitian ePass3000 USB 令牌管理工具,提供图形化界面完成令牌初始化,密钥管理,文件读写和数字签名等操作.

## 功能

| 功能 | 说明 |
|------|------|
| 令牌信息 | 获取 ATR,序列号,随机数 |
| 文件系统 | MF/DF 目录选择,EF 文件创建/读取/写入 |
| 密码操作 | PIN 验证,RSA 密钥对生成,数字签名,RSA 解密 |
| 管理操作 | 擦除卡片,创建 MF/DF/EF,预安装 PIN/PUK/密钥,一键初始化,一键测试 |
| 原始 APDU | 直接发送自定义 APDU 命令 (调试用) |

## 截图

### 令牌信息
![令牌信息](image/令牌信息.png)

### 文件系统
![文件系统](image/文件系统.png)

### 密码操作
![密码操作](image/密码操作.png)

### 管理操作
![管理操作](image/管理操作.png)

### APDU 调试
![APDU调试](image/APDU调试.png)

## 编译

依赖: MSYS2 MinGW64 环境

```bash
pacman -S mingw-w64-x86_64-cmake mingw-w64-x86_64-qt6-base mingw-w64-x86_64-libusb pkg-config
```

```bash
cmake -B build -G Ninja
cmake --build build
```

编译产物在 `build/dist/` 目录,包含 exe 和所需 DLL,可直接运行.

## 驱动安装

设备使用 WinUSB 驱动.如果连接失败,请使用 [Zadig](https://zadig.akeo.ie/) 为设备 (VID: 096E, PID: 0401) 安装 WinUSB 驱动.

## 项目结构

```
src/
├── main.cpp
├── core/
│   ├── epass3000.h
│   ├── epass3000.cpp          # USB 传输,基本 APDU
│   ├── epass3000_crypto.cpp   # PIN,RSA 密钥生成/签名/解密
│   └── epass3000_mac.cpp      # MAC 计算,DES/3DES,密钥常量
└── ui/
    ├── mainwindow.h
    ├── mainwindow.cpp          # 主窗口,状态管理
    ├── mainwindow_info.cpp     # 令牌信息选项卡
    ├── mainwindow_filesys.cpp  # 文件系统选项卡
    ├── mainwindow_crypto.cpp   # 密码操作选项卡
    └── mainwindow_admin.cpp    # 管理操作 + 原始 APDU + 测试
```

## 一键测试流程

一键测试按顺序执行以下步骤 (约 1~2 分钟):

1. 擦除卡片
2. 创建 MF (ikf_size=16000)
3. 创建 EF 0001 (256 字节)
4. 预安装维护密钥
5. 预安装 RSA 密钥槽 (IKF + PKF)
6. 预安装 PIN (默认 12345678) + PUK
7. 验证 PIN
8. 生成 RSA-2048 密钥对
9. 签名测试 (256 字节 RSA_RAW)
10. 文件写入 + 读回验证