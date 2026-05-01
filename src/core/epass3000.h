#ifndef EPASS3000_H
#define EPASS3000_H

#include <QObject>
#include <QByteArray>
#include <QString>
#include <libusb.h>

class EPass3000 : public QObject
{
    Q_OBJECT

public:
    explicit EPass3000(QObject *parent = nullptr);
    ~EPass3000();

    bool open();
    void close();
    bool isOpen() const;

    // Layer 1: R6 transport
    QByteArray getATR();
    QByteArray transmitAPDU(const QByteArray &apdu, int timeout = 10000);

    // Layer 2: Device info
    QByteArray getSerial();
    QByteArray getChallenge(int length = 8);

    // Layer 3: File system
    QByteArray selectFileByID(quint16 fileID);
    QByteArray selectFileByAID(const QByteArray &aid);
    QByteArray readBinary(int offset = 0, int length = 224);
    QByteArray updateBinary(int offset, const QByteArray &data);

    // Layer 3: Security
    bool verifyPIN(const QString &pin, int pinRef = 0x01);
    int getPinRemaining(int pinRef = 0x01);

    // Layer 3: Key management
    QByteArray generateRSAKeyPair(int keyID, int keyBits = 2048);
    QByteArray readPublicKey(int keyID);
    QByteArray signData(int keyID, const QByteArray &hashData);
    QByteArray decipher(int keyID, const QByteArray &cipherText);

    // MAC operations
    QByteArray computeMAC(const QByteArray &apduRaw, const QByteArray &key);
    QByteArray encryptAPDUData(int lc, const QByteArray &data, const QByteArray &key);
    QByteArray sendAPDUwithMAC(quint8 cla, quint8 ins, quint8 p1, quint8 p2,
                               const QByteArray &data, const QByteArray &macKey);
    QByteArray sendAPDUwithMACAndCipher(quint8 cla, quint8 ins, quint8 p1, quint8 p2,
                                        const QByteArray &data,
                                        const QByteArray &macKey, const QByteArray &cipherKey);

    // Key constants
    static QByteArray transCode3K();
    static QByteArray initKey();
    static QByteArray keyMaintain();

signals:
    void logMessage(const QString &msg);

private:
    libusb_device_handle *m_dev = nullptr;
    libusb_context *m_ctx = nullptr;

    bool r6Send(quint16 cmd, const QByteArray &data = QByteArray());
    QByteArray r6Recv(int timeout = 10000);

    QByteArray des3EncryptCBC(const QByteArray &data, const QByteArray &key, const QByteArray &iv);
    QByteArray des3EncryptECB(const QByteArray &data, const QByteArray &key);

    static constexpr quint16 USB_VID = 0x096E;
    static constexpr quint16 USB_PID = 0x0401;
    static constexpr quint8 EP_OUT = 0x02;
    static constexpr quint8 EP_IN = 0x81;
};

#endif // EPASS3000_H
