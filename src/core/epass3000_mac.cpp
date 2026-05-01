#include "epass3000.h"
#include <QDebug>
#include <windows.h>
#include <bcrypt.h>

QByteArray EPass3000::computeMAC(const QByteArray &apduRaw, const QByteArray &key)
{
    emit logMessage(QString("computeMAC: keyLen=%1").arg(key.size()));

    QByteArray iv = getChallenge(8);
    if (iv.size() != 8) {
        emit logMessage(QString("getChallenge failed: got %1 bytes").arg(iv.size()));
        return QByteArray();
    }
    emit logMessage(QString("MAC IV: %1").arg(QString(iv.toHex())));

    QByteArray buf = apduRaw;
    if (buf.size() > 4) {
        buf[4] = (quint8)buf[4] + 4;
    }
    buf.append((char)0x80);
    while (buf.size() % 8 != 0) {
        buf.append((char)0x00);
    }

    int totalBlocks = buf.size() / 8;
    if (totalBlocks < 1) {
        emit logMessage("MAC: buffer too small");
        return QByteArray();
    }

    QByteArray mac;

    if (key.size() == 8) {
        QByteArray encrypted = des3EncryptCBC(buf, key, iv);
        if (encrypted.size() >= 8) {
            mac = encrypted.right(8).left(4);
        }
    } else if (key.size() == 16) {
        QByteArray desKey = key.left(8);

        if (totalBlocks > 1) {
            QByteArray phase1Data = buf.left(buf.size() - 8);
            QByteArray phase1Result = des3EncryptCBC(phase1Data, desKey, iv);
            if (phase1Result.size() < 8) {
                emit logMessage("MAC: phase1 DES-CBC failed");
                return QByteArray();
            }

            QByteArray chainIV = phase1Result.right(8);
            QByteArray lastBlock = buf.right(8);
            QByteArray phase2Result = des3EncryptCBC(lastBlock, key, chainIV);
            if (phase2Result.size() >= 8) {
                mac = phase2Result.left(4);
            }
        } else {
            QByteArray encrypted = des3EncryptCBC(buf, key, iv);
            if (encrypted.size() >= 8) {
                mac = encrypted.left(4);
            }
        }
    }

    if (mac.size() == 4) {
        emit logMessage(QString("MAC: %1").arg(QString(mac.toHex())));
    } else {
        emit logMessage("MAC: computation failed");
    }
    return mac;
}

QByteArray EPass3000::encryptAPDUData(int lc, const QByteArray &data, const QByteArray &key)
{
    int blockSize = ((lc + 2) / 8 + 1) * 8;
    QByteArray buf(blockSize, 0);
    buf[0] = (char)lc;
    for (int i = 0; i < data.size() && i < lc; i++) {
        buf[i + 1] = data[i];
    }
    buf[lc + 1] = (char)0x80;

    return des3EncryptECB(buf, key);
}

QByteArray EPass3000::sendAPDUwithMAC(quint8 cla, quint8 ins, quint8 p1, quint8 p2,
                                       const QByteArray &data, const QByteArray &macKey)
{
    QByteArray rawApdu;
    rawApdu.append((char)cla);
    rawApdu.append((char)ins);
    rawApdu.append((char)p1);
    rawApdu.append((char)p2);
    rawApdu.append((char)data.size());
    rawApdu.append(data);

    QByteArray mac = computeMAC(rawApdu, macKey);
    if (mac.size() != 4) {
        emit logMessage("MAC computation failed");
        return QByteArray();
    }

    QByteArray fullApdu;
    fullApdu.append((char)cla);
    fullApdu.append((char)ins);
    fullApdu.append((char)p1);
    fullApdu.append((char)p2);
    fullApdu.append((char)(data.size() + 4));
    fullApdu.append(data);
    fullApdu.append(mac);

    return transmitAPDU(fullApdu);
}

QByteArray EPass3000::sendAPDUwithMACAndCipher(quint8 cla, quint8 ins, quint8 p1, quint8 p2,
                                                const QByteArray &data,
                                                const QByteArray &macKey, const QByteArray &cipherKey)
{
    QByteArray encrypted = encryptAPDUData(data.size(), data, cipherKey);
    return sendAPDUwithMAC(cla, ins, p1, p2, encrypted, macKey);
}

QByteArray EPass3000::transCode3K()
{
    return QByteArray::fromHex("0102030405060708");
}

QByteArray EPass3000::initKey()
{
    QByteArray k(16, 0);
    for (int i = 0; i < 16; i++) k[i] = (char)(i + 1);
    return k;
}

QByteArray EPass3000::keyMaintain()
{
    return QByteArray::fromHex("12345678214365871122AABB3344CDEF");
}

// --- DES/3DES via Windows BCrypt API ---

