#include "epass3000.h"
#include <QDebug>
#include <QElapsedTimer>

EPass3000::EPass3000(QObject *parent) : QObject(parent)
{
}

EPass3000::~EPass3000()
{
    close();
}

bool EPass3000::open()
{
    if (m_dev) return true;

    int rc = libusb_init(&m_ctx);
    if (rc < 0) {
        emit logMessage(QString("libusb_init failed: %1").arg(libusb_strerror((enum libusb_error)rc)));
        return false;
    }

    m_dev = libusb_open_device_with_vid_pid(m_ctx, USB_VID, USB_PID);
    if (!m_dev) {
        emit logMessage("ePass3000 not found (VID=096E PID=0401)");
        libusb_exit(m_ctx);
        m_ctx = nullptr;
        return false;
    }

    rc = libusb_claim_interface(m_dev, 0);
    if (rc < 0) {
        emit logMessage(QString("claim_interface failed: %1").arg(libusb_strerror((enum libusb_error)rc)));
        libusb_close(m_dev);
        libusb_exit(m_ctx);
        m_dev = nullptr;
        m_ctx = nullptr;
        return false;
    }

    emit logMessage("ePass3000 connected");
    return true;
}

void EPass3000::close()
{
    if (m_dev) {
        libusb_release_interface(m_dev, 0);
        libusb_close(m_dev);
        m_dev = nullptr;
    }
    if (m_ctx) {
        libusb_exit(m_ctx);
        m_ctx = nullptr;
    }
}

bool EPass3000::isOpen() const
{
    return m_dev != nullptr;
}

// --- R6 Transport Layer ---

bool EPass3000::r6Send(quint16 cmd, const QByteArray &data)
{
    QByteArray pkt(6, 0);
    pkt[0] = 0x52; // 'R'
    pkt[1] = 0x36; // '6'
    pkt[2] = (cmd >> 8) & 0xFF;
    pkt[3] = cmd & 0xFF;
    pkt[4] = (data.size() >> 8) & 0xFF;
    pkt[5] = data.size() & 0xFF;
    pkt.append(data);

    int transferred = 0;
    int rc = libusb_bulk_transfer(m_dev, EP_OUT,
                                   (unsigned char *)pkt.data(), pkt.size(),
                                   &transferred, 5000);
    if (rc < 0 || transferred != pkt.size()) {
        emit logMessage(QString("R6 send error: %1 (sent %2/%3)")
                            .arg(libusb_strerror((enum libusb_error)rc))
                            .arg(transferred).arg(pkt.size()));
        return false;
    }
    return true;
}

QByteArray EPass3000::r6Recv(int timeout)
{
    QByteArray result;
    QElapsedTimer timer;
    timer.start();

    while (timer.elapsed() < timeout) {
        unsigned char buf[64];
        int transferred = 0;
        int rc = libusb_bulk_transfer(m_dev, EP_IN, buf, 64, &transferred, 2000);
        if (rc == 0 && transferred > 0) {
            result.append((const char *)buf, transferred);
            if (transferred < 64) break;
        } else if (rc == LIBUSB_ERROR_TIMEOUT) {
            if (result.size() >= 6) break;
        } else {
            break;
        }
    }

    if (result.size() < 6) {
        emit logMessage("R6 recv: incomplete response");
        return QByteArray();
    }

    quint16 status = (quint8(result[2]) << 8) | quint8(result[3]);
    quint16 length = (quint8(result[4]) << 8) | quint8(result[5]);

    if (status != 0) {
        emit logMessage(QString("R6 status error: 0x%1").arg(status, 4, 16, QChar('0')));
    }

    return result.mid(6, length);
}

// --- High-level API ---

QByteArray EPass3000::getATR()
{
    if (!r6Send(0x0001)) return QByteArray();
    return r6Recv();
}

QByteArray EPass3000::transmitAPDU(const QByteArray &apdu, int timeout)
{
    if (!r6Send(0x0002, apdu)) return QByteArray();
    return r6Recv(timeout);
}

QByteArray EPass3000::getSerial()
{
    QByteArray apdu = QByteArray::fromHex("80EA000008");
    QByteArray resp = transmitAPDU(apdu);
    if (resp.size() >= 2) {
        QByteArray data = resp.left(resp.size() - 2);
        while (data.size() > 1 && (quint8)data.back() == 0x00)
            data.chop(1);
        return data;
    }
    return resp;
}

QByteArray EPass3000::getChallenge(int length)
{
    QByteArray apdu;
    apdu.append((char)0x00);
    apdu.append((char)0x84);
    apdu.append((char)0x00);
    apdu.append((char)0x00);
    apdu.append((char)length);
    QByteArray resp = transmitAPDU(apdu);
    if (resp.size() >= 2) return resp.left(resp.size() - 2);
    return resp;
}

QByteArray EPass3000::selectFileByID(quint16 fileID)
{
    QByteArray apdu;
    apdu.append((char)0x00);
    apdu.append((char)0xA4);
    apdu.append((char)0x00);
    apdu.append((char)0x00);
    apdu.append((char)0x02);
    apdu.append((char)((fileID >> 8) & 0xFF));
    apdu.append((char)(fileID & 0xFF));
    return transmitAPDU(apdu);
}

QByteArray EPass3000::selectFileByAID(const QByteArray &aid)
{
    QByteArray apdu;
    apdu.append((char)0x00);
    apdu.append((char)0xA4);
    apdu.append((char)0x04);
    apdu.append((char)0x00);
    apdu.append((char)aid.size());
    apdu.append(aid);
    return transmitAPDU(apdu);
}

QByteArray EPass3000::readBinary(int offset, int length)
{
    quint8 cla = (offset > 0x7FFF) ? 0x80 : 0x00;
    QByteArray apdu;
    apdu.append((char)cla);
    apdu.append((char)0xB0);
    apdu.append((char)((offset >> 8) & 0xFF));
    apdu.append((char)(offset & 0xFF));
    apdu.append((char)(length & 0xFF));
    return transmitAPDU(apdu);
}

QByteArray EPass3000::updateBinary(int offset, const QByteArray &data)
{
    quint8 cla = (offset > 0x7FFF) ? 0x80 : 0x00;
    QByteArray apdu;
    apdu.append((char)cla);
    apdu.append((char)0xD6);
    apdu.append((char)((offset >> 8) & 0xFF));
    apdu.append((char)(offset & 0xFF));
    apdu.append((char)data.size());
    apdu.append(data);
    return transmitAPDU(apdu);
}
