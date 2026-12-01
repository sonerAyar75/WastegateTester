// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * @file    SerialTransport.h
 * @brief   Adapts QSerialPort to the core's wt::ITransport interface.
 * @ingroup gui
 *
 * @author    Soner Ayar
 * @copyright Copyright (C) 2024-2026 Soner Ayar. Licensed under the
 *            GNU General Public License v3.0 or later (see LICENSE).
 *
 * The core has no Qt dependency; everything Qt-specific lives in this adapter.
 * Built only when Qt Serial Port is available (WT_HAS_SERIALPORT).
 */
#pragma once

#include "wt/ITransport.h"

#include <QObject>
#include <QSerialPort>

/** @brief wt::ITransport over a QSerialPort (8N1, no flow control). *
 * @headerfile SerialTransport.h "SerialTransport.h"
 */
class SerialTransport : public QObject, public wt::ITransport {
    Q_OBJECT
public:
    /** @brief Create the transport (closed). @param parent Parent object. */
    explicit SerialTransport(QObject* parent = nullptr);
    /** @brief Close the port. */
    ~SerialTransport() override;

    /**
     * @brief  Open a serial port.
     * @param  portName  Port name, e.g. "COM3" or "ttyACM0".
     * @param  baud      Baud rate.
     * @param  error     Receives the error text on failure (optional).
     * @return true on success.
     */
    bool open(const QString& portName, qint32 baud, QString* error = nullptr);
    /** @brief Close the port if it is open. */
    void close();

    bool isOpen() const override;
    bool write(const uint8_t* data, size_t len) override;

signals:
    /** @brief The port was closed unexpectedly (cable unplugged etc.). @param reason Error text. */
    void portLost(const QString& reason);

private:
    QSerialPort m_port;     ///< The underlying serial port.
};
