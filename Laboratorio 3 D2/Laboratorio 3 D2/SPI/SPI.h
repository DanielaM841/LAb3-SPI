/*
 * SPI.h
 *
 * Created: 3/02/2026 11:48:44
 *  Author: Lenovo
 */ 


#ifndef SPI_H_
#define SPI_H_

 #include <stdint.h>
 #include <stdio.h>
 
typedef enum{
	//los ultimos 3 bits indican dentro de cuanto se de dividirá
	//la velocidad del reloj
	SPI_MASTER_OSC_DIV2		=0b01010000,
	SPI_MASTER_OSC_DIV4		=0b01010001,
	SPI_MASTER_OSC_DIV8		=0b01010010,
	SPI_MASTER_OSC_DIV16	=0b01010011,
	SPI_MASTER_OSC_DIV32	=0b01010100,
	SPI_MASTER_OSC_DIV64	=0b01010101,
	SPI_MASTER_OSC_DIV128	=0b01010110,
	SPI_SLAVE_SS			=0b01000000
}Spi_Type;

typedef enum{
	SPI_DATA_ORDER_MSB		=0b00000000,
	SPI_DATA_ORDER_LSB		=0b00100000,
	
}Spi_Data_Order;

typedef enum{
	SPI_CLOCK_IDLE_HIGH		=0b00001000,
	SPI_CLOCK_IDLE_LOW		=0b00000000,
	
}Spi_Clock_Polarity;

typedef enum{
	SPI_CLOCK_FIRST_EDGE	=0b00000000,
	SPI_CLOCK_LAST_EDGE		=0b00000100,
}Spi_Clock_Phase;


void SPI_INIT(Spi_Type, Spi_Data_Order, Spi_Clock_Polarity, Spi_Clock_Phase);
void SPI_WRITE(uint8_t dat);
unsigned spiDataReady();
uint8_t SPI_READ(void);


#endif /* SPI_H_ */
