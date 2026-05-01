#include "mainwindow.h"
#include "core/epass3000.h"
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QLabel>
#include <QPushButton>
#include <QComboBox>
#include <QSpinBox>
#include <QMessageBox>
#include <QtConcurrent/QtConcurrent>
#include <QTime>

QWidget* MainWindow::createAdminTab()
{
    auto w = new QWidget;
    auto layout = new QVBoxLayout(w);

    auto warnLabel = new QLabel(u8"警告: 管理操作可能擦除数据或锁定令牌，请谨慎操作!");
    warnLabel->setStyleSheet("color: red; font-weight: bold; padding: 8px; background: #FFF3E0; border-radius: 4px;");
    layout->addWidget(warnLabel);

    // Erase
    auto eraseGroup = new QGroupBox(u8"擦除卡片");
    auto *eraseLayout = new QHBoxLayout(eraseGroup);
    auto btnErase = new QPushButton(u8"擦除卡片 (不可恢复!)");
    btnErase->setStyleSheet("background-color: #d32f2f; color: white; padding: 8px 16px; font-weight: bold;");
    connect(btnErase, &QPushButton::clicked, this, &MainWindow::onEraseCard);
    eraseLayout->addStretch();
    eraseLayout->addWidget(btnErase);
    eraseLayout->addStretch();
    layout->addWidget(eraseGroup);

    // Create MF
    auto mfGroup = new QGroupBox(u8"创建主文件 (MF)");
    auto *mfLayout = new QHBoxLayout(mfGroup);
    auto btnCreateMF = new QPushButton(u8"创建 MF");
    btnCreateMF->setStyleSheet("padding: 8px 16px;");
    connect(btnCreateMF, &QPushButton::clicked, this, &MainWindow::onCreateMF);
    mfLayout->addStretch();
    mfLayout->addWidget(btnCreateMF);
    mfLayout->addStretch();
    layout->addWidget(mfGroup);

    // Create DF
    auto dfGroup = new QGroupBox(u8"创建目录文件 (DF)");
    auto *dfLayout = new QHBoxLayout(dfGroup);
    dfLayout->addWidget(new QLabel(u8"DF ID:"));
    m_adminDfIdCombo = new QComboBox;
    m_adminDfIdCombo->addItem("5015", 0x5015);
    m_adminDfIdCombo->addItem("5016", 0x5016);
    m_adminDfIdCombo->setEditable(true);
    auto btnCreateDF = new QPushButton(u8"创建 DF");
    btnCreateDF->setStyleSheet("padding: 8px 16px;");
    connect(btnCreateDF, &QPushButton::clicked, this, &MainWindow::onCreateDF);
    dfLayout->addWidget(m_adminDfIdCombo);
    dfLayout->addWidget(btnCreateDF);
    dfLayout->addStretch();
    layout->addWidget(dfGroup);

    // Create EF
    auto efGroup = new QGroupBox(u8"创建基本文件 (EF)");
    auto *efLayout = new QGridLayout(efGroup);
    efLayout->addWidget(new QLabel(u8"文件 ID:"), 0, 0);
    m_adminEfIdSpin = new QSpinBox;
    m_adminEfIdSpin->setRange(0x0001, 0xFFFE);
    m_adminEfIdSpin->setValue(0x0001);
    m_adminEfIdSpin->setDisplayIntegerBase(16);
    efLayout->addWidget(m_adminEfIdSpin, 0, 1);
    efLayout->addWidget(new QLabel(u8"大小:"), 0, 2);
    m_adminEfSizeSpin = new QSpinBox;
    m_adminEfSizeSpin->setRange(1, 65535);
    m_adminEfSizeSpin->setValue(256);
    efLayout->addWidget(m_adminEfSizeSpin, 0, 3);
    auto btnCreateEF = new QPushButton(u8"创建 EF");
    btnCreateEF->setStyleSheet("padding: 8px 16px;");
    connect(btnCreateEF, &QPushButton::clicked, this, &MainWindow::onCreateEF);
    efLayout->addWidget(btnCreateEF, 0, 4);
    layout->addWidget(efGroup);

    // Preinstall section
    auto preGroup = new QGroupBox(u8"预安装密钥/PIN 结构");
    auto *preLayout = new QVBoxLayout(preGroup);

    auto *preRow1 = new QHBoxLayout;
    auto btnPrePIN = new QPushButton(u8"预安装 PIN (默认: 12345678)");
    btnPrePIN->setStyleSheet("padding: 8px 16px;");
    connect(btnPrePIN, &QPushButton::clicked, this, &MainWindow::onPreinstallPIN);
    auto btnPreRSA = new QPushButton(u8"预安装 RSA 密钥槽 (1-9)");
    btnPreRSA->setStyleSheet("padding: 8px 16px;");
    connect(btnPreRSA, &QPushButton::clicked, this, &MainWindow::onPreinstallRSAKey);
    auto btnPreMaintain = new QPushButton(u8"预安装维护密钥");
    btnPreMaintain->setStyleSheet("padding: 8px 16px;");
    connect(btnPreMaintain, &QPushButton::clicked, this, &MainWindow::onPreinstallKeyMaintain);
    preRow1->addWidget(btnPrePIN);
    preRow1->addWidget(btnPreRSA);
    preRow1->addWidget(btnPreMaintain);
    preLayout->addLayout(preRow1);

    layout->addWidget(preGroup);

    // Full init
    auto fullGroup = new QGroupBox(u8"一键初始化");
    auto *fullLayout = new QHBoxLayout(fullGroup);
    fullLayout->addWidget(new QLabel(u8"擦除 + 创建MF + 安装PIN/PUK/维护密钥/RSA槽 + 创建DF"));
    auto btnFullInit = new QPushButton(u8"一键初始化卡片");
    btnFullInit->setStyleSheet("background-color: #1565C0; color: white; padding: 10px 24px; font-weight: bold; font-size: 13px;");
    connect(btnFullInit, &QPushButton::clicked, this, &MainWindow::onFullInit);
    fullLayout->addWidget(btnFullInit);
    layout->addWidget(fullGroup);

    // Full test
    auto testGroup = new QGroupBox(u8"一键测试");
    auto *testLayout = new QHBoxLayout(testGroup);
    testLayout->addWidget(new QLabel(u8"初始化 → 验证PIN → 生成RSA → 签名"));
    m_btnFullTest = new QPushButton(u8"一键测试");
    m_btnFullTest->setStyleSheet("background-color: #2E7D32; color: white; padding: 10px 24px; font-weight: bold; font-size: 13px;");
    connect(m_btnFullTest, &QPushButton::clicked, this, &MainWindow::onFullTest);
    testLayout->addWidget(m_btnFullTest);
    layout->addWidget(testGroup);

    m_testTimer = new QTimer(this);
    connect(m_testTimer, &QTimer::timeout, this, [this]() {
        int sec = m_testElapsed.elapsed() / 1000;
        m_btnFullTest->setText(QString(u8"测试中... %1秒").arg(sec));
    });

    layout->addStretch();
    return w;
}

