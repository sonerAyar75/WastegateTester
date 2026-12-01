/*
* main.cpp
*
* Wastegate & Sensor Test Cihazi - firmware 2.x (seri port + LCD menu)
*
* Katmanlar:
*   firmware-app/  (ortak)  : App (protokol + test akisi), PositionController (PID)
*   Hardware/AvrHal         : App'in bu karttaki donanim baglantisi
*   Menu/                   : LCD menusu ve test ekranlari (App'i gosterir / kontrol eder)
*/

#include "Menu/Manager.h"

AvrHal    hal;
wtfw::App app(hal);
Manager   manager(hal, app);

int main(){

	manager.start(&mainPage);	//ana dongu Manager::start icinde, geri donmez

	return 0;
}
