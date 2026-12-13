#include <stdio.h>
#include <pigpio.h>
#include <iostream>
#include <cstdint>
#include <csignal>
#include <cmath>


float Temperature, Humidity;

const int GreenLED = 22;
const int RedLED = 18;
const int BlueLED= 23;

const unsigned AHT20_ADDRESS = 0x38;


const uint8_t AHT20_REG_STATUS = 0x71;
const uint8_t AHT_STATUS_BUSY = 0x80;
const uint8_t AHT20_STATUS_CAL = 0x08;

//const int GrayButton = 24;
//const int RedButton = 25;
//const int BlueButton = 12;
//
int i2c_write_bytes(int handle, const uint8_t *buf, unsigned count){
	return i2cWriteDevice(handle, reinterpret_cast<char*>(const_cast<uint8_t*>(buf)), count);
}
int i2c_read_bytes(int handle, uint8_t *buf, unsigned count){
	return i2cReadDevice(handle, reinterpret_cast<char*>(buf), count);
}


volatile sig_atomic_t signal_recieved = 0;

void sigint_handler(int signum) {
	signal_recieved = signum;

}

bool AHT20_Init (int handle){
	
	time_sleep(0.100);
	
	int status = i2cReadByteData(handle, AHT20_REG_STATUS);

	if (status < 0) {
		std::cerr << "AHT20 Init: status read failed :" << status << std::endl;
		return false;
	}
	
	if (((status >> 3) & 0x01) == 0){

		const uint8_t init_cmd[3] = {0xBE,  0x08, 0x00};

		if (i2c_write_bytes(handle, init_cmd, 3) !=0){
		std::cerr << "AHT20 init: init command failed" << std::endl;
		return false;
		}

		time_sleep(0.010);




	}
	return true;
	

}

bool AHT20_Measure (int handle, float &temperature, float &humidity){

	const uint8_t measure_cmd[3] = {0xAC, 0x33, 0x00};
	if(i2c_write_bytes(handle, measure_cmd, 3) != 0) {
		std::cerr << "AHT20: trigger failed" << std::endl;
		return false;

	}

	time_sleep(0.080);

	uint8_t data[7] = {0};

	for (int attempt = 0; attempt < 10; ++attempt){


		int rc = i2c_read_bytes(handle, data, 7);
		if( rc < 0){
			std::cerr << "AHT20: read failed" << rc << std::endl;
			return false;

		}	
		if ((data[0] & AHT_STATUS_BUSY) == 0) {
			break;
		
		}

		time_sleep(0.010);


	}
	if (data[0] & AHT_STATUS_BUSY){
		std::cerr << "AHT20: sensor still busy after polling" << std::endl;
		return false;
	

	}


	const uint32_t hum_raw = ((uint32_t)data[1] << 12) | ((uint32_t)data[2] << 4) | ((uint32_t)data[3] >> 4);

	const uint32_t temp_raw = (((uint32_t)data[3] & 0x0F) << 16) | ((uint32_t)data[4] << 8) | (uint32_t)data[5];

	humidity = (float)hum_raw / 1048576.0f * 100.0f;
	temperature = (float)temp_raw / 1048576.0f * 200.0f - 50.0f;

	return true;


	



}


int main(){
	signal(SIGINT, sigint_handler);


	if (gpioInitialise() == PI_INIT_FAILED){
		std::cout << "failure to register GPIO pins" << std::endl;
		return 1;
	}

	int i2c_handle = i2cOpen(1, AHT20_ADDRESS, 0);
	if (i2c_handle < 0) {
		std::cerr << "i2cOpen failed, Sensor not connected." << std::endl;
		gpioTerminate();
		return 1;

	}


	gpioSetMode(RedLED, PI_OUTPUT);
	gpioSetMode(GreenLED, PI_OUTPUT);
	gpioSetMode(BlueLED, PI_OUTPUT);


	

	if(!AHT20_Init(i2c_handle)) {
		std::cerr << "AHT20 Initialization has failed" << std::endl;
		i2cClose(i2c_handle);
		gpioTerminate();
		return 1;
	

	}




	std::cout << "Press CTRL-C to End Process." << std::endl;

	float temperature = 0.0f, humidity = 0.0f;

	while (!signal_recieved){
		if(AHT20_Measure(i2c_handle, temperature, humidity)){
			

			
			gpioWrite(GreenLED, 1);
			gpioWrite(RedLED, 0);
			gpioWrite(BlueLED, 1);

			std::cout << "Temperature:" << temperature << " C" << std::endl;
			std::cout << "Humidity" << humidity << "%RH" << std::endl;
		}
		else {
			gpioWrite(GreenLED, 0);
			gpioWrite(RedLED, 1);
			gpioWrite(BlueLED, 0);
		


		}
		time_sleep(2.0);
	}
	gpioWrite(GreenLED, 0);
	gpioWrite(RedLED, 0);
	gpioWrite(BlueLED, 0);

	i2cClose(i2c_handle);

	gpioTerminate();
	std::cout << "Clean exit" << std::endl;

	return 0;




}