QWidget* MainWindow::createRawAPDUTab()
{
    auto w = new QWidget;
    auto layout = new QVBoxLayout(w);

    auto desc = new QLabel(u8"发送原始 APDU 命令 (十六进制字节, 例: 00A40000023F00)");
    desc->setStyleSheet("color: #666; font-style: italic;");

    auto dbgLabel = new QLabel(u8"仅用于调试开发。如果你不知道 APDU 是什么，不需要使用此选项卡。");
    dbgLabel->setStyleSheet("color: #E65100; font-weight: bold; padding: 4px; background: #FFF3E0; border-radius: 3px;");
    layout->addWidget(desc);
    layout->addWidget(dbgLabel);

    auto *sendLayout = new QHBoxLayout;
    m_rawApduEdit = new QLineEdit;
    m_rawApduEdit->setPlaceholderText("00 A4 00 00 02 3F 00");
    m_rawApduEdit->setStyleSheet("font-family: Consolas, monospace; font-size: 14px;");
    auto *btnSend = new QPushButton(u8"发送 APDU");
    btnSend->setStyleSheet("padding: 8px 24px; font-weight: bold;");
    connect(btnSend, &QPushButton::clicked, this, &MainWindow::onSendRawAPDU);
    sendLayout->addWidget(m_rawApduEdit, 1);
    sendLayout->addWidget(btnSend);
    layout->addLayout(sendLayout);

    m_rawResponseDisplay = new QTextEdit;
    m_rawResponseDisplay->setReadOnly(true);
    m_rawResponseDisplay->setStyleSheet("font-family: Consolas, monospace; font-size: 12px;");
    layout->addWidget(m_rawResponseDisplay);

    return w;
}

