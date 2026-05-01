#include "mainwindow.h"
#include "core/epass3000.h"
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QGroupBox>
#include <QSplitter>
#include <QMessageBox>
#include <QScrollBar>
#include <QTime>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
    m_token = new EPass3000(this);
    connect(m_token, &EPass3000::logMessage, this, &MainWindow::onLog);
    connect(this, &MainWindow::asyncLog, this, &MainWindow::appendLog, Qt::QueuedConnection);
    setupUI();
    setWindowTitle(u8"ePass3000 密钥管理工具");
    resize(920, 720);
    updateButtonStates();
}

MainWindow::~MainWindow()
{
    if (m_token->isOpen()) m_token->close();
}

void MainWindow::setupUI()
{
    auto central = new QWidget;
    auto mainLayout = new QVBoxLayout(central);

    auto topBar = new QHBoxLayout;
    m_statusLabel = new QLabel(u8"未连接");
    m_statusLabel->setStyleSheet("font-weight: bold; color: red; padding: 4px;");
    auto btnConnect = new QPushButton(u8"连接设备");
    auto btnDisconnect = new QPushButton(u8"断开连接");
    btnConnect->setStyleSheet("background-color: #4CAF50; color: white; padding: 6px 16px; font-weight: bold;");
    btnDisconnect->setStyleSheet("background-color: #f44336; color: white; padding: 6px 16px; font-weight: bold;");
    topBar->addWidget(m_statusLabel);
    topBar->addStretch();
    topBar->addWidget(btnConnect);
    topBar->addWidget(btnDisconnect);
    connect(btnConnect, &QPushButton::clicked, this, &MainWindow::onConnect);
    connect(btnDisconnect, &QPushButton::clicked, this, &MainWindow::onDisconnect);

    mainLayout->addLayout(topBar);

    auto splitter = new QSplitter(Qt::Vertical);

    auto tabs = new QTabWidget;
    tabs->addTab(createInfoTab(), u8"令牌信息");
    tabs->addTab(createFileSystemTab(), u8"文件系统");
    tabs->addTab(createCryptoTab(), u8"密码操作");
    tabs->addTab(createAdminTab(), u8"管理操作");
    tabs->addTab(createRawAPDUTab(), u8"原始APDU (调试)");

    m_logView = new QTextEdit;
    m_logView->setReadOnly(true);
    m_logView->setMaximumHeight(180);
    m_logView->setStyleSheet("background-color: #1e1e1e; color: #d4d4d4; font-family: Consolas, monospace; font-size: 12px;");

    splitter->addWidget(tabs);
    splitter->addWidget(m_logView);
    splitter->setStretchFactor(0, 3);
    splitter->setStretchFactor(1, 1);

    mainLayout->addWidget(splitter);
    setCentralWidget(central);
}

void MainWindow::onConnect()
{
    if (m_token->open()) {
        m_connected = true;
        onGetATR();
        QByteArray serial = m_token->getSerial();
        QString sn = QString(serial.toHex()).toUpper();
        m_statusLabel->setText(QString(u8"已连接 - ePass3000 SN: %1").arg(sn));
        m_statusLabel->setStyleSheet("font-weight: bold; color: green; padding: 4px;");
        setWindowTitle(QString(u8"ePass3000 密钥管理工具 - SN: %1").arg(sn));
        m_serialDisplay->setText(sn);
        appendLog(QString(u8"序列号: %1").arg(sn));
    } else {
        m_connected = false;
        m_statusLabel->setText(u8"连接失败");
        m_statusLabel->setStyleSheet("font-weight: bold; color: red; padding: 4px;");
        QMessageBox::warning(this, u8"连接失败",
            u8"未找到 ePass3000 设备。\n\n"
            u8"可能原因:\n"
            u8"1. 设备未插入 USB 接口\n"
            u8"2. USB 驱动未正确安装\n\n"
            u8"建议: 下载 Zadig (https://zadig.akeo.ie) 安装 WinUSB 驱动");
    }
    updateButtonStates();
}

void MainWindow::onDisconnect()
{
    m_token->close();
    m_connected = false;
    m_mfSelected = false;
    m_pinVerified = false;
    m_statusLabel->setText(u8"未连接");
    m_statusLabel->setStyleSheet("font-weight: bold; color: red; padding: 4px;");
    setWindowTitle(u8"ePass3000 密钥管理工具");
    updateButtonStates();
}

void MainWindow::onLog(const QString &msg)
{
    appendLog(msg);
}

void MainWindow::appendLog(const QString &msg)
{
    m_logView->append(QString("[%1] %2").arg(QTime::currentTime().toString("HH:mm:ss"), msg));
    m_logView->verticalScrollBar()->setValue(m_logView->verticalScrollBar()->maximum());
}

QString MainWindow::hexDump(const QByteArray &data)
{
    if (data.isEmpty()) return u8"(空)";
    QString result;
    for (int i = 0; i < data.size(); i += 16) {
        result += QString("%1  ").arg(i, 4, 16, QChar('0')).toUpper();
        QString hex, ascii;
        for (int j = 0; j < 16; j++) {
            if (i + j < data.size()) {
                hex += QString("%1 ").arg((quint8)data[i+j], 2, 16, QChar('0')).toUpper();
                char c = data[i+j];
                ascii += (c >= 0x20 && c < 0x7F) ? QChar(c) : '.';
            } else {
                hex += "   ";
            }
        }
        result += hex + " " + ascii + "\n";
    }
    return result.trimmed();
}

void MainWindow::updateButtonStates()
{
    if (m_fsSelectGroup) m_fsSelectGroup->setEnabled(m_connected);
    if (m_dfCombo) m_dfCombo->setEnabled(m_connected && m_mfSelected);
    if (m_btnSelectDF) m_btnSelectDF->setEnabled(m_connected && m_mfSelected);
    if (m_fsReadGroup) m_fsReadGroup->setEnabled(m_connected && m_mfSelected);
    if (m_fsWriteGroup) m_fsWriteGroup->setEnabled(m_connected && m_mfSelected);
    if (m_fsCreateGroup) m_fsCreateGroup->setEnabled(m_connected);
    if (m_cryptoPinGroup) m_cryptoPinGroup->setEnabled(m_connected);
    if (m_cryptoGenGroup) m_cryptoGenGroup->setEnabled(m_connected && m_pinVerified);
    if (m_cryptoSignGroup) m_cryptoSignGroup->setEnabled(m_connected && m_pinVerified);
    if (m_cryptoDecGroup) m_cryptoDecGroup->setEnabled(m_connected && m_pinVerified);
}
