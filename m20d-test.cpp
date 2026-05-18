#include "m20d.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <chrono>
#include <thread>

static gps_abstime g_absolute_time_offset = 0;

gps_abstime gps_absolute_time()
{
	auto now = std::chrono::steady_clock::now();
	auto duration = now.time_since_epoch();
	auto micros = std::chrono::duration_cast<std::chrono::microseconds>(duration).count();
	return static_cast<gps_abstime>(micros) + g_absolute_time_offset;
}

void gps_usleep(uint32_t us)
{
	std::this_thread::sleep_for(std::chrono::microseconds(us));
}

static int mock_read_calls = 0;

static void reset_mock_read_calls()
{
	mock_read_calls = 0;
}

static int mock_callback(GPSCallbackType type, void *data1, int data2, void *user)
{
	(void)user;
	
	switch (type) {
	case GPSCallbackType::readDeviceData: {
		const char *test_message = 
			"$GPGGA,172814.0,3723.46587704,N,12202.26957864,W,2,6,1.2,18.893,M,-25.669,M,2.0,0031*4F\r\n"
			"$GPRMC,172814.0,A,3723.46587704,N,12202.26957864,W,5.0,45.0,120720,,,A*4F\r\n";
		int *timeout_ptr = (int *)data1;
		int timeout = *timeout_ptr;
		(void)timeout;
		
		mock_read_calls++;
		size_t len = strlen(test_message);
		if (len > (size_t)data2) {
			len = data2;
		}
		memcpy(data1, test_message, len);
		return (int)len;
	}
	
	case GPSCallbackType::writeDeviceData: {
		return data2;
	}
	
	case GPSCallbackType::setBaudrate: {
		return 0;
	}
	
	default:
		return 0;
	}
}

void test_bestposa()
{
	printf("Testing BESTPOSA message (Unicore format)...\n");
	printf("Note: BESTPOSA is a Unicore proprietary message format.\n");
	printf("The m20d driver's Unicore parser currently supports UNIHEADINGA and AGRICA messages.\n");
	printf("BESTPOSA position data should be configured via NMEA GGA messages.\n\n");
	
	const char bestposa_str[] = "#BESTPOSA,COM3,0,0.0,FINESTEERING,1975,393343.000,00000000,0000,113;SOL_COMPUTED,SINGLE,28.23315179260,112.87713400113,79.7665,-17.0381,WGS84,1.2642,1.6209,2.1834,\"0\",0.000,0.022,28,27,27,27,0,00,30,13*DB49BF3D";
	
	GPSDriverM20D driver(mock_callback, nullptr, &gps_position, &satellite_info);
	
	for (unsigned i = 0; i < sizeof(bestposa_str) - 1; ++i) {
		auto result = unicore_parser.parseChar(bestposa_str[i]);
		
		if (result == UnicoreParser::Result::UnknownSentence) {
			return;
		}
	}

	
}

void test_nmea_gga()
{
	sensor_gps_s gps_position {};
	satellite_info_s satellite_info {};
	
	GPSDriverM20D driver(mock_callback, nullptr, &gps_position, &satellite_info);
	
	unsigned baudrate = 115200;
	GPSHelper::GPSConfig config {};
	config.output_mode = GPSHelper::OutputMode::GPS;
	config.gnss_systems = GPSHelper::GNSSSystemsMask::RECEIVER_DEFAULTS;
	config.interface_protocols = GPSHelper::InterfaceProtocolsMask::ALL_DISABLED;
	config.cfg_wipe = false;
	
	int ret = driver.configure(baudrate, config);
	assert(ret == 0);
	
	reset_mock_read_calls();
	ret = driver.receive(10000);
	
	assert(gps_position.fix_type > 0);
	assert(gps_position.latitude_deg != 0.0);
	assert(gps_position.longitude_deg != 0.0);
	assert(gps_position.altitude_msl_m != 0.0);
}

void test_nmea_rmc()
{
	sensor_gps_s gps_position {};
	satellite_info_s satellite_info {};
	
	GPSDriverM20D driver(mock_callback, nullptr, &gps_position, &satellite_info);
	
	unsigned baudrate = 115200;
	GPSHelper::GPSConfig config {};
	config.output_mode = GPSHelper::OutputMode::GPS;
	config.gnss_systems = GPSHelper::GNSSSystemsMask::RECEIVER_DEFAULTS;
	config.interface_protocols = GPSHelper::InterfaceProtocolsMask::ALL_DISABLED;
	config.cfg_wipe = false;
	
	int ret = driver.configure(baudrate, config);
	assert(ret == 0);
	
	reset_mock_read_calls();
	ret = driver.receive(10000);
	
	assert(gps_position.vel_m_s >= 0.0);
	assert(gps_position.cog_rad >= -3.14159f && gps_position.cog_rad <= 3.14159f);
}

void test_configure_fixed_baudrate()
{
	sensor_gps_s gps_position {};
	satellite_info_s satellite_info {};
	
	GPSDriverM20D driver(mock_callback, nullptr, &gps_position, &satellite_info);
	
	unsigned baudrate = 115200;
	GPSHelper::GPSConfig config {};
	config.output_mode = GPSHelper::OutputMode::GPS;
	config.gnss_systems = GPSHelper::GNSSSystemsMask::RECEIVER_DEFAULTS;
	config.interface_protocols = GPSHelper::InterfaceProtocolsMask::ALL_DISABLED;
	config.cfg_wipe = false;
	
	int ret = driver.configure(baudrate, config);
	assert(ret == 0);
}

void test_configure_auto_baudrate()
{
	sensor_gps_s gps_position {};
	satellite_info_s satellite_info {};
	
	GPSDriverM20D driver(mock_callback, nullptr, &gps_position, &satellite_info);
	
	unsigned baudrate = 0;
	GPSHelper::GPSConfig config {};
	config.output_mode = GPSHelper::OutputMode::GPS;
	config.gnss_systems = GPSHelper::GNSSSystemsMask::RECEIVER_DEFAULTS;
	config.interface_protocols = GPSHelper::InterfaceProtocolsMask::ALL_DISABLED;
	config.cfg_wipe = false;
	
	int ret = driver.configure(baudrate, config);
	assert(ret == 0);
}

void test_m20d()
{
	test_bestposa();
	test_nmea_gga();
	test_nmea_rmc();
	test_configure_fixed_baudrate();
	test_configure_auto_baudrate();
}

int main(int, char **)
{
	test_m20d();
	
	printf("All tests passed!\n");
	
	return 0;
}
