/*
1. Author: Gavin Isimbi
2. ENGR 355 Embedded System
3. Final Project
*/

#include "MKL25Z4.h"
//LCD functions
void LCD_init(void);
void LCD_command(uint32_t command);       
void LCD_send_data(uint32_t data);

uint16_t adc_value;

volatile uint32_t timer_count = 0;
volatile uint32_t period = 0;

volatile uint32_t threshold = 0;
volatile uint32_t armed = 0;

volatile uint32_t last_beat_time = 0;
volatile uint32_t beat_period = 0;
volatile uint32_t lower_threshold = 0;

volatile uint32_t bpm = 0;
volatile uint32_t window_start = 0;

volatile uint32_t mode = 0;

// SysTick initialization
void SysTick_Init(void){
	SysTick->LOAD = 20972-1; // the default system clock divided by 1000 and rounded
	SysTick->VAL = 0;
	SysTick->CTRL = 7;
}
// Incrementing counter every ms
void SysTick_Handler(void) {timer_count++;}

// LCD diplay function
void LCD_display_bpm(void)
{
LCD_command(0x80);


LCD_send_data(((bpm/100)%10) + '0');
LCD_send_data(((bpm/10)%10) + '0');
LCD_send_data((bpm%10) + '0');
LCD_send_data(' ');
LCD_send_data('B');
LCD_send_data('P');
LCD_send_data('M');
	
	// debugging: trying to see the ADC value on the screen
	// --- Line 2: Raw ADC Value ---
    LCD_command(0xC0); // Move cursor to Line 2, Position 1
    LCD_send_data('A');
    LCD_send_data('D');
    LCD_send_data('C');
    LCD_send_data(':');
    
    // ADC is 12-bit (0-4095), so we need 4 digits
    LCD_send_data(((adc_value / 1000) % 10) + '0'); // Thousands
    LCD_send_data(((adc_value / 100) % 10) + '0');  // Hundreds
    LCD_send_data(((adc_value / 10) % 10) + '0');   // Tens
    LCD_send_data((adc_value % 10) + '0');          // Ones
}

//Initializing the ADC
void ADC_Init (void){
	// Activating the clock for the clock
	SIM->SCGC6 |= SIM_SCGC6_ADC0_MASK;
	
	
	ADC0->CFG1 = 0;
	ADC0->CFG1 |= ADC_CFG1_ADIV(1); // bus clock /4
	ADC0->CFG1 |= ADC_CFG1_MODE(1); // 12 bit
	ADC0->CFG1 |= ADC_CFG1_ADICLK(0); // bus clock
	
	ADC0->CFG2 = 0;
	ADC0->CFG2 |= ADC_CFG2_ADLSTS(0); 
  
	ADC0->SC2 = 0; // software trigger
	ADC0->SC3 = 0; // callibration
	ADC0->CFG1 |= ADC_CFG1_ADLSMP_MASK; // long sample activation
	
}

//function to convert the voltage and return the converted number
uint16_t ADC_read(void){
	ADC0->SC1[0] = 0;
	while(!(ADC0->SC1[0] & ADC_SC1_COCO_MASK));
	return ADC0->R[0];
}

void Init_DAC(void) {
	
	// Turning the clock on for port E
	SIM->SCGC5 |= SIM_SCGC5_PORTE_MASK;
	PORTE->PCR[30] = 0;
	// Turning the clock on for the DAC
	SIM->SCGC6 |= SIM_SCGC6_DAC0_MASK;
	
	// Enable the DAC
	DAC0->C0 |= 0;
	DAC0->C0 |= DAC_C0_DACEN_MASK;
	DAC0->C0 |= DAC_C0_DACRFS_MASK;
	
}

void DAC_write(uint16_t val){

	val&= 0x0FFF;
	DAC0->DAT[0].DATL = DAC_DATL_DATA0(val& 0xFF); // Gotta make sure its 12-bits 
	DAC0->DAT[0].DATH = DAC_DATH_DATA1(val >> 8);
}