QByteArray EPass3000::des3EncryptCBC(const QByteArray &data, const QByteArray &key, const QByteArray &iv)
{
    bool singleDes = (key.size() == 8);
    LPCWSTR algId = singleDes ? BCRYPT_DES_ALGORITHM : BCRYPT_3DES_ALGORITHM;

    BCRYPT_ALG_HANDLE hAlg = nullptr;
    NTSTATUS status = BCryptOpenAlgorithmProvider(&hAlg, algId, nullptr, 0);
    if (status != 0) {
        emit logMessage(QString("BCrypt: OpenProvider failed status=0x%1").arg((unsigned)status, 8, 16, QChar('0')));
        return QByteArray();
    }

    DWORD objSize = 0, resultLen = 0;
    BCryptGetProperty(hAlg, BCRYPT_OBJECT_LENGTH, (PUCHAR)&objSize, sizeof(objSize), &resultLen, 0);

    QByteArray keyObj(objSize, 0);

    QByteArray actualKey = key;
    if (!singleDes) {
        if (actualKey.size() == 8) {
            actualKey = actualKey + actualKey + actualKey;
        } else if (actualKey.size() == 16) {
            actualKey = actualKey + actualKey.left(8);
        }
    }

    BCRYPT_KEY_HANDLE hKey = nullptr;
    status = BCryptGenerateSymmetricKey(hAlg, &hKey,
                                         (PUCHAR)keyObj.data(), objSize,
                                         (PUCHAR)actualKey.data(), actualKey.size(), 0);
    if (status != 0) {
        emit logMessage(QString("BCrypt: GenerateKey failed 0x%1").arg((unsigned)status, 8, 16, QChar('0')));
        BCryptCloseAlgorithmProvider(hAlg, 0);
        return QByteArray();
    }

    QByteArray ivCopy = iv.left(8);
    if (ivCopy.size() < 8) ivCopy.append(8 - ivCopy.size(), 0);

    DWORD cipherLen = 0;
    status = BCryptEncrypt(hKey,
                            (PUCHAR)data.data(), data.size(),
                            nullptr,
                            (PUCHAR)ivCopy.data(), 8,
                            nullptr, 0, &cipherLen, 0);
    if (status != 0) {
        emit logMessage(QString("BCrypt: Encrypt failed 0x%1").arg((unsigned)status, 8, 16, QChar('0')));
        BCryptDestroyKey(hKey);
        BCryptCloseAlgorithmProvider(hAlg, 0);
        return QByteArray();
    }

    QByteArray result(cipherLen, 0);
    ivCopy = iv.left(8);
    if (ivCopy.size() < 8) ivCopy.append(8 - ivCopy.size(), 0);

    status = BCryptEncrypt(hKey,
                            (PUCHAR)data.data(), data.size(),
                            nullptr,
                            (PUCHAR)ivCopy.data(), 8,
                            (PUCHAR)result.data(), result.size(),
                            &cipherLen, 0);

    BCryptDestroyKey(hKey);
    BCryptCloseAlgorithmProvider(hAlg, 0);

    if (status != 0) {
        emit logMessage(QString("BCrypt: Encrypt final failed 0x%1").arg((unsigned)status, 8, 16, QChar('0')));
        return QByteArray();
    }
    return result;
}

QByteArray EPass3000::des3EncryptECB(const QByteArray &data, const QByteArray &key)
{
    bool singleDes = (key.size() == 8);
    LPCWSTR algId = singleDes ? BCRYPT_DES_ALGORITHM : BCRYPT_3DES_ALGORITHM;

    BCRYPT_ALG_HANDLE hAlg = nullptr;
    NTSTATUS status = BCryptOpenAlgorithmProvider(&hAlg, algId, nullptr, 0);
    if (status != 0) return QByteArray();

    DWORD objSize = 0, resultLen = 0;
    BCryptGetProperty(hAlg, BCRYPT_OBJECT_LENGTH, (PUCHAR)&objSize, sizeof(objSize), &resultLen, 0);

    QByteArray keyObj(objSize, 0);

    QByteArray actualKey = key;
    if (!singleDes) {
        if (actualKey.size() == 8) {
            actualKey = actualKey + actualKey + actualKey;
        } else if (actualKey.size() == 16) {
            actualKey = actualKey + actualKey.left(8);
        }
    }

    BCRYPT_KEY_HANDLE hKey = nullptr;
    status = BCryptGenerateSymmetricKey(hAlg, &hKey,
                                         (PUCHAR)keyObj.data(), objSize,
                                         (PUCHAR)actualKey.data(), actualKey.size(), 0);
    if (status != 0) {
        BCryptCloseAlgorithmProvider(hAlg, 0);
        return QByteArray();
    }

    DWORD cipherLen = 0;
    status = BCryptEncrypt(hKey,
                            (PUCHAR)data.data(), data.size(),
                            nullptr, nullptr, 0,
                            nullptr, 0, &cipherLen, 0);
    if (status != 0) {
        BCryptDestroyKey(hKey);
        BCryptCloseAlgorithmProvider(hAlg, 0);
        return QByteArray();
    }

    QByteArray result(cipherLen, 0);
    status = BCryptEncrypt(hKey,
                            (PUCHAR)data.data(), data.size(),
                            nullptr, nullptr, 0,
                            (PUCHAR)result.data(), result.size(),
                            &cipherLen, 0);

    BCryptDestroyKey(hKey);
    BCryptCloseAlgorithmProvider(hAlg, 0);

    if (status != 0) return QByteArray();
    return result;
}
