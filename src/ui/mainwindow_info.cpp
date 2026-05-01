#include "mainwindow.h"
#include "core/epass3000.h"
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QGroupBox>
#include <QLabel>
#include <QPushButton>

QWidget* MainWindow::createInfoTab()
{
    auto w = new QWidget;
    auto layout = new QVBoxLayout(w);

    auto atrGroup = new QGroupBox(u8"ATR 复位应答");
    auto *atrLayout = new QHBoxLayout(atrGroup);
    m_atrDisplay = new QTextEdit;
    m_atrDisplay->setReadOnly(true);
    m_atrDisplay->setMaximumHeight(60);
    m_atrDisplay->setStyleSheet("font-family: Consolas, monospace;");
    auto btnATR = new QPushButton(u8"获取 ATR");
    btnATR->setStyleSheet("padding: 8px;");
    connect(btnATR, &QPushButton::clicked, this, &MainWindow::onGetATR);
    atrLayout->addWidget(m_atrDisplay, 1);
    atrLayout->addWidget(btnATR);
    layout->addWidget(atrGroup);

    auto serialGroup = new QGroupBox(u8"序列号");
    auto *serialLayout = new QHBoxLayout(serialGroup);
    m_serialDisplay = new QLineEdit;
    m_serialDisplay->setReadOnly(true);
    m_serialDisplay->setStyleSheet("font-family: Consolas, monospace; font-size: 14px;");
    auto btnSerial = new QPushButton(u8"获取序列号");
    btnSerial->setStyleSheet("padding: 8px;");
    connect(btnSerial, &QPushButton::clicked, this, &MainWindow::onGetSerial);
    serialLayout->addWidget(m_serialDisplay, 1);
    serialLayout->addWidget(btnSerial);
    layout->addWidget(serialGroup);

    auto randGroup = new QGroupBox(u8"随机数 (GET CHALLENGE, 8字节)");
    auto *randLayout = new QHBoxLayout(randGroup);
    m_challengeDisplay = new QLineEdit;
    m_challengeDisplay->setReadOnly(true);
    m_challengeDisplay->setStyleSheet("font-family: Consolas, monospace;");
    auto btnChallenge = new QPushButton(u8"获取随机数");
    btnChallenge->setStyleSheet("padding: 8px;");
    connect(btnChallenge, &QPushButton::clicked, this, &MainWindow::onGetChallenge);
    randLayout->addWidget(m_challengeDisplay, 1);
    randLayout->addWidget(btnChallenge);
    layout->addWidget(randGroup);

    auto guideGroup = new QGroupBox(u8"使用说明");
    auto *guideLayout = new QVBoxLayout(guideGroup);
    auto guide = new QTextEdit;
    guide->setReadOnly(true);
    guide->setStyleSheet("font-size: 12px; background: #fafafa;");
    guide->setHtml(
        u8"<h3>什么是 ATR?</h3>"
        u8"<p><b>ATR</b> (Answer To Reset, 复位应答) — 令牌上电后自动返回的一串字节，描述令牌的通信协议、支持的特性等信息。"
        u8"类似于设备插入 USB 后报告的设备描述符。点击「获取 ATR」可查看。</p>"
        u8"<h3>什么是序列号?</h3>"
        u8"<p>令牌出厂时写入的唯一编号，用于区分不同令牌。</p>"
        u8"<h3>什么是随机数 (GET CHALLENGE)?</h3>"
        u8"<p>令牌内部硬件随机数生成器产生的真随机数，用于安全通信中的挑战-应答协议和 MAC 计算的 IV。</p>"
        u8"<hr>"
        u8"<h3>核心概念</h3>"
        u8"<p><b>MF</b> (Master File, 3F00) — 根目录，类似电脑的 C:\\，所有文件都在 MF 下面。</p>"
        u8"<p><b>DF</b> (Dedicated File) — 子目录，类似文件夹。5015、5016 是 DF 的编号 (File ID)。</p>"
        u8"<p><b>EF</b> (Elementary File) — 存数据的文件，类似普通文件。0001~0005 是 EF 的编号。</p>"
        u8"<p><b>PIN</b> (Personal Identification Number) — 类似银行卡密码，验证后才能执行签名等操作。</p>"
        u8"<p><b>PUK</b> (PIN Unblocking Key) — PIN 锁死后的解锁码。</p>"
        u8"<hr>"
        u8"<h3>快速上手</h3>"
        u8"<ol>"
        u8"<li>点击「连接设备」</li>"
        u8"<li>「管理操作」→ 绿色「一键测试」(1~2 分钟)</li>"
        u8"<li>「文件系统」→ 点「回到 MF」→ 即可读写 EF 0001</li>"
        u8"</ol>"
    );
    guideLayout->addWidget(guide);
    layout->addWidget(guideGroup, 1);

    return w;
}

void MainWindow::onGetATR()
{
    if (!m_token->isOpen()) return;
    QByteArray atr = m_token->getATR();
    m_atrDisplay->setText(hexDump(atr));
    appendLog(QString(u8"ATR (%1 字节): %2").arg(atr.size()).arg(QString(atr.toHex())));
}

void MainWindow::onGetSerial()
{
    if (!m_token->isOpen()) return;
    QByteArray serial = m_token->getSerial();
    QString serialHex = QString(serial.toHex()).toUpper();
    m_serialDisplay->setText(serialHex);
    appendLog(QString(u8"序列号: %1").arg(serialHex));
}

void MainWindow::onGetChallenge()
{
    if (!m_token->isOpen()) return;
    QByteArray challenge = m_token->getChallenge(8);
    m_challengeDisplay->setText(QString(challenge.toHex()));
    appendLog(QString(u8"随机数 (8 字节): %1").arg(QString(challenge.toHex())));
}
