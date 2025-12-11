#include "SPI.h"
#include "SysTimer.h"
#include "accelerometer.h"

void accWrite(uint8_t addr, uint8_t val){
    uint8_t cmd = addr & 0x3F;

    uint16_t combined = ((uint16_t)cmd << 8) | val;
    SPI_Transfer_Data(combined);
}

uint8_t accRead(uint8_t addr){
    uint8_t cmd = (addr & 0x3F) | 0x80;
	
    uint16_t combined = ((uint16_t)cmd << 8) | 0x00;
    uint16_t read_data = SPI_Transfer_Data(combined);

    return (uint8_t)(read_data & 0xFF);
}

void initAcc(void){
	accWrite(0x2C, 0x0A);
	accWrite(0x31, 0x0B);
	accWrite(0x2D, 0x08);
}

void readValues(double* x, double* y, double* z){
	const double scale = 0.0039;

	uint8_t x0 = accRead(0x32);
	uint8_t x1 = accRead(0x33);
	uint8_t y0 = accRead(0x34);
	uint8_t y1 = accRead(0x35);
	uint8_t z0 = accRead(0x36);
	uint8_t z1 = accRead(0x37);
	int16_t rawX = (int16_t)((x1 << 8) | x0);
	int16_t rawY = (int16_t)((y1 << 8) | y0);
	int16_t rawZ = (int16_t)((z1 << 8) | z0);

	*x = rawX * scale;
	*y = rawY * scale;
	*z = rawZ * scale;
}