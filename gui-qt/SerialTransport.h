// SerialTransport.h - QSerialPort'u core'un ITransport arayuzune uyarlar.
// Core'da Qt bagimliligi yok; Qt'ye ozel her sey bu adaptorde.
#pragma once

#include "wt/ITransport.h"

#include <QObject>
#include <QSerialPort>

class SerialTransport : public QObject, public wt::ITransport {
    Q_OBJECT
public:
    explicit SerialTransport(QObject* parent = nullptr);
    ~SerialTransport() override;

    bool open(const QString& portName, qint32 baud, QString* error = nullptr);
    void close();

    bool isOpen() const override;
    bool write(const uint8_t* data, size_t len) override;

signals:
    // Port beklenmedik sekilde kapandi (kablo cekildi vb.)
    void portLost(const QString& reason);

private:
    QSerialPort m_port;
};
