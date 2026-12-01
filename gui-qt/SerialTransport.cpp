// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * @file    SerialTransport.cpp
 * @brief   Implementation of SerialTransport.
 * @ingroup gui
 *
 * @author    Soner Ayar
 * @copyright Copyright (C) 2024-2026 Soner Ayar. Licensed under the
 *            GNU General Public License v3.0 or later (see LICENSE).
 */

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
    // Note: the Arduino Mega is reset through DTR when the port is opened; the bootloader takes ~1-2 s.
    // The keep-alive ping of wt::Device brings the link up by itself once the device is ready.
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
