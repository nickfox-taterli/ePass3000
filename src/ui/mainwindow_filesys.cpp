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
#include <QLineEdit>

QWidget* MainWindow::createFileSystemTab()
{
    auto w = new QWidget;
    auto layout = new QVBoxLayout(w);

    // Select directory
    m_fsSelectGroup = new QGroupBox(u8"选择目录");
    auto *selectLayout = new QHBoxLayout(m_fsSelectGroup);
    auto btnMF = new QPushButton(u8"回到 MF (根目录)");
    btnMF->setStyleSheet("padding: 6px 16px; font-weight: bold;");
    connect(btnMF, &QPushButton::clicked, this, &MainWindow::onSelectMF);
    selectLayout->addWidget(new QLabel(u8"DF ID:"));
    m_dfCombo = new QComboBox;
    m_dfCombo->addItem("5015", 0x5015);
    m_dfCombo->addItem("5016", 0x5016);
    m_dfCombo->setEditable(true);
    auto btnDF = new QPushButton(u8"进入 DF");
    m_btnSelectDF = btnDF;
    connect(btnDF, &QPushButton::clicked, this, &MainWindow::onSelectDF);
    selectLayout->addWidget(btnMF);
    selectLayout->addWidget(m_dfCombo, 1);
    selectLayout->addWidget(btnDF);
    layout->addWidget(m_fsSelectGroup);

    // Read binary
    m_fsReadGroup = new QGroupBox(u8"读取文件");
    auto *readLayout = new QGridLayout(m_fsReadGroup);
    readLayout->addWidget(new QLabel(u8"文件 ID:"), 0, 0);
    m_efReadCombo = new QComboBox;
    m_efReadCombo->addItem("0001", 0x0001);
    m_efReadCombo->addItem("0002", 0x0002);
    m_efReadCombo->addItem("0003", 0x0003);
    m_efReadCombo->addItem("0004", 0x0004);
    m_efReadCombo->addItem("0005", 0x0005);
    m_efReadCombo->setEditable(true);
    readLayout->addWidget(m_efReadCombo, 0, 1);
    readLayout->addWidget(new QLabel(u8"偏移:"), 0, 2);
    m_fileOffsetEdit = new QLineEdit("0");
    readLayout->addWidget(m_fileOffsetEdit, 0, 3);
    readLayout->addWidget(new QLabel(u8"长度:"), 0, 4);
    m_fileLenSpin = new QSpinBox;
    m_fileLenSpin->setRange(1, 224);
    m_fileLenSpin->setValue(224);
    readLayout->addWidget(m_fileLenSpin, 0, 5);
    auto btnRead = new QPushButton(u8"读取");
    btnRead->setStyleSheet("padding: 6px 16px;");
    connect(btnRead, &QPushButton::clicked, this, &MainWindow::onReadBinary);
    readLayout->addWidget(btnRead, 0, 6);

    m_fileContent = new QTextEdit;
    m_fileContent->setReadOnly(true);
    m_fileContent->setStyleSheet("font-family: Consolas, monospace; font-size: 12px;");
    m_fileContent->setMaximumHeight(120);
    readLayout->addWidget(m_fileContent, 1, 0, 1, 7);
    layout->addWidget(m_fsReadGroup);

    // Write binary
    m_fsWriteGroup = new QGroupBox(u8"写入文件");
    auto *writeLayout = new QHBoxLayout(m_fsWriteGroup);
    writeLayout->addWidget(new QLabel(u8"EF ID:"));
    m_efWriteCombo = new QComboBox;
    m_efWriteCombo->addItem("0001", 0x0001);
    m_efWriteCombo->addItem("0002", 0x0002);
    m_efWriteCombo->addItem("0003", 0x0003);
    m_efWriteCombo->setEditable(true);
    writeLayout->addWidget(m_efWriteCombo);
    writeLayout->addWidget(new QLabel(u8"数据 (hex):"));
    m_writeDataEdit = new QLineEdit;
    m_writeDataEdit->setPlaceholderText(u8"例: 48656C6C6F");
    m_writeDataEdit->setStyleSheet("font-family: Consolas, monospace;");
    auto btnWrite = new QPushButton(u8"写入");
    btnWrite->setStyleSheet("padding: 6px 16px;");
    connect(btnWrite, &QPushButton::clicked, this, &MainWindow::onWriteBinary);
    writeLayout->addWidget(m_writeDataEdit, 1);
    writeLayout->addWidget(btnWrite);
    layout->addWidget(m_fsWriteGroup);

    // Create EF (no delete button — token doesn't support EF deletion)
    m_fsCreateGroup = new QGroupBox(u8"创建文件 (EF)");
    auto *createEfLayout = new QHBoxLayout(m_fsCreateGroup);
    createEfLayout->addWidget(new QLabel(u8"EF ID:"));
    m_efCreateIdSpin = new QSpinBox;
    m_efCreateIdSpin->setRange(0x0001, 0xFFFE);
    m_efCreateIdSpin->setValue(0x0001);
    m_efCreateIdSpin->setDisplayIntegerBase(16);
    createEfLayout->addWidget(m_efCreateIdSpin);
    createEfLayout->addWidget(new QLabel(u8"大小:"));
    m_efCreateSizeSpin = new QSpinBox;
    m_efCreateSizeSpin->setRange(1, 65535);
    m_efCreateSizeSpin->setValue(256);
    createEfLayout->addWidget(m_efCreateSizeSpin);
    auto btnCreateEF = new QPushButton(u8"创建 EF");
    btnCreateEF->setStyleSheet("padding: 6px 16px;");
    connect(btnCreateEF, &QPushButton::clicked, this, &MainWindow::onCreateEF);
    createEfLayout->addWidget(btnCreateEF);
    layout->addWidget(m_fsCreateGroup);

    // Help
    auto fsHelp = new QTextEdit;
    fsHelp->setReadOnly(true);
    fsHelp->setMaximumHeight(180);
    fsHelp->setStyleSheet("font-size: 12px; background: #fafafa;");
    fsHelp->setHtml(
        u8"<h3>操作步骤 (按顺序)</h3>"
        u8"<ol>"
        u8"<li><b>先跑一键测试</b> — 「管理操作」→ 绿色「一键测试」，自动创建 MF + EF 0001</li>"
        u8"<li><b>选择 MF</b> — 点击「回到 MF (根目录)」，日志显示 9000 即成功</li>"
        u8"<li><b>写入数据</b> — 在「写入文件」区域选 EF ID、填 hex 数据、点「写入」</li>"
        u8"<li><b>读取数据</b> — 在「读取文件」区域选 EF ID、点「读取」，查看数据内容</li>"
        u8"</ol>"
        u8"<p><b>创建更多文件:</b> 在「创建文件」区设置 EF ID 和大小，点「创建 EF」即可新建。</p>"
        u8"<hr>"
        u8"<h3>常见错误</h3>"
        u8"<table cellpadding='3'>"
        u8"<tr><td><b>6A82</b></td><td>文件不存在 — 需要先「创建 EF」</td></tr>"
        u8"<tr><td><b>6283</b></td><td>未选中文件 — 先点「回到 MF」</td></tr>"
        u8"<tr><td><b>6982</b></td><td>需要验证 PIN — 切到「密码操作」→ 验证 PIN</td></tr>"
        u8"</table>"
    );
    layout->addWidget(fsHelp);

    return w;
}

