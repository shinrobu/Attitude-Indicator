#include "spi_core.h"
#include <cmath>

#define ACCEL_RAW_MAX 63.5 // (127.0 / 2)


class Accelerometer {
public:
	Accelerometer(SpiCore* spiCore) {
		spi = spiCore;
	    spi->set_freq(400000);
	    spi->set_mode(0, 0);
	}
	void update() {
		spi->assert_ss(0);    // activate
		spi->transfer(RD_CMD);  // for read operation
		spi->transfer(DATA_REG);
		x_raw = spi->transfer(0x00);
		y_raw = spi->transfer(0x00);
		z_raw = spi->transfer(0x00);
		spi->deassert_ss(0);
	}
	float getX() { return (float) x_raw / ACCEL_RAW_MAX; }
	float getY() { return (float) y_raw / ACCEL_RAW_MAX; }
	float getZ() { return (float) z_raw / ACCEL_RAW_MAX; }
	float getPitch() { return vectorToAngle(getX(), getY(), getZ()); }
	float getRoll() { return vectorToAngle(getY(), getX(), getZ()); }

private:
    const uint8_t RD_CMD = 0x0b;
    const uint8_t PART_ID_REG = 0x02;
    const uint8_t DATA_REG = 0x08;
    int8_t x_raw;
    int8_t y_raw;
    int8_t z_raw;
	SpiCore* spi;
	float vectorToAngle(float a, float b, float c) {
		return atan(a / sqrt(b*b + c*c));
	}
};