// --- Admin slots ---

void MainWindow::onEraseCard()
{
    auto btn = QMessageBox::warning(this, u8"确认擦除",
        u8"此操作将擦除令牌上的所有数据!\n确定要继续吗?",
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (btn != QMessageBox::Yes) return;

    if (!m_token->isOpen()) return;

    m_token->selectFileByID(0x3F00);

    QByteArray data = QByteArray::fromHex("3F00");
    QByteArray resp = m_token->sendAPDUwithMAC(0x84, 0xEE, 0x00, 0x00, data, EPass3000::transCode3K());
    appendLog(QString(u8"擦除卡片: %1").arg(QString(resp.toHex())));
}

void MainWindow::onCreateMF()
{
    if (!m_token->isOpen()) return;
    QByteArray data;
    data.append((char)0x3F).append((char)0x00);
    data.append((char)0x04);
    data.append((char)0x11);
    data.append((char)0x03).append((char)0x00);
    data.append((char)0x10);
    data.append((char)0xC0);
    data.append((char)0x10);
    data.append(QByteArray(16, 0));
    for (int i = 1; i <= 16; i++) data.append((char)i);

    QByteArray resp = m_token->sendAPDUwithMAC(0x84, 0xE0, 0x00, 0x00, data, EPass3000::transCode3K());
    appendLog(QString(u8"创建 MF: %1").arg(QString(resp.toHex())));
}

void MainWindow::onCreateDF()
{
    if (!m_token->isOpen()) return;
    quint16 dfId = m_adminDfIdCombo->currentData().toUInt();

    QByteArray data;
    data.append((char)((dfId >> 8) & 0xFF));
    data.append((char)(dfId & 0xFF));
    data.append((char)0x30);
    data.append((char)0x01);
    data.append((char)0x3E).append((char)0x80);
    data.append((char)0x10);
    data.append((char)0xC0);
    data.append((char)0x10);
    data.append(QByteArray(16, 0));
    for (int i = 1; i <= 16; i++) data.append((char)i);

    QByteArray resp = m_token->sendAPDUwithMAC(0x84, 0xE0, 0x01, 0x00, data, EPass3000::initKey());
    appendLog(QString(u8"创建 DF %1: %2").arg(dfId, 4, 16, QChar('0')).arg(QString(resp.toHex())));
}

void MainWindow::onCreateEF()
{
    if (!m_token->isOpen()) return;
    quint16 fileId = m_adminEfIdSpin->value();
    int size = m_adminEfSizeSpin->value();

    QByteArray data;
    data.append((char)((fileId >> 8) & 0xFF));
    data.append((char)(fileId & 0xFF));
    data.append((char)((size >> 8) & 0xFF));
    data.append((char)(size & 0xFF));
    data.append((char)0x00).append((char)0x00);
    data.append((char)0x00);
    data.append((char)0x10);
    data.append((char)0x10);
    data.append((char)0x10).append((char)0x10);
    data.append((char)0x10).append((char)0x10);
    data.append((char)0x10).append((char)0x10);
    data.append((char)0x00).append((char)0x00);

    QByteArray resp = m_token->sendAPDUwithMAC(0x84, 0xE0, 0x02, 0x00, data, EPass3000::initKey());
    appendLog(QString(u8"创建 EF %1 (大小=%2): %3")
                  .arg(fileId, 4, 16, QChar('0')).arg(size).arg(QString(resp.toHex())));
}

void MainWindow::onSendRawAPDU()
{
    if (!m_token->isOpen()) return;
    QString hexStr = m_rawApduEdit->text().remove(' ').remove('\n');
    QByteArray apdu = QByteArray::fromHex(hexStr.toUtf8());
    if (apdu.isEmpty()) {
        QMessageBox::warning(this, u8"错误", u8"无效的 APDU 十六进制数据");
        return;
    }
    appendLog(QString(">>> APDU: %1").arg(QString(apdu.toHex(' '))));
    QByteArray resp = m_token->transmitAPDU(apdu);
    appendLog(QString("<<< RESP: %1").arg(QString(resp.toHex(' '))));

    if (resp.size() >= 2) {
        quint8 sw1 = (quint8)resp[resp.size()-2];
        quint8 sw2 = (quint8)resp[resp.size()-1];
        QByteArray data = resp.left(resp.size()-2);
        QString text;
        text += QString("SW1 SW2: %1 %2\n").arg(sw1, 2, 16, QChar('0')).arg(sw2, 2, 16, QChar('0'));
        if (sw1 == 0x90 && sw2 == 0x00) text += u8"状态: 成功\n";
        else if (sw1 == 0x63) text += QString(u8"状态: PIN 错误 (剩余 %1 次)\n").arg(sw2 & 0x0F);
        else if (sw1 == 0x69 && sw2 == 0x82) text += u8"状态: 安全状态不满足 (需要 PIN)\n";
        else if (sw1 == 0x69 && sw2 == 0x83) text += u8"状态: 已锁定\n";
        else if (sw1 == 0x6A && sw2 == 0x82) text += u8"状态: 文件未找到\n";
        else if (sw1 == 0x6D && sw2 == 0x00) text += u8"状态: 不支持的指令\n";
        else if (sw1 == 0x6E && sw2 == 0x00) text += u8"状态: 不支持的类\n";
        else text += QString(u8"状态: 未知 (0x%1)\n").arg((sw1 << 8) | sw2, 4, 16, QChar('0'));
        if (!data.isEmpty()) {
            text += QString(u8"数据 (%1 字节):\n").arg(data.size());
            text += hexDump(data);
        }
        m_rawResponseDisplay->setText(text);
    } else {
        m_rawResponseDisplay->setText(hexDump(resp));
    }
}

void MainWindow::onPreinstallPIN()
{
    if (!m_token->isOpen()) return;
    m_token->selectFileByID(0x3F00);

    QByteArray defaultPin = QByteArray("12345678").leftJustified(16, '\0', true);
    QByteArray pinData;
    pinData.append((char)0x00);
    pinData.append((char)0x10);
    pinData.append((char)0x0B);
    pinData.append((char)0x10);
    pinData.append((char)0x04);
    pinData.append((char)0x38);
    pinData.append((char)0x01);
    pinData.append((char)0xFF);
    pinData.append((char)0x00);
    pinData.append(defaultPin);
    QByteArray resp = m_token->sendAPDUwithMAC(0x84, 0xF0, 0x00, 0x01, pinData, EPass3000::initKey());
    appendLog(QString(u8"预安装 PIN: %1").arg(QString(resp.toHex())));
    if (resp.size() >= 2 && resp.right(2) == QByteArray::fromHex("9000"))
        appendLog(u8"  -> PIN 默认值: 12345678");

    QByteArray pukData;
    pukData.append((char)0x00);
    pukData.append((char)0x10);
    pukData.append((char)0x0B);
    pukData.append((char)0x10);
    pukData.append((char)0x08);
    pukData.append((char)0xC0);
    pukData.append((char)0x01);
    pukData.append((char)0xFF);
    pukData.append((char)0x00);
    pukData.append(QByteArray(16, 0));
    resp = m_token->sendAPDUwithMAC(0x84, 0xF0, 0x00, 0x02, pukData, EPass3000::initKey());
    appendLog(QString(u8"预安装 PUK: %1").arg(QString(resp.toHex())));
}

void MainWindow::onPreinstallRSAKey()
{
    if (!m_token->isOpen()) return;
    m_token->selectFileByID(0x3F00);

    QByteArray rsaE = QByteArray::fromHex("450401000100");

    for (int keyId = 1; keyId <= 9; keyId++) {
        QByteArray ikf;
        ikf.append((char)0x04);
        ikf.append((char)0x0A);
        ikf.append((char)0x22);
        ikf.append((char)0x34);
        ikf.append((char)0x04);
        ikf.append((char)0x34);
        ikf.append((char)0x40);
        ikf.append((char)0x00);
        ikf.append((char)0x00);
        ikf.append(rsaE);
        ikf.append((char)0xE9);
        ikf.append((char)0x82);
        ikf.append((char)0x04);
        ikf.append((char)0x00);
        QByteArray resp = m_token->sendAPDUwithMAC(0x84, 0xF0, 0x00, keyId, ikf, EPass3000::initKey());
        appendLog(QString(u8"预安装私钥槽 %1 IKF: %2").arg(keyId).arg(QString(resp.toHex())));
        if (resp.size() < 2 || resp.right(2) != QByteArray::fromHex("9000")) break;

        QByteArray pkf;
        pkf.append((char)0x01);
        pkf.append((char)0x0A);
        pkf.append((char)0x2A);
        pkf.append((char)0x10);
        pkf.append((char)0x04);
        pkf.append((char)0x10);
        pkf.append((char)0x40);
        pkf.append((char)0x00);
        pkf.append((char)0x00);
        pkf.append(rsaE);
        pkf.append((char)0x4E);
        pkf.append((char)0x82);
        pkf.append((char)0x01);
        pkf.append((char)0x00);
        resp = m_token->sendAPDUwithMAC(0x84, 0xF0, 0x00, keyId, pkf, EPass3000::initKey());
        appendLog(QString(u8"预安装公钥槽 %1 PKF: %2").arg(keyId).arg(QString(resp.toHex())));
        if (resp.size() < 2 || resp.right(2) != QByteArray::fromHex("9000")) break;
    }
}

void MainWindow::onPreinstallKeyMaintain()
{
    if (!m_token->isOpen()) return;
    m_token->selectFileByID(0x3F00);

    QByteArray data;
    data.append((char)0x00);
    data.append((char)0x10);
    data.append((char)0x03);
    data.append((char)0x04);
    data.append((char)0x04);
    data.append((char)0x38);
    data.append((char)0x01);
    data.append((char)0xFF);
    data.append((char)0x00);
    data.append(EPass3000::keyMaintain());
    QByteArray resp = m_token->sendAPDUwithMAC(0x84, 0xF0, 0x00, 0x00, data, EPass3000::initKey());
    appendLog(QString(u8"预安装维护密钥: %1").arg(QString(resp.toHex())));
}

void MainWindow::onFullTest()
{
    if (!m_token->isOpen()) {
        QMessageBox::warning(this, u8"错误", u8"请先连接设备");
        return;
    }
    if (m_testRunning) {
        QMessageBox::warning(this, u8"提示", u8"测试正在运行中...");
        return;
    }
    auto btn = QMessageBox::warning(this, u8"一键测试",
        u8"将执行完整测试:\n"
        u8"1. 擦除 + 创建MF + 创建EF\n"
        u8"2. 预安装 PIN/PUK/维护密钥/RSA密钥槽\n"
        u8"3. 验证 PIN → 生成 RSA → 签名\n"
        u8"4. 文件读写验证\n\n"
        u8"确定?",
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (btn != QMessageBox::Yes) return;

    m_testRunning = true;
    m_btnFullTest->setEnabled(false);
    m_testElapsed.start();
    m_testTimer->start(1000);

    QtConcurrent::run([this]() {
        emit asyncLog(u8"========== 一键测试开始 ==========");
        auto done = [this]() {
            m_testRunning = false;
            QMetaObject::invokeMethod(this, [this]() {
                m_testTimer->stop();
                m_btnFullTest->setEnabled(true);
                m_btnFullTest->setText(u8"一键测试");
            }, Qt::QueuedConnection);
        };
        auto fail = [this, done](const QString &msg) {
            emit asyncLog(u8"TEST FAIL: " + msg);
            done();
        };

        auto buildDfData = [](quint16 fileId, int ikfSize, quint8 fileCount, quint8 flag) -> QByteArray {
            QByteArray d;
            d.append((char)(fileId >> 8)).append((char)(fileId & 0xFF));
            d.append((char)fileCount);
            d.append((char)flag);
            d.append((char)((ikfSize >> 8) & 0xFF)).append((char)(ikfSize & 0xFF));
            d.append((char)0x10);
            d.append((char)0xC0);
            d.append((char)0x10);
            d.append(QByteArray(16, 0));
            for (int i = 1; i <= 16; i++) d.append((char)i);
            return d;
        };

        // T1: Erase
        emit asyncLog(u8"[T1] 擦除卡片...");
        m_token->selectFileByID(0x3F00);
        QByteArray resp = m_token->sendAPDUwithMAC(0x84, 0xEE, 0x00, 0x00,
            QByteArray::fromHex("3F00"), EPass3000::transCode3K());
        emit asyncLog(QString(u8"[T1] 擦除: %1").arg(QString(resp.toHex())));
        if (resp.size() < 2 || resp.right(2) != QByteArray::fromHex("9000")) {
            fail(u8"擦除失败"); return;
        }

        // T2: Create MF with large ikf_size=16000
        emit asyncLog(u8"[T2] 创建 MF (ikf_size=16000)...");
        QByteArray mfData = buildDfData(0x3F00, 16000, 0x04, 0x11);
        resp = m_token->sendAPDUwithMAC(0x84, 0xE0, 0x00, 0x00, mfData, EPass3000::transCode3K());
        emit asyncLog(QString(u8"[T2] MF: %1").arg(QString(resp.toHex())));
        if (resp.size() < 2 || resp.right(2) != QByteArray::fromHex("9000")) {
            fail(u8"创建MF失败"); return;
        }

        m_token->selectFileByID(0x3F00);

        // T3: Create EF 0001
        emit asyncLog(u8"[T3] 创建 EF 0001 (256字节)...");
        QByteArray efData;
        efData.append((char)0x00).append((char)0x01);
        efData.append((char)0x01).append((char)0x00);
        efData.append((char)0x00).append((char)0x00);
        efData.append((char)0x00);
        efData.append(QByteArray(10, 0x10));
        efData.append((char)0x00).append((char)0x00);
        resp = m_token->sendAPDUwithMAC(0x84, 0xE0, 0x02, 0x00, efData, EPass3000::initKey());
        emit asyncLog(QString(u8"[T3] EF: %1").arg(QString(resp.toHex())));
        if (resp.size() < 2 || resp.right(2) != QByteArray::fromHex("9000")) {
            fail(u8"创建EF失败"); return;
        }

        // T5: Preinstall maintain key
        emit asyncLog(u8"[T5] 预安装维护密钥...");
        QByteArray mkData;
        mkData.append((char)0x00).append((char)0x10).append((char)0x03);
        mkData.append((char)0x04).append((char)0x04).append((char)0x38);
        mkData.append((char)0x01).append((char)0xFF).append((char)0x00);
        mkData.append(EPass3000::keyMaintain());
        resp = m_token->sendAPDUwithMAC(0x84, 0xF0, 0x00, 0x00, mkData, EPass3000::initKey());
        emit asyncLog(QString(u8"[T5] 维护密钥: %1").arg(QString(resp.toHex())));
        if (resp.size() < 2 || resp.right(2) != QByteArray::fromHex("9000")) {
            fail(u8"维护密钥失败"); return;
        }

        // T6: Preinstall RSA key slot 1
        emit asyncLog(u8"[T6] 预安装 RSA 密钥槽 1...");
        QByteArray rsaE = QByteArray::fromHex("450401000100");
        QByteArray ikf;
        ikf.append((char)0x04).append((char)0x0A).append((char)0x22);
        ikf.append((char)0x34).append((char)0x04).append((char)0x34);
        ikf.append((char)0x40).append((char)0x00).append((char)0x00);
        ikf.append(rsaE);
        ikf.append((char)0xE9).append((char)0x82).append((char)0x04).append((char)0x00);
        resp = m_token->sendAPDUwithMAC(0x84, 0xF0, 0x00, 0x01, ikf, EPass3000::initKey());
        emit asyncLog(QString(u8"[T6] IKF: %1").arg(QString(resp.toHex())));
        if (resp.size() < 2 || resp.right(2) != QByteArray::fromHex("9000")) {
            fail(u8"IKF失败"); return;
        }

        QByteArray pkf;
        pkf.append((char)0x01).append((char)0x0A).append((char)0x2A);
        pkf.append((char)0x10).append((char)0x04).append((char)0x10);
        pkf.append((char)0x40).append((char)0x00).append((char)0x00);
        pkf.append(rsaE);
        pkf.append((char)0x4E).append((char)0x82).append((char)0x01).append((char)0x00);
        resp = m_token->sendAPDUwithMAC(0x84, 0xF0, 0x00, 0x01, pkf, EPass3000::initKey());
        emit asyncLog(QString(u8"[T6] PKF: %1").arg(QString(resp.toHex())));
        if (resp.size() < 2 || resp.right(2) != QByteArray::fromHex("9000")) {
            fail(u8"PKF失败"); return;
        }

        // T7: Preinstall PIN
        emit asyncLog(u8"[T7] 预安装 PIN...");
        QByteArray pinData;
        pinData.append((char)0x00).append((char)0x10).append((char)0x0B);
        pinData.append((char)0x10).append((char)0x04).append((char)0x38);
        pinData.append((char)0x01).append((char)0xFF).append((char)0x00);
        pinData.append(QByteArray("12345678").leftJustified(16, '\0', true));
        resp = m_token->sendAPDUwithMAC(0x84, 0xF0, 0x00, 0x01, pinData, EPass3000::initKey());
        emit asyncLog(QString(u8"[T7] PIN: %1").arg(QString(resp.toHex())));
        if (resp.size() < 2 || resp.right(2) != QByteArray::fromHex("9000")) {
            fail(u8"PIN预安装失败"); return;
        }

        // T8: Preinstall PUK
        QByteArray pukData;
        pukData.append((char)0x00).append((char)0x10).append((char)0x0B);
        pukData.append((char)0x10).append((char)0x08).append((char)0xC0);
        pukData.append((char)0x01).append((char)0xFF).append((char)0x00);
        pukData.append(QByteArray(16, 0));
        resp = m_token->sendAPDUwithMAC(0x84, 0xF0, 0x00, 0x02, pukData, EPass3000::initKey());
        emit asyncLog(QString(u8"[T8] PUK: %1").arg(QString(resp.toHex())));
        if (resp.size() < 2 || resp.right(2) != QByteArray::fromHex("9000")) {
            fail(u8"PUK预安装失败"); return;
        }

        // T9: Verify PIN
        emit asyncLog(u8"[T9] 验证 PIN...");
        bool pinOk = m_token->verifyPIN("12345678");
        emit asyncLog(QString(u8"[T9] PIN 验证: %1").arg(pinOk ? u8"成功" : u8"失败"));
        if (!pinOk) { fail(u8"PIN验证失败"); return; }

        // T10: Generate RSA-2048
        emit asyncLog(u8"[T10] 生成 RSA-2048 密钥对 (ID=1)...");
        QByteArray pubKey = m_token->generateRSAKeyPair(1, 2048);
        if (pubKey.size() >= 2) {
            quint8 sw1 = (quint8)pubKey[pubKey.size()-2];
            quint8 sw2 = (quint8)pubKey[pubKey.size()-1];
            emit asyncLog(QString(u8"[T10] 密钥生成: SW=%1%2 数据=%3 字节")
                          .arg(sw1, 2, 16, QChar('0')).arg(sw2, 2, 16, QChar('0'))
                          .arg(pubKey.size() - 2));
            if (sw1 != 0x90 || sw2 != 0x00) { fail(u8"密钥生成失败"); return; }
        } else {
            fail(u8"密钥生成无响应"); return;
        }

        // T11: Sign test
        emit asyncLog(u8"[T11] 签名测试...");
        QByteArray testBlock(256, 0xAB);
        QByteArray sig = m_token->signData(1, testBlock);
        if (sig.size() == 256) {
            emit asyncLog(QString(u8"[T11] 签名成功: 256 字节"));
            emit asyncLog(QString(u8"[T11] 签名数据: %1...").arg(QString(sig.left(32).toHex())));
        } else {
            emit asyncLog(QString(u8"[T11] 签名失败: 返回 %1 字节").arg(sig.size()));
        }

        // T12: File system tests
        emit asyncLog(u8"[T12] 文件系统测试...");

        // T12a: Write data to EF 0001
        emit asyncLog(u8"[T12a] 写入 EF 0001...");
        QByteArray testData = QByteArray::fromHex("0102030405060708090A0B0C0D0E0F10");
        m_token->selectFileByID(0x3F00);
        m_token->selectFileByID(0x0001);
        resp = m_token->updateBinary(0, testData);
        emit asyncLog(QString(u8"[T12a] 写入: %1").arg(QString(resp.toHex())));
        if (resp.size() < 2 || resp.right(2) != QByteArray::fromHex("9000")) {
            fail(u8"写入EF失败"); return;
        }

        // T12b: Read back and verify
        emit asyncLog(u8"[T12b] 读回 EF 0001...");
        resp = m_token->readBinary(0, testData.size());
        if (resp.size() >= 2) {
            QByteArray readData = resp.left(resp.size() - 2);
            quint8 sw1 = (quint8)resp[resp.size()-2];
            quint8 sw2 = (quint8)resp[resp.size()-1];
            emit asyncLog(QString(u8"[T12b] 读取: SW=%1%2 数据=%3")
                          .arg(sw1, 2, 16, QChar('0')).arg(sw2, 2, 16, QChar('0'))
                          .arg(QString(readData.toHex())));
            if (readData == testData) {
                emit asyncLog(u8"[T12b] 数据验证: 通过");
            } else {
                emit asyncLog(u8"[T12b] 数据验证: 不匹配!");
            }
        } else {
            fail(u8"读取EF失败"); return;
        }

        emit asyncLog(u8"========== 一键测试完成 ==========");
        done();
        QMetaObject::invokeMethod(this, [this]() {
            QMessageBox::information(this, u8"测试完成", u8"一键测试已完成，请查看日志");
        }, Qt::QueuedConnection);
    });
}

void MainWindow::onFullInit()
{
    auto btn = QMessageBox::warning(this, u8"确认一键初始化",
        u8"此操作将:\n"
        u8"1. 擦除卡片所有数据\n"
        u8"2. 创建主文件 (MF)\n"
        u8"3. 创建应用目录 (DF 5015)\n"
        u8"4. 创建内部密钥文件 (GPKF)\n"
        u8"5. 预安装 PIN/PUK/维护密钥\n"
        u8"6. 预安装 RSA 密钥槽 (1-9)\n\n"
        u8"确定要继续吗?",
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (btn != QMessageBox::Yes) return;
    if (!m_token->isOpen()) return;

    appendLog(u8"===== 开始一键初始化 =====");

    // 1. Erase
    m_token->selectFileByID(0x3F00);
    QByteArray resp = m_token->sendAPDUwithMAC(0x84, 0xEE, 0x00, 0x00,
        QByteArray::fromHex("3F00"), EPass3000::transCode3K());
    appendLog(QString(u8"[1/6] 擦除卡片: %1").arg(QString(resp.toHex())));
    if (resp.size() < 2 || resp.right(2) != QByteArray::fromHex("9000")) {
        appendLog(u8"初始化中止: 擦除失败"); return;
    }

    // 2. Create MF
    QByteArray mfData;
    mfData.append((char)0x3F).append((char)0x00);
    mfData.append((char)0x04).append((char)0x11);
    mfData.append((char)0x03).append((char)0x00);
    mfData.append((char)0x10).append((char)0xC0).append((char)0x10);
    mfData.append(QByteArray(16, 0));
    for (int i = 1; i <= 16; i++) mfData.append((char)i);
    resp = m_token->sendAPDUwithMAC(0x84, 0xE0, 0x00, 0x00, mfData, EPass3000::transCode3K());
    appendLog(QString(u8"[2/6] 创建 MF: %1").arg(QString(resp.toHex())));

    // 3. Create DF 5015
    m_token->selectFileByID(0x3F00);
    QByteArray dfData;
    dfData.append((char)0x50).append((char)0x15);
    dfData.append((char)0x30).append((char)0x01);
    dfData.append((char)0x3E).append((char)0x80);
    dfData.append((char)0x10).append((char)0xC0).append((char)0x10);
    dfData.append(QByteArray(16, 0));
    for (int i = 1; i <= 16; i++) dfData.append((char)i);
    resp = m_token->sendAPDUwithMAC(0x84, 0xE0, 0x01, 0x00, dfData, EPass3000::initKey());
    appendLog(QString(u8"[3/6] 创建 DF 5015: %1").arg(QString(resp.toHex())));

    // 4. Create GPKF
    m_token->selectFileByID(0x5015);
    QByteArray gpkfData;
    gpkfData.append((char)0xFF).append((char)0xFD);
    gpkfData.append((char)0x0A).append((char)0x00);
    gpkfData.append((char)0x15).append((char)0x80);
    gpkfData.append((char)0x00);
    gpkfData.append(QByteArray(10, 0x10));
    gpkfData.append((char)0x00).append((char)0x00);
    resp = m_token->sendAPDUwithMAC(0x84, 0xE0, 0x02, 0x00, gpkfData, EPass3000::initKey());
    appendLog(QString(u8"[4/6] 创建 GPKF: %1").arg(QString(resp.toHex())));

    // 5. Preinstall PIN/PUK + maintain key
    onPreinstallPIN();
    onPreinstallKeyMaintain();
    appendLog(u8"[5/6] 预安装 PIN/PUK/维护密钥完成");

    // 6. Preinstall RSA key slots
    onPreinstallRSAKey();
    appendLog(u8"[6/6] 预安装 RSA 密钥槽完成");

    appendLog(u8"===== 一键初始化完成 =====");
    QMessageBox::information(this, u8"完成",
        u8"卡片初始化完成!\n\n默认 PIN: 12345678\n已创建 DF 5015\n已安装 RSA 密钥槽 1-9");
}
