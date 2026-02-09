/*
 * LAB3-DIGITAL2.c
 *
 * Created: 3/2/2026 01:00:43
 * Author : yelen
 */ 

#define  F_CPU	16000000
#include "util/delay.h"
#include <avr/io.h>
#include <avr/interrupt.h>
#include <stdio.h>
#include <stdint.h>
#include "SPI/SPI.h"
#include "UART/UART.h"

uint8_t valorSPI	=0;
uint8_t valorSPI2	=0;
uint8_t entero=0;
uint8_t decimal=0;
volatile uint16_t numero = 0;    
volatile uint8_t caracter = 0;  
volatile uint8_t uart_flag = 0;  
volatile uint8_t largo_cadena = 0; //cadena
volatile char numero_recibido[3 + 1];
uint8_t lastSPI = 0;
uint8_t lastSPI2 = 0; 


//PROTOTIPOS DE FUNCIÓN:
void refreshPORT(uint8_t VALOR);
void setup();
void decimales(uint8_t VOLTAJE);


void setup(){
	cli();
	//SALIDAS
	//puerto de salida para leds (8 leds)
	DDRC |=(1<<DDC0);
	
	DDRD |= (1<<DDD2)|(1<<DDD3)|(1<<DDD4)|(1<<DDD5)|(1<<DDD6)|(1<<DDD7);	//declarar el puerto D como salidas
	PORTD = 0x00;	//Estado inicial apagado
	
	//B2=MSS para seleccionar el esclavo=1
	//Declarar los bits 0 y 1 del puerto B como salida
	DDRB |= (1<<DDB0)|(1<<DDB1)|(1<<DDB2);	
	PORTB = 0x00;	//Inicialmente apagado
	
	
	SPI_INIT(SPI_MASTER_OSC_DIV128, SPI_DATA_ORDER_MSB, SPI_CLOCK_IDLE_LOW, SPI_CLOCK_FIRST_EDGE );
	INIT_UART(103);
	sei();
}

int main(void)
{
    setup();
	//RefreshPORT(0xFF);
	//_delay_ms(1000);
    while (1) 
    {
		PORTB &= ~(1<<PORTB2);	//Slave select=0;
		
		SPI_WRITE(0);
		valorSPI=SPI_READ();	//Lee la información del SPI
		
		
		SPI_WRITE(1);
		valorSPI2=SPI_READ();	//Lee la información del SPI
		
		
		PORTB|= (1<<PORTB2);	//Slave select = 1
		
		
		char buffer[32];

		if(valorSPI != lastSPI){
			lastSPI = valorSPI;
			decimales(valorSPI);
			sprintf(buffer, "S1: %d.%02dV\r\n", entero, decimal);
			writeString(buffer);
		}

		if(valorSPI2 != lastSPI2){
			lastSPI2 = valorSPI2;
			decimales(valorSPI2);
			sprintf(buffer, "S2: %d.%02dV\r\n", entero, decimal);
			writeString(buffer);
		}
		
		if(uart_flag)
		{
			uart_flag = 0;

			// Mostrar en LEDs del MASTER
			refreshPORT(caracter);

			// Mostrar en serial
			writeString("Valor recibido: ");
			sprintf(buffer, "%d\r\n", caracter);
			writeString(buffer);

			// ===== ENVIAR VALOR AL ESCLAVO =====
			// IMPORTANTE: El esclavo debe reconocer el comando 2 como "recibir valor para LEDs"
			PORTB &= ~(1<<PORTB2);	// SS = 0
			_delay_ms(10);
			
			// Primero enviar el comando 2 (indicar que vamos a enviar valor para LEDs)
			SPI_WRITE(2);
			SPI_READ();	// Leer respuesta dummy
			_delay_ms(1);
			
			// Luego enviar el valor (0-255) para los LEDs del esclavo
			SPI_WRITE(caracter);
			SPI_READ();	// Leer respuesta dummy
			
			PORTB |= (1<<PORTB2);	// SS = 1
			
			writeString("Valor enviado al esclavo\r\n");
		}
		
		_delay_ms(100);
		
    }
}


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

void decimales(uint8_t VOLTAJE){
	float conversion=((VOLTAJE*5.0f)/255.0f);
	entero = (uint8_t)conversion;
	float parte_decimal = conversion - (float)entero;
	decimal = (uint8_t)(parte_decimal * 100.0f);
}

ISR(USART_RX_vect){
	char c = UDR0;   // leer UART

	// 1. Si es número
	if(c >= '0' && c <= '9'){
		uint16_t temp = numero * 10 + (c - '0');

		if(temp <= 255){
			numero = temp;
		}
		else{
			writeString("ERROR: rango 0-255\r\n");
			numero = 0; // reset defensivo
		}
	}
	
	// 2. Delimitador ;
	else if(c == ';'){
		caracter = (uint8_t)numero;
		refreshPORT(caracter);
		uart_flag = 1;

		writeString("OK\r\n");

		numero = 0; // limpiar para siguiente número
	}

	// 3. Cualquier otro caracter = error
	else{
		writeString("ERROR: no numerico\r\n");
		numero = 0;
	}
}