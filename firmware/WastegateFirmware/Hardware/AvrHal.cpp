#include "AvrHal.h"
#include "Board.h"
#include "MotorDriver.h"
#include "SysTick.h"
#include "Uart0.h"

void AvrHal::begin() {
	SysTick::begin();
	motorDriver.begin();
	Uart0::begin(SERIAL_BAUD);
}

uint32_t AvrHal::millis() {
	return SysTick::millis();
}

uint16_t AvrHal::readPositionAdc() {
	return motorDriver.positionAdc();
}

void AvrHal::setMotor(uint8_t drive, uint8_t pwmPercent) {
	motorDriver.setOutput(drive, pwmPercent);
}

int8_t AvrHal::takeEncoderSteps() {
	return motorDriver.takeEncoderSteps();
}

void AvrHal::serialWrite(const uint8_t* data, uint8_t len) {
	Uart0::write(data, len);
}

int AvrHal::serialRead() {
	return Uart0::read();
}
