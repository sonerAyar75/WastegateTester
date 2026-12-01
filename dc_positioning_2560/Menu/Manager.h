/*
 * Manager.h
 *
 * Created: 24.03.2024 17:59:43
 *  Author: Soner Ayar
 */ 


#ifndef MANAGER_H_
#define MANAGER_H_

#include "Page.h"

#define PAGE_BUFFER_SIZE	3

class Manager {
	private:
	void init_gpio();
	void init_timer5();
	void infoScreen();
	
	public:
	Page* _currentPage;
	Page _pageBuffer[PAGE_BUFFER_SIZE];
	uint8_t _pageBufferIndex;
	volatile uint8_t _buttonState;
	
	Manager();
	void start(Page* page);
	void setCurrentPage(Page* page);
	void up();
	void down();
	void left();
	void right();
};

extern Manager manager;



#endif /* MANAGER_H_ */