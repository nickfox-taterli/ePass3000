#include "mainwindow.h"
#include "core/epass3000.h"
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QGroupBox>
#include <QLabel>
#include <QPushButton>
#include <QComboBox>
#include <QLineEdit>
#include <QMessageBox>

QWidget* MainWindow::createCryptoTab()
{
    auto w = new QWidget;
    auto layout = new QVBoxLayout(w);

    // PIN
    m_cryptoPinGroup = new QGroupBox(u8"PIN 验证");
    auto *pinLayout = new QHBoxLayout(m_cryptoPinGroup);
    pinLayout->addWidget(new QLabel(u8"PIN 码:"));
    auto pinEdit = new QLineEdit;
    pinEdit->setEchoMode(QLineEdit::Password);
    pinEdit->setPlaceholderText(u8"输入 PIN (4-16 位, 默认: 12345678)");
    pinEdit->setMaxLength(16);
    auto btnPIN = new QPushButton(u8"验证 PIN");
    btnPIN->setStyleSheet("padding: 6px 16px; font-weight: bold;");
    connect(btnPIN, &QPushButton::clicked, this, [this, pinEdit]() {
        if (pinEdit->text().isEmpty()) {
            QMessageBox::warning(this, u8"错误", u8"请输入 PIN 码");
            return;
        }
        bool ok = m_token->verifyPIN(pinEdit->text());
        if (ok) {
            m_pinVerified = true;
            updateButtonStates();
            QMessageBox::information(this, u8"成功", u8"PIN 验证通过!");
        }
    });
    pinLayout->addWidget(pinEdit, 1);
    pinLayout->addWidget(btnPIN);
    layout->addWidget(m_cryptoPinGroup);

    // Key generation
    m_cryptoGenGroup = new QGroupBox(u8"RSA 密钥对生成");
    auto *genLayout = new QHBoxLayout(m_cryptoGenGroup);
    genLayout->addWidget(new QLabel(u8"密钥 ID:"));
    m_keyIdCombo = new QComboBox;
    for (int i = 1; i <= 9; i++) m_keyIdCombo->addItem(QString::number(i), i);
    genLayout->addWidget(m_keyIdCombo);
    genLayout->addWidget(new QLabel(u8"位数:"));
    m_keyBitsCombo = new QComboBox;
    m_keyBitsCombo->addItem("512", 512);
    m_keyBitsCombo->addItem("1024", 1024);
    m_keyBitsCombo->addItem("2048", 2048);
    m_keyBitsCombo->setCurrentIndex(2);
    genLayout->addWidget(m_keyBitsCombo);
    auto btnGen = new QPushButton(u8"生成密钥");
    btnGen->setStyleSheet("padding: 6px 16px;");
    auto btnReadPub = new QPushButton(u8"读取公钥");
    connect(btnGen, &QPushButton::clicked, this, &MainWindow::onGenKeyPair);
    connect(btnReadPub, &QPushButton::clicked, this, &MainWindow::onReadPublicKey);
    genLayout->addWidget(btnGen);
    genLayout->addWidget(btnReadPub);
    genLayout->addStretch();
    layout->addWidget(m_cryptoGenGroup);

    m_pubkeyDisplay = new QTextEdit;
    m_pubkeyDisplay->setReadOnly(true);
    m_pubkeyDisplay->setMaximumHeight(80);
    m_pubkeyDisplay->setStyleSheet("font-family: Consolas, monospace; font-size: 11px;");
    layout->addWidget(m_pubkeyDisplay);

    // Sign
    m_cryptoSignGroup = new QGroupBox(u8"数字签名 (RSA)");
    auto *signLayout = new QHBoxLayout(m_cryptoSignGroup);
    signLayout->addWidget(new QLabel(u8"哈希值 (hex):"));
    m_signInputEdit = new QLineEdit;
    m_signInputEdit->setPlaceholderText(u8"例: SHA256 哈希值的十六进制字节");
    m_signInputEdit->setStyleSheet("font-family: Consolas, monospace;");
    auto btnSign = new QPushButton(u8"签名");
    btnSign->setStyleSheet("padding: 6px 16px;");
    connect(btnSign, &QPushButton::clicked, this, &MainWindow::onSign);
    signLayout->addWidget(m_signInputEdit, 1);
    signLayout->addWidget(btnSign);
    layout->addWidget(m_cryptoSignGroup);

    m_signOutputDisplay = new QTextEdit;
    m_signOutputDisplay->setReadOnly(true);
    m_signOutputDisplay->setMaximumHeight(60);
    m_signOutputDisplay->setStyleSheet("font-family: Consolas, monospace; font-size: 11px;");
    layout->addWidget(m_signOutputDisplay);

    // Decipher
    m_cryptoDecGroup = new QGroupBox(u8"RSA 解密");
    auto *decLayout = new QHBoxLayout(m_cryptoDecGroup);
    decLayout->addWidget(new QLabel(u8"密文 (hex):"));
    m_decipherInputEdit = new QLineEdit;
    m_decipherInputEdit->setPlaceholderText(u8"RSA 加密后的十六进制数据");
    m_decipherInputEdit->setStyleSheet("font-family: Consolas, monospace;");
    auto btnDec = new QPushButton(u8"解密");
    btnDec->setStyleSheet("padding: 6px 16px;");
    connect(btnDec, &QPushButton::clicked, this, &MainWindow::onDecipher);
    decLayout->addWidget(m_decipherInputEdit, 1);
    decLayout->addWidget(btnDec);
    layout->addWidget(m_cryptoDecGroup);

    m_decipherOutputDisplay = new QTextEdit;
    m_decipherOutputDisplay->setReadOnly(true);
    m_decipherOutputDisplay->setMaximumHeight(60);
    m_decipherOutputDisplay->setStyleSheet("font-family: Consolas, monospace; font-size: 11px;");
    layout->addWidget(m_decipherOutputDisplay);

    // Help
    auto cryptoHelp = new QTextEdit;
    cryptoHelp->setReadOnly(true);
    cryptoHelp->setMaximumHeight(200);
    cryptoHelp->setStyleSheet("font-size: 12px; background: #fafafa;");
    cryptoHelp->setHtml(
        u8"<h3>操作说明</h3>"
        u8"<p><b>PIN 验证:</b> 必须先验证 PIN 才能执行签名、解密、读取公钥等操作。默认 PIN = 12345678。</p>"
        u8"<p><b>生成密钥:</b> 在令牌内部生成 RSA 密钥对。私钥永远不离开令牌，公钥可以读出。"
        u8"生成 RSA-2048 需要 30~90 秒，期间请勿拔出令牌。</p>"
        u8"<p><b>签名:</b> 用私钥对数据做 RSA 运算。此令牌使用 RSA_RAW 模式 — "
        u8"输入必须是 <b>256 字节</b> (对 RSA-2048) 已完成 PKCS#1 填充的数据块，返回 256 字节签名。"
        u8"如果您想签一个哈希值，需要先在软件端做 PKCS#1 v1.5 填充到 256 字节。</p>"
        u8"<p><b>解密:</b> 用私钥解密 256 字节密文，返回 256 字节明文 (RSA 原始运算)。</p>"
        u8"<hr>"
        u8"<h3>什么是 RSA 签名?</h3>"
        u8"<p>签名就是证明「这条消息确实是由持有私钥的人生成的」。任何人可以用公钥验证签名。"
        u8"私钥保存在令牌内部，无法导出，所以即使电脑被入侵也无法盗取私钥。</p>"
    );
    layout->addWidget(cryptoHelp);

    return w;
}

