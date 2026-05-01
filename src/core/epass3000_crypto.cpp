#include "epass3000.h"
#include <QDebug>

bool EPass3000::verifyPIN(const QString &pin, int pinRef)
{
    QByteArray pinBytes = pin.toUtf8().leftJustified(16, '\0', true);
    QByteArray apdu;
    apdu.append((char)0x00);
    apdu.append((char)0x20);
    apdu.append((char)0x00);
    apdu.append((char)pinRef);
    apdu.append((char)0x10);
    apdu.append(pinBytes);

    QByteArray resp = transmitAPDU(apdu);
    if (resp.size() >= 2) {
        quint8 sw1 = (quint8)resp[resp.size() - 2];
        quint8 sw2 = (quint8)resp[resp.size() - 1];
        if (sw1 == 0x90 && sw2 == 0x00) {
            emit logMessage("PIN verified OK");
            return true;
        }
        if (sw1 == 0x63) {
            emit logMessage(QString("PIN wrong, %1 tries remaining").arg(sw2 & 0x0F));
        } else if (sw1 == 0x69 && sw2 == 0x83) {
            emit logMessage("PIN locked!");
        } else {
            emit logMessage(QString("PIN verify failed: SW=%1%2")
                                .arg(sw1, 2, 16, QChar('0'))
                                .arg(sw2, 2, 16, QChar('0')));
        }
    }
    return false;
}

int EPass3000::getPinRemaining(int pinRef)
{
    QByteArray pinBytes(16, '\0');
    QByteArray apdu;
    apdu.append((char)0x00);
    apdu.append((char)0x20);
    apdu.append((char)0x00);
    apdu.append((char)pinRef);
    apdu.append((char)0x10);
    apdu.append(pinBytes);

    QByteArray resp = transmitAPDU(apdu);
    if (resp.size() >= 2) {
        quint8 sw1 = (quint8)resp[resp.size() - 2];
        quint8 sw2 = (quint8)resp[resp.size() - 1];
        if (sw1 == 0x63) return sw2 & 0x0F;
        if (sw1 == 0x69 && sw2 == 0x83) return 0;
        if (sw1 == 0x90) return -1;
    }
    return -2;
}

QByteArray EPass3000::generateRSAKeyPair(int keyID, int keyBits)
{
    QByteArray mse;
    mse.append((char)0x83);
    mse.append((char)0x02);
    mse.append((char)keyID);
    mse.append((char)0x2A);
    QByteArray mseApdu;
    mseApdu.append((char)0x00);
    mseApdu.append((char)0x22);
    mseApdu.append((char)0x01);
    mseApdu.append((char)0xB8);
    mseApdu.append((char)mse.size());
    mseApdu.append(mse);
    transmitAPDU(mseApdu);

    QByteArray genApdu;
    genApdu.append((char)0x00);
    genApdu.append((char)0x46);
    genApdu.append((char)0x00);
    genApdu.append((char)0x00);
    genApdu.append((char)0x02);
    genApdu.append((char)((keyBits >> 8) & 0xFF));
    genApdu.append((char)(keyBits & 0xFF));
    QByteArray resp = transmitAPDU(genApdu, 120000);
    if (resp.size() < 2 || (quint8)resp[resp.size()-2] != 0x90) {
        emit logMessage("Key generation failed");
        return QByteArray();
    }

    QByteArray readApdu;
    readApdu.append((char)0x80);
    readApdu.append((char)0xE6);
    readApdu.append((char)0x2A);
    readApdu.append((char)keyID);
    readApdu.append((char)0x00);
    return transmitAPDU(readApdu);
}

QByteArray EPass3000::readPublicKey(int keyID)
{
    QByteArray apdu;
    apdu.append((char)0x80);
    apdu.append((char)0xE6);
    apdu.append((char)0x2A);
    apdu.append((char)keyID);
    apdu.append((char)0x00);
    return transmitAPDU(apdu);
}

QByteArray EPass3000::signData(int keyID, const QByteArray &hashData)
{
    QByteArray mseData;
    mseData.append((char)0x80).append((char)0x01).append((char)0x80);
    mseData.append((char)0x83).append((char)0x02).append((char)keyID).append((char)0x22);

    QByteArray psoData = hashData;
    if (hashData.size() == 256) {
        mseData.append((char)0x89).append((char)0x40);
        mseData.append(hashData.left(64));
        psoData = hashData.mid(64);
    }

    QByteArray mseApdu;
    mseApdu.append((char)0x00).append((char)0x22).append((char)0x41).append((char)0xB8);
    mseApdu.append((char)mseData.size());
    mseApdu.append(mseData);
    QByteArray mseResp = transmitAPDU(mseApdu);
    emit logMessage(QString("sign MSE: %1").arg(QString(mseResp.toHex())));

    QByteArray signApdu;
    signApdu.append((char)0x00).append((char)0x2A).append((char)0x86).append((char)0x80);
    signApdu.append((char)psoData.size());
    signApdu.append(psoData);
    emit logMessage(QString("sign PSO: %1 bytes").arg(psoData.size()));
    QByteArray resp = transmitAPDU(signApdu);
    emit logMessage(QString("sign PSO resp: %1").arg(QString(resp.toHex())));

    if (resp.size() >= 2 && (quint8)resp[resp.size()-2] == 0x61) {
        quint8 le = (quint8)resp[resp.size()-1];
        QByteArray grApdu;
        grApdu.append((char)0x00).append((char)0xC0).append((char)0x00).append((char)0x00).append((char)le);
        resp = transmitAPDU(grApdu);
        emit logMessage(QString("sign GET RESP: %1").arg(QString(resp.toHex())));
    }

    if (resp.size() >= 2) return resp.left(resp.size() - 2);
    return resp;
}

QByteArray EPass3000::decipher(int keyID, const QByteArray &cipherText)
{
    QByteArray mseData;
    mseData.append((char)0x80).append((char)0x01).append((char)0x80);
    mseData.append((char)0x83).append((char)0x02).append((char)keyID).append((char)0x22);

    QByteArray psoData = cipherText;
    if (cipherText.size() == 256) {
        mseData.append((char)0x89).append((char)0x40);
        mseData.append(cipherText.left(64));
        psoData = cipherText.mid(64);
    }

    QByteArray mseApdu;
    mseApdu.append((char)0x00).append((char)0x22).append((char)0x41).append((char)0xB8);
    mseApdu.append((char)mseData.size());
    mseApdu.append(mseData);
    QByteArray mseResp = transmitAPDU(mseApdu);
    emit logMessage(QString("decipher MSE: %1").arg(QString(mseResp.toHex())));

    QByteArray decApdu;
    decApdu.append((char)0x00).append((char)0x2A).append((char)0x86).append((char)0x80);
    decApdu.append((char)psoData.size());
    decApdu.append(psoData);
    QByteArray resp = transmitAPDU(decApdu);
    emit logMessage(QString("decipher PSO: %1").arg(QString(resp.toHex())));

    if (resp.size() >= 2 && (quint8)resp[resp.size()-2] == 0x61) {
        quint8 le = (quint8)resp[resp.size()-1];
        QByteArray grApdu;
        grApdu.append((char)0x00).append((char)0xC0).append((char)0x00).append((char)0x00).append((char)le);
        resp = transmitAPDU(grApdu);
        emit logMessage(QString("decipher GET RESP: %1").arg(QString(resp.toHex())));
    }

    if (resp.size() >= 2) return resp.left(resp.size() - 2);
    return resp;
}
