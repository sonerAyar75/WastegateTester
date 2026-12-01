/*
* Page.h
*
* Created: 24.03.2024 17:59:22
*  Author: Soner Ayar
*/


#ifndef PAGE_H_
#define PAGE_H_
#ifndef F_CPU
#define F_CPU 16000000
#endif
#include <stdint.h>
#include "Item.h"
#include "../Hardware/Board.h"
#include "../Hardware/LiquidCrystal.h"

extern LiquidCrystal lcd;

//*************************************
// Menu sayfasi (liste + imlec)
//*************************************
class Page{
	public:
	Page(const Item* items, uint8_t size);
	void up();
	void down();
	void reset();
	void show();
	const Item& currentItem() const { return _items[_index]; }

	private:
	const Item* _items;
	uint8_t _size;
	uint8_t _index;		//secili eleman
	uint8_t _top;		//ekranin ilk satirindaki eleman
};

//*************************************
// Test ekranlari: begin -> update (ana donguden tekrar tekrar) -> end
//*************************************
class TestPage{
	public:
	virtual void begin() = 0;
	virtual void update() = 0;
	virtual void end() = 0;
};

class ManualTestPage : public TestPage{
	public:
	void begin();
	void update();
	void end();
};

class AutoTestPage : public TestPage{
	public:
	AutoTestPage();
	void begin();
	void update();
	void end();

	private:
	int _position;
	int8_t _direction;
};

class SensorTestPage : public TestPage{
	public:
	void begin();
	void update();
	void end();
};

extern Page mainPage;
extern Page wastegatePage;
extern ManualTestPage manualTestPage;
extern AutoTestPage autoTestPage;
extern SensorTestPage sensorTestPage;

#endif /* PAGE_H_ */
