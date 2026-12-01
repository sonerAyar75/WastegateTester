/*
 * Manager.h
 *
 * Created: 24.03.2024 17:59:43
 *  Author: Soner Ayar
 */


#ifndef MANAGER_H_
#define MANAGER_H_

#include "Page.h"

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
	Manager();
	void start(Page* root);		//donanimi baslatir ve ana donguye girer (geri donmez)
	void onTimerTick();			//Timer5 ISR'den cagrilir: sadece buton okur

	private:
	void init_gpio();
	void init_timer5();
	void infoScreen();

	uint8_t takeEvent();
	void up();
	void down();
	void left();
	void right();
	void push(Page* page);
	void startTest(TestPage* test);
	void stopTest();
	Page* current() { return _stack[_depth - 1]; }

	Page* _stack[PAGE_STACK_SIZE];	//kopya degil, pointer tutuluyor
	uint8_t _depth;
	TestPage* _activeTest;

	volatile uint8_t _event;
	uint8_t _lastButtons;
};

extern Manager manager;



#endif /* MANAGER_H_ */