void MainWindow::onGenKeyPair()
{
    if (!m_token->isOpen()) return;

    int keyId = m_keyIdCombo->currentData().toInt();
    int keyBits = m_keyBitsCombo->currentData().toInt();

    appendLog(QString(u8"正在生成 RSA-%1 密钥对 (ID=%2)...").arg(keyBits).arg(keyId));

    QByteArray resp = m_token->generateRSAKeyPair(keyId, keyBits);
    if (resp.size() >= 2) {
        quint8 sw1 = (quint8)resp[resp.size()-2];
        quint8 sw2 = (quint8)resp[resp.size()-1];
        if (sw1 == 0x90 && sw2 == 0x00) {
            QByteArray pubKeyData = resp.left(resp.size()-2);
            m_pubkeyDisplay->setText(hexDump(pubKeyData));
            appendLog(QString(u8"密钥已生成! 公钥数据: %1 字节").arg(pubKeyData.size()));
            QMessageBox::information(this, u8"成功",
                QString(u8"RSA-%1 密钥对已生成 (密钥 ID: %2)").arg(keyBits).arg(keyId));
        } else {
            appendLog(QString(u8"密钥生成失败: SW=%1%2")
                          .arg(sw1, 2, 16, QChar('0')).arg(sw2, 2, 16, QChar('0')));
        }
    }
}

void MainWindow::onReadPublicKey()
{
    if (!m_token->isOpen()) return;
    int keyId = m_keyIdCombo->currentData().toInt();

    QByteArray resp = m_token->readPublicKey(keyId);
    if (resp.size() >= 2) {
        QByteArray pubKeyData = resp.left(resp.size()-2);
        m_pubkeyDisplay->setText(hexDump(pubKeyData));
        appendLog(QString(u8"公钥 (ID=%1): %2").arg(keyId).arg(QString(pubKeyData.toHex())));
    }
}

void MainWindow::onSign()
{
    if (!m_token->isOpen()) return;
    QByteArray hashData = QByteArray::fromHex(m_signInputEdit->text().toUtf8());
    if (hashData.isEmpty()) {
        QMessageBox::warning(this, u8"错误", u8"无效的哈希值十六进制数据");
        return;
    }
    int keyId = m_keyIdCombo->currentData().toInt();
    QByteArray sig = m_token->signData(keyId, hashData);
    m_signOutputDisplay->setText(hexDump(sig));
    appendLog(QString(u8"签名结果 (密钥 %1): %2").arg(keyId).arg(QString(sig.toHex())));
}

void MainWindow::onDecipher()
{
    if (!m_token->isOpen()) return;
    QByteArray cipherText = QByteArray::fromHex(m_decipherInputEdit->text().toUtf8());
    if (cipherText.isEmpty()) {
        QMessageBox::warning(this, u8"错误", u8"无效的密文十六进制数据");
        return;
    }
    int keyId = m_keyIdCombo->currentData().toInt();
    QByteArray plain = m_token->decipher(keyId, cipherText);
    m_decipherOutputDisplay->setText(hexDump(plain));
    appendLog(QString(u8"解密结果 (密钥 %1): %2").arg(keyId).arg(QString(plain.toHex())));
}
