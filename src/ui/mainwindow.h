#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTextEdit>
#include <QLineEdit>
#include <QPushButton>
#include <QComboBox>
#include <QLabel>
#include <QTabWidget>
#include <QSpinBox>
#include <QTreeWidget>
#include <QTimer>
#include <QElapsedTimer>
#include <QGroupBox>
#include "core/epass3000.h"

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onConnect();
    void onDisconnect();
    void onGetATR();
    void onGetSerial();
    void onGetChallenge();
    void onSelectMF();
    void onSelectDF();
    void onReadBinary();
    void onWriteBinary();
    void onGenKeyPair();
    void onReadPublicKey();
    void onSign();
    void onDecipher();
    void onEraseCard();
    void onCreateMF();
    void onCreateDF();
    void onCreateEF();
    void onPreinstallPIN();
    void onPreinstallRSAKey();
    void onPreinstallKeyMaintain();
    void onFullInit();
    void onFullTest();
    void onSendRawAPDU();
    void onLog(const QString &msg);

signals:
    void asyncLog(const QString &msg);

private:
    void setupUI();
    QWidget* createInfoTab();
    QWidget* createFileSystemTab();
    QWidget* createCryptoTab();
    QWidget* createAdminTab();
    QWidget* createRawAPDUTab();

    void appendLog(const QString &msg);
    static QString hexDump(const QByteArray &data);
    void updateButtonStates();

    EPass3000 *m_token;
    bool m_testRunning = false;
    QPushButton *m_btnFullTest = nullptr;
    QTimer *m_testTimer = nullptr;
    QElapsedTimer m_testElapsed;

    // State tracking
    bool m_connected = false;
    bool m_pinVerified = false;
    bool m_mfSelected = false;

    // Info tab
    QLabel *m_statusLabel;
    QTextEdit *m_atrDisplay;
    QLineEdit *m_serialDisplay;
    QLineEdit *m_challengeDisplay;

    // File system tab
    QComboBox *m_dfCombo;
    QPushButton *m_btnSelectDF = nullptr;
    QTextEdit *m_fileContent;
    QLineEdit *m_fileOffsetEdit;
    QSpinBox *m_fileLenSpin;
    QLineEdit *m_writeDataEdit;
    QComboBox *m_efReadCombo;
    QComboBox *m_efWriteCombo;
    QSpinBox *m_efCreateIdSpin;
    QSpinBox *m_efCreateSizeSpin;
    QGroupBox *m_fsSelectGroup = nullptr;
    QGroupBox *m_fsReadGroup = nullptr;
    QGroupBox *m_fsWriteGroup = nullptr;
    QGroupBox *m_fsCreateGroup = nullptr;

    // Crypto tab
    QComboBox *m_keyIdCombo;
    QComboBox *m_keyBitsCombo;
    QTextEdit *m_pubkeyDisplay;
    QLineEdit *m_signInputEdit;
    QTextEdit *m_signOutputDisplay;
    QLineEdit *m_decipherInputEdit;
    QTextEdit *m_decipherOutputDisplay;
    QGroupBox *m_cryptoPinGroup = nullptr;
    QGroupBox *m_cryptoGenGroup = nullptr;
    QGroupBox *m_cryptoSignGroup = nullptr;
    QGroupBox *m_cryptoDecGroup = nullptr;

    // Admin tab
    QComboBox *m_adminDfIdCombo;
    QSpinBox *m_adminEfIdSpin;
    QSpinBox *m_adminEfSizeSpin;

    // Raw APDU tab
    QLineEdit *m_rawApduEdit;
    QTextEdit *m_rawResponseDisplay;

    QTextEdit *m_logView;
};

#endif // MAINWINDOW_H
