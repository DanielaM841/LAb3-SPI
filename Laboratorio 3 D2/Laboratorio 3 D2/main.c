/*
 * Laboratorio 3 D2.c
 *
 * Created: 3/02/2026 11:04:54
 * Author : Daniela Moreira 23841
 * Descripción: Creación de programa para la implementación de comunicación por SPI
 */ 

 /*************Librerias********/
 #define F_CPU 16000000
 #include <avr/io.h>
 #include <avr/interrupt.h>
 #include <util/delay.h>
 #include <stdint.h>
 #include <stdio.h>
 #include "ADC_2/ADC_2.h"
 #include "UART/UART.h"
 #include "SPI/SPI.h"
 //Código basado en el ejemplo de comunicación SPI visto en clase
 /******** Variables***********/
 char Uart[40];
uint8_t valor_SPI=0;

 /*** Variables globales ***/
 volatile uint8_t Pin_ADC=6;
 volatile uint8_t Lec_ADC = 0;
 volatile uint8_t P1=0;
 volatile uint8_t P2=0;
 volatile uint8_t spi_estado = 0;
 volatile uint8_t dato_uart= 0;
 uint8_t update_leds = 0;
 uint8_t	counter = 0;
 /***************************/
 // Function prototypes
 void setup();
void refreshPORT(uint8_t VALOR); 


 int main(void)
 {
	setup();
	SPI_INIT(SPI_SLAVE_SS, SPI_DATA_ORDER_MSB, SPI_CLOCK_IDLE_LOW, SPI_CLOCK_FIRST_EDGE); //INICIALIZAR EL ESCLAVO
	SPCR |= (1<<SPIE);
	
	 while (1)
	 {
	
		

		if(update_leds) {
			update_leds = 0;           // Limpiar bandera
			refreshPORT(dato_uart);    // Actualizar LEDs
		}
	 }
 }

 void setup()
	 {
	  cli(); //configurar puerto D y B 
	  DDRD |= (1<<PD2)|(1<<PD3)|(1<<PD4)|(1<<PD5)|(1<<PD6)|(1<<PD7); 
	  //configuración de D2 a D7 como salidas para los leds 
	  DDRB |= (1<<PB0)|(1<<PB1); DDRB &= ~(1<<PB2); 
	  // configuración de B0 y B1 como salida para los leds 
	  PORTD &= ~((1<<PD2)|(1<<PD3)|(1<<PD4)|(1<<PD5)|(1<<PD6)|(1<<PD7)); 
	  //puerto D"-D7 inicialmente apagado 
	  PORTB &= ~((1<<PB0)|(1<<PB1)); // PB0 a PB1 inicialmente apagado 
	  //configuraci?n del puerto C 
	  //pines A6 y A7 exclusivos para lecturas de ADC 
	  DDRC= 0x00; 
	  // DDRC |= (1<<PC0)|(1<<PC1); 
	  //Salidas y el resto como entradas 
	  PORTC &= ~((1<<PC0)|(1<<PC1)); 
	  //configuracion del adc 
	  ADC_init(1, 2, Pin_ADC, 1, 128); 
	  UART_init(103); 
	  sei();

 
 }
 //NON INTERRUPT SUB-RUTINES

void refreshPORT(uint8_t VALOR){
	
		// ---- PORTD bits PD2–PD7 ----
		PORTD &= ~((1<<PD2)|(1<<PD3)|(1<<PD4)|(1<<PD5)|(1<<PD6)|(1<<PD7)); // limpiar

		if(VALOR & (1<<0)) PORTD |= (1<<PD2);
		if(VALOR & (1<<1)) PORTD |= (1<<PD3);
		if(VALOR & (1<<2)) PORTD |= (1<<PD4);
		if(VALOR & (1<<3)) PORTD |= (1<<PD5);
		if(VALOR & (1<<4)) PORTD |= (1<<PD6);
		if(VALOR & (1<<5)) PORTD |= (1<<PD7);

		// ---- PORTB bits PB0–PB1 ----
		PORTB &= ~((1<<PB0)|(1<<PB1)); // limpiar

		if(VALOR & (1<<6)) PORTB |= (1<<PB0);
		if(VALOR & (1<<7)) PORTB |= (1<<PB1);
	
}

 //interrupciones
 ISR(ADC_vect)
 {
	 Lec_ADC=ADCH; //guardar el valor del ADC
	 //Analizar que canal del ADC est? haciendo la lectura y guardar el valor en la variable correspondiente
	 switch(Pin_ADC){
	 case 6:
	 P1 = Lec_ADC;
	 break;
	 case 7:
	 P2 = Lec_ADC;
	 break;
	 default:
	 break;
	 }
	 switch(Pin_ADC){
	 case 6:
	 Pin_ADC = 7;
	 break;
 
	 case 7:
	 Pin_ADC = 6;
	 break;
 
	 default:
	 Pin_ADC = 6;
	 break;
 }
 ADC_init(1, 2, Pin_ADC, 1, 128);
 //Se hace un mux para cambiar el canal del ADC que lee el valor del pot e iniciar la lectura nuevamente.
 //en teoría ya guarda el valor del ADC en las variables P1 y P2, se verificará con los leds del pin D o el maestro. 
 }

ISR(SPI_STC_vect)
{
	uint8_t data = SPDR;   // leer byte recibido
	cli();
	switch(spi_estado)
	{
		case 0: // esperando COMANDO
		switch(data)
		{
			case 0:
			SPDR = P1;   // enviar potenciómetro 1
			//dato_uart=3;
			refreshPORT(dato_uart);
			
			break;
			
			case 1:
			SPDR = P2;   // enviar potenciómetro 2
			//dato_uart=4;
			refreshPORT(dato_uart);
			break;
			
			case 2:
			SPDR = 0x00;  // IMPORTANTE: enviar respuesta al maestro
			spi_estado = 1; // siguiente byte será DATO UART
			break;
			
			default:
			SPDR = 0xFF; // respuesta por defecto
			break;
		}
		break;
		
		case 1: // esperando DATO UART
		dato_uart = data;
		update_leds = 1;
		//refreshPORT(dato_uart); // mostrar en LEDs
		spi_estado = 0;    // volver a esperar comando
		SPDR = 0x00;       // enviar respuesta al maestro
		break;
		
		default:
		spi_estado = 0;
		SPDR = 0xFF;
		break;
	}
	sei();
}