void MainWindow::onSelectMF()
{
    if (!m_token->isOpen()) return;
    QByteArray resp = m_token->selectFileByID(0x3F00);
    appendLog(QString(u8"选择 MF: %1").arg(QString(resp.toHex())));
    if (resp.size() >= 2 && (quint8)resp[resp.size()-2] == 0x90) {
        m_mfSelected = true;
        updateButtonStates();
    }
}

void MainWindow::onSelectDF()
{
    if (!m_token->isOpen()) return;
    quint16 dfId = m_dfCombo->currentData().toUInt();
    QByteArray resp = m_token->selectFileByID(dfId);
    appendLog(QString(u8"选择 DF %1: %2").arg(dfId, 4, 16, QChar('0')).arg(QString(resp.toHex())));
    if (resp.size() >= 2 && (quint8)resp[resp.size()-2] == 0x90) {
        m_mfSelected = true;
        updateButtonStates();
    }
}

void MainWindow::onReadBinary()
{
    if (!m_token->isOpen()) return;
    quint16 efId = m_efReadCombo->currentData().toUInt();
    m_token->selectFileByID(efId);
    int offset = m_fileOffsetEdit->text().toInt(nullptr, 0);
    int len = m_fileLenSpin->value();
    QByteArray resp = m_token->readBinary(offset, len);

    if (resp.size() >= 2) {
        quint8 sw1 = (quint8)resp[resp.size()-2];
        quint8 sw2 = (quint8)resp[resp.size()-1];
        QByteArray data = resp.left(resp.size()-2);
        m_fileContent->setText(hexDump(data));
        appendLog(QString(u8"读取 EF%1 (偏移=%2, 长度=%3): SW=%4%5, 数据=%6 字节")
                      .arg(efId, 4, 16, QChar('0')).arg(offset).arg(len)
                      .arg(sw1, 2, 16, QChar('0')).arg(sw2, 2, 16, QChar('0'))
                      .arg(data.size()));
    } else {
        m_fileContent->setText(hexDump(resp));
    }
}

void MainWindow::onWriteBinary()
{
    if (!m_token->isOpen()) return;
    QByteArray data = QByteArray::fromHex(m_writeDataEdit->text().toUtf8());
    if (data.isEmpty()) {
        appendLog(u8"错误: 无效的十六进制数据");
        return;
    }
    quint16 efId = m_efWriteCombo->currentData().toUInt();
    m_token->selectFileByID(efId);
    int offset = m_fileOffsetEdit->text().toInt(nullptr, 0);
    QByteArray resp = m_token->updateBinary(offset, data);
    appendLog(QString(u8"写入 EF%1: %2").arg(efId, 4, 16, QChar('0')).arg(QString(resp.toHex())));
}
