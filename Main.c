#include <stdint.h>
#include "PLL.h"
#include "LCD.h"
#include "os.h"
#include "joystick.h"
#include "FIFO.h"
#include "PORTE.h"
#include "tm4c123gh6pm.h"

// Constants
#define BGCOLOR     					LCD_BLACK
#define CROSSSIZE            			5

//------------------Defines and Variables-------------------
uint16_t origin[2]; // the original ADC value of x,y if the joystick is not touched
int16_t x = 63;  // horizontal position of the crosshair, initially 63
int16_t y = 63;  // vertical position of the crosshair, initially 63
int16_t prevx = 63;
int16_t	prevy = 63;
uint8_t select;  // joystick push

//---------------------User debugging-----------------------

#define TEST_TIMER 0		// Change to 1 if testing the timer
#define TEST_PERIOD 4000000  // Defined by user
#define PERIOD 4000000  		// Defined by user

unsigned long Count;   		// number of times thread loops


//--------------------------------------------------------------
void CrossHair_Init(void){
	BSP_LCD_FillScreen(LCD_BLACK);	// Draw a black screen
	BSP_Joystick_Input(&origin[0], &origin[1], &select); // Initial values of the joystick, used as reference
}

//******** Producer *************** 
void Producer(void){
#if TEST_TIMER
	PE1 ^= 0x02;	// heartbeat
	Count++;	// Increment dummy variable			
#else
	// Variable to hold updated x and y values
	int16_t newX = x;
	int16_t newY = y;
	int16_t deltaX = 0;
	int16_t deltaY = 0;
	
	uint16_t rawX, rawY; // To hold raw adc values
	uint8_t select;	// To hold pushbutton status
	rxDataType data;
	BSP_Joystick_Input(&rawX, &rawY, &select);
	
	deltaX = 0;
	deltaY = 0;

	// compare raw data to origin reference
	if(rawX > origin[0])		deltaX = 1;
	else if(rawX < origin[0])	deltaX = -1;
	if(rawY > origin[1])		deltaY = 1;
	else if(rawY < origin[1])	deltaY = -1;

	// update next position
	newX = x + deltaX;
	newY = y + deltaY;

	// LCD boundaries
	if(newX < 0)	newX = 0;
	if(newX > 127)	newX = 127;
	if(newY < 0)	newY = 0;
	if(newY > 119)	newY = 119;

	// send data to FIFO
	data.x = newX;
	data.y = newY;
	RxFifo_Put(data);

	// update globals
	x = newX;
	y = newY;
}
#endif


//******** Consumer *************** 
void Consumer(void){
	rxDataType data;
	
	// wait for input data
	RxFifo_Get(&data);

	// erase old crosshair
	BSP_LCD_DrawCrosshair(prevx, prevy, LCD_BLACK);

	// draw new crosshair
	BSP_LCD_DrawCrosshair(data.x, data.y, LCD_WHITE);

	// show x and y
	BSP_LCD_Message(1, 0, 0, "X=", data.x);
	BSP_LCD_Message(1, 0, 10, "Y=", data.y);

	// store current position to erase
	prevx = data.x;
	prevy = data.y;
}

//******** Main *************** 
int main(void){
  PLL_Init(Bus80MHz);       // set system clock to 80 MHz
#if TEST_TIMER
	PortE_Init();       // profile user threads
	Count = 0;
	OS_AddPeriodicThread(&Producer, TEST_PERIOD, 1);
	while(1){}
#else
  	BSP_LCD_Init();        // initialize LCD
	BSP_Joystick_Init();   // initialize Joystick
  	CrossHair_Init();      
 	RxFifo_Init();
	OS_AddPeriodicThread(&Producer,PERIOD, 1);
	while(1){
		Consumer();
	}
#endif
} 
