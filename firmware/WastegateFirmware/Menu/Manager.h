/*
 * Manager.h
 *
 * Created: 24.03.2024 17:59:43
 *  Author: Soner Ayar
 *
 * Ana dongu: seri port -> App, App.poll(), butonlar -> menu / App, LCD.
 */


#ifndef MANAGER_H_
#define MANAGER_H_

#include "Page.h"
#include "../Hardware/AvrHal.h"

#define PAGE_STACK_SIZE	3

typedef enum {
	_btn_NONE = 0,
	_btn_LEFT,
	_btn_UP,
	_btn_DOWN,
	_btn_RIGHT
}e_button_t;

class Manager {
	public:
	Manager(AvrHal& hal, wtfw::App& app);
	void start(Page* root);		//donanimi baslatir ve ana donguye girer (geri donmez)
	void onTimerTick();			//Timer5 ISR'den cagrilir: sadece buton okur

	private:
	void init_buttons();
	void init_timer5();
	void infoScreen();

	uint8_t takeEvent();
	void handleEvent(uint8_t ev);
	void syncWithApp();
	TestPage* viewForMode(uint8_t mode);

	void up();
	void down();
	void left();
	void right();
	void push(Page* page);
	Page* current() { return _stack[_depth - 1]; }

	AvrHal&    _hal;
	wtfw::App& _app;

	Page*     _stack[PAGE_STACK_SIZE];
	uint8_t   _depth;
	TestPage* _activeView;		//test calisirken gosterilen ekran (0: menu)
	uint32_t  _lastRefresh;

	volatile uint8_t _event;
	uint8_t _lastButtons;
};

extern Manager manager;



#endif /* MANAGER_H_ */
