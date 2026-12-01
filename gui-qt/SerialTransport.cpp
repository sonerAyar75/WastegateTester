#include "SerialTransport.h"

SerialTransport::SerialTransport(QObject* parent)
    : QObject(parent)
{
    connect(&m_port, &QSerialPort::readyRead, this, [this] {
        const QByteArray data = m_port.readAll();
        deliver(reinterpret_cast<const uint8_t*>(data.constData()), size_t(data.size()));
    });

    connect(&m_port, &QSerialPort::errorOccurred, this, [this](QSerialPort::SerialPortError e) {
        if (e == QSerialPort::ResourceError || e == QSerialPort::PermissionError) {
            const QString reason = m_port.errorString();
            m_port.close();
            emit portLost(reason);
        }
    });
}

SerialTransport::~SerialTransport() {
    close();
}

bool SerialTransport::open(const QString& portName, qint32 baud, QString* error) {
    close();
    m_port.setPortName(portName);
    m_port.setBaudRate(baud);
    m_port.setDataBits(QSerialPort::Data8);
    m_port.setParity(QSerialPort::NoParity);
    m_port.setStopBits(QSerialPort::OneStop);
    m_port.setFlowControl(QSerialPort::NoFlowControl);

    if (!m_port.open(QIODevice::ReadWrite)) {
        if (error) *error = m_port.errorString();
        return false;
    }
    // Not: Arduino Mega port acilinca DTR ile resetlenir; bootloader ~1-2 s surer.
    // Device keep-alive ping'i ile cihaz hazir olunca baglanti kendiliginden kurulur.
    return true;
}

void SerialTransport::close() {
    if (m_port.isOpen()) m_port.close();
}

bool SerialTransport::isOpen() const {
    return m_port.isOpen();
}

bool SerialTransport::write(const uint8_t* data, size_t len) {
    if (!m_port.isOpen()) return false;
    return m_port.write(reinterpret_cast<const char*>(data), qint64(len)) == qint64(len);
}