void detect_heartbeat(void){
	
	adc_value = ADC_read();
	if(adc_value > threshold && armed){
		beat_period = timer_count - last_beat_time;
		last_beat_time  = timer_count;
		if(beat_period > 100){
			bpm = 60000 / beat_period;
			
		}
		armed = 0; // prevents counting the same heartbeat multiple times
	}
	
	if(adc_value < lower_threshold){
		armed = 1;
		
	}
}

int main(void){
	//enable all clocks
	SIM->SCGC5 |= SIM_SCGC5_PORTA_MASK;
	SIM->SCGC5 |= SIM_SCGC5_PORTB_MASK;
	SIM->SCGC5 |= SIM_SCGC5_PORTC_MASK;
	SIM->SCGC5 |= SIM_SCGC5_PORTD_MASK;
	SIM->SCGC5 |= SIM_SCGC5_PORTE_MASK;
	//GPIO LEDs
	PORTB->PCR[18] = PORT_PCR_MUX(1);
	PORTB->PCR[19] = PORT_PCR_MUX(1);
	PORTD->PCR[1]  = PORT_PCR_MUX(1);
	
	// GPIO, pull up enabled and selected 
	PORTA->PCR[4] = PORT_PCR_MUX(1) | PORT_PCR_PE_MASK | PORT_PCR_PS_MASK;
	
	// ouput
	PTB->PDDR |= (1<<18);
	
	//set as input 
	PTA->PDDR &= ~(1 << 4);
	
	PORTE->PCR[20] = 0;
	PORTE->PCR[30] = 0;
	
	ADC_Init();
	Init_DAC();
	
	LCD_init();
  LCD_command(0x01);
	
	SysTick_Init();
	threshold = 1250; // upper threshold
	lower_threshold = 1215;	armed  = 1;
	
	uint32_t last_display_time = 0;
  uint32_t last_bpm_val = 0;
	
while(1) {
			detect_heartbeat();
	//button functionalities and checking for button press
	if (!(PTA->PDIR & (1 << 4))) { 
        for(int i=0; i<600000; i++); //Handling debouncing
        mode++; 
        if(mode > 2) mode = 0;
        LCD_command(0x01); // clear the screen
        while(!(PTA->PDIR & (1 << 4))); // only act when the button is released
    }
	// state machine
		switch(mode){
			case 0:// Menu mode
				LCD_command(0x80);
				LCD_send_data('M'); LCD_send_data('e'); LCD_send_data('n'); LCD_send_data('u');
				LCD_send_data(':'); LCD_send_data(' '); LCD_send_data('1'); LCD_send_data('B'); LCD_send_data('P'); LCD_send_data('M');
				LCD_command(0xC0);
				LCD_send_data('2'); LCD_send_data(' '); LCD_send_data('C'); LCD_send_data('r'); LCD_send_data('e'); LCD_send_data('d'); LCD_send_data('i'); LCD_send_data('t');
				break;
			
			case 1: // heart rate monitor
			

					// Debugging LED
					if ((timer_count / 500) % 2) {
							PTB->PCOR = (1 << 18); 
					} else {
							PTB->PSOR = (1 << 18); 
					}

					// Update LCD logic
					if ((bpm != last_bpm_val) || (timer_count - last_display_time > 1000)) {
							LCD_display_bpm();
							last_bpm_val = bpm;
							last_display_time = timer_count;
					}
          break;
					
				case 2: // credits
            LCD_command(0x80);
            LCD_send_data('G'); LCD_send_data('a'); LCD_send_data('v'); LCD_send_data('i'); LCD_send_data('n');
            LCD_send_data(' '); LCD_send_data('I'); LCD_send_data('s'); LCD_send_data('i'); LCD_send_data('m'); LCD_send_data('b'); LCD_send_data('i');
            LCD_command(0xC0);
            LCD_send_data('E'); LCD_send_data('N'); LCD_send_data('G'); LCD_send_data('R'); LCD_send_data(' '); LCD_send_data('3'); LCD_send_data('5'); LCD_send_data('5');
            break;
	
		}
    }
}

