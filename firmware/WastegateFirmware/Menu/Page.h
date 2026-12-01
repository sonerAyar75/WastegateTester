/*
* Page.h
*
* Created: 24.03.2024 17:59:22
*  Author: Soner Ayar
*
* Menu sayfalari ve test ekranlari.
* Test ekranlari sadece GOSTERIM yapar; testi ortak uygulama katmani
* (wtfw::App) yurutur. Boylece test LCD'den de PC'den de baslatilabilir.
*/


#ifndef PAGE_H_
#define PAGE_H_

#include <stdint.h>
#include "Item.h"
#include "../Hardware/Board.h"
#include "../Hardware/Lcd.h"
#include "../../../firmware-app/App.h"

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
// Test ekrani: App'in durumunu gosterir (satirlar yerinde guncellenir, titreme yok)
//*************************************
class TestPage{
	public:
	explicit TestPage(const char* title);
	void show(const wtfw::App& app);

	protected:
	virtual void printDetail(const wtfw::App& app);	// 4. satir
	void printLine(uint8_t row, const char* text);

	private:
	const char* _title;
};

class SensorTestPage : public TestPage{
	public:
	SensorTestPage();

	protected:
	void printDetail(const wtfw::App& app);
};

extern Page mainPage;
extern Page wastegatePage;
extern TestPage manualTestPage;
extern TestPage autoTestPage;
extern SensorTestPage sensorTestPage;

#endif /* PAGE_H_ */
