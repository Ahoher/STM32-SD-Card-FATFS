#include "stm32f10x.h"                  // Device header
#include "Delay.h"
#include "UART.h"
#include "MySPI.h"
#include "SDdriver.h"
#include "ff.h"
#include "diskio.h"
#include <stdio.h>
#include <string.h>

uint8_t test_data = 0;
FATFS fs;           // File system object
FRESULT res;        // Function result
FIL fil;            // File object
UINT bw;            // Bytes written
UINT br;            // Bytes read

/* Test SPI Initialization */
void Test_SPI1_Init(void)
{
	// Initialize SPI1
	MySPI_Init();

	// Check if SPI1 is configured correctly
	uint16_t cr1_value = SPI1->CR1;

	// Verify key bits
	if ((cr1_value & SPI_CR1_MSTR) &&          // Master mode
	    (cr1_value & SPI_CR1_SPE) &&           // SPI enabled
	    ((cr1_value & SPI_CR1_BR) >> 3) == 1)  // Baud rate = 4 prescaler
	{
		// SPI initialization successful
		UART_SendString("✓ SPI1 Init OK\r\n");

		// Use oscilloscope to measure PA5(SCK), send test byte
		SPI1->DR = 0xAA;
		while(SPI1->SR & SPI_SR_BSY);  // Wait for transfer complete

		UART_SendString("✓ SPI1 Sent 0xAA OK\r\n");
	}
	else
	{
		UART_SendString("✗ SPI1 Init Failed\r\n");
	}
}

/* SPI Full Test */
void SPI_Full_Test(void)
{
	UART_SendString("\r\n=== SPI Full Test ===\r\n");

	// 1. Test SPI ReadWrite
	UART_SendString("1. Testing SPI ReadWriteByte...\r\n");
	uint8_t tx_data = 0x55;
	uint8_t rx_data = MySPI_ReadWriteByte(tx_data);

	UART_SendString("   TX: 0x");
	UART_SendNumber(tx_data, 2);
	UART_SendString(" | RX: 0x");
	UART_SendNumber(rx_data, 2);
	UART_SendString(" (Note: RX may be 0x00 without slave device)\r\n");

	// 2. Test SPI speed setting
	UART_SendString("2. Testing SPI SetSpeed...\r\n");
	MySPI_SetSpeed(0x10);  // 9MHz
	UART_SendString("   Speed set to 8 prescaler\r\n");

	MySPI_SetSpeed(0x08);  // 18MHz
	UART_SendString("   Speed set to 4 prescaler\r\n");

	// 3. Test Start/Stop signal
	UART_SendString("3. Testing SPI Start/Stop...\r\n");
	MySPI_Start();
	UART_SendString("   SPI Start (SS=Low)\r\n");
	Delay_ms(1);
	MySPI_Stop();
	UART_SendString("   SPI Stop (SS=High)\r\n");

	// 4. Test GPIO pin status
	UART_SendString("4. GPIO Pin Status:\r\n");
	UART_SendString("   PA4(SS): 0x");
	UART_SendNumber(GPIO_ReadOutputDataBit(GPIOA, GPIO_Pin_4), 1);
	UART_SendString("\r\n");

	UART_SendString("   PA5(SCK): 0x");
	UART_SendNumber(GPIO_ReadOutputDataBit(GPIOA, GPIO_Pin_5), 1);
	UART_SendString("\r\n");

	UART_SendString("   PA6(MISO): 0x");
	UART_SendNumber(GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_6), 1);
	UART_SendString("\r\n");

	UART_SendString("   PA7(MOSI): 0x");
	UART_SendNumber(GPIO_ReadOutputDataBit(GPIOA, GPIO_Pin_7), 1);
	UART_SendString("\r\n");

	UART_SendString("\r\n=== SPI Test Complete ===\r\n");
}

/* Test SD card driver SPI read/write functions */
void Test_SD_SPI_ReadWrite(void)
{
	UART_SendString("\r\n=== SD SPI ReadWrite Test ===\r\n");

	// Test 1: Send 0x55, receive data
	UART_SendString("1. Testing spi_readwrite(0x55)...\r\n");
	uint8_t tx_data = 0x55;
	uint8_t rx_data = spi_readwrite(tx_data);

	UART_SendString("   TX: 0x");
	UART_SendNumber(tx_data, 2);
	UART_SendString(" | RX: 0x");
	UART_SendNumber(rx_data, 2);
	UART_SendString("\r\n");

	// Test 2: Send 0xAA, receive data
	UART_SendString("2. Testing spi_readwrite(0xAA)...\r\n");
	tx_data = 0xAA;
	rx_data = spi_readwrite(tx_data);

	UART_SendString("   TX: 0x");
	UART_SendNumber(tx_data, 2);
	UART_SendString(" | RX: 0x");
	UART_SendNumber(rx_data, 2);
	UART_SendString("\r\n");

	// Test 3: Continuous readwrite 10 times
	UART_SendString("3. Testing continuous readwrite (10 times)...\r\n");
	for(int i = 0; i < 10; i++) {
		tx_data = i;
		rx_data = spi_readwrite(tx_data);
		UART_SendString("   i=");
		UART_SendNumber(i, 1);
		UART_SendString(" TX:0x");
		UART_SendNumber(tx_data, 2);
		UART_SendString(" RX:0x");
		UART_SendNumber(rx_data, 2);
		UART_SendString("\r\n");
	}

	UART_SendString("\r\n=== SD SPI ReadWrite Test Complete ===\r\n");
}

/* Test SD card driver SPI speed setting function */
void Test_SD_SPI_SetSpeed(void)
{
	UART_SendString("\r\n=== SD SPI SetSpeed Test ===\r\n");

	// Test setting different speeds
	UART_SendString("1. Setting speed to 256 prescaler...\r\n");
	SPI_setspeed(0x38);
	UART_SendString("   CR1 = 0x");
	UART_SendNumber(SPI1->CR1, 4);
	UART_SendString("\r\n");

	UART_SendString("2. Setting speed to 4 prescaler...\r\n");
	SPI_setspeed(0x08);
	UART_SendString("   CR1 = 0x");
	UART_SendNumber(SPI1->CR1, 4);
	UART_SendString("\r\n");

	UART_SendString("\r\n=== SD SPI SetSpeed Test Complete ===\r\n");
}

/* Test SD card CS control */
void Test_SD_CS(void)
{
	UART_SendString("\r\n=== SD CS Control Test ===\r\n");

	// Test CS high (release)
	UART_SendString("1. SD_CS(0) - CS = HIGH (Release)...\r\n");
	SD_CS(0);
	Delay_ms(1);
	UART_SendString("   PA4 state: 0x");
	UART_SendNumber(GPIO_ReadOutputDataBit(GPIOA, GPIO_Pin_4), 1);
	UART_SendString("\r\n");

	// Test CS low (select)
	UART_SendString("2. SD_CS(1) - CS = LOW (Select)...\r\n");
	SD_CS(1);
	Delay_ms(1);
	UART_SendString("   PA4 state: 0x");
	UART_SendNumber(GPIO_ReadOutputDataBit(GPIOA, GPIO_Pin_4), 1);
	UART_SendString("\r\n");

	// Restore CS high
	SD_CS(0);

	UART_SendString("\r\n=== SD CS Control Test Complete ===\r\n");
}

/* Test SD card initialization */
void Test_SD_Init(void)
{
	UART_SendString("\r\n=== SD Card Initialization Test ===\r\n");

	// Initialize SPI
	MySPI_Init();
	UART_SendString("SPI1 initialized\r\n");

	// Initialize SD card
	UART_SendString("Initializing SD card...\r\n");
	uint8_t sd_result = SD_init();

	if(sd_result == 0)
	{
		UART_SendString("✓ SD Card Initialized Successfully!\r\n");
		UART_SendString("  SD Type: ");
		switch(SD_TYPE)
		{
			case MMC: UART_SendString("MMC\r\n"); break;
			case V1:  UART_SendString("SD V1.x\r\n"); break;
			case V2:  UART_SendString("SD V2.0\r\n"); break;
			case V2HC:UART_SendString("SDHC\r\n"); break;
			default:  UART_SendString("Unknown\r\n"); break;
		}

		// Get SD card capacity
		uint32_t sector_count = SD_GetSectorCount();
		UART_SendString("  Sector Count: ");
		UART_SendNumber(sector_count, 10);
		UART_SendString("\r\n");
		UART_SendString("  Capacity: ");
		UART_SendNumber((sector_count * 512) / 1024 / 1024, 10);
		UART_SendString(" MB\r\n");
	}
	else
	{
		UART_SendString("✗ SD Card Initialization Failed!\r\n");
	}

	UART_SendString("\r\n=== SD Init Test Complete ===\r\n");
}

/* Test FATFS file system */
void Test_FATFS(void)
{
	UART_SendString("\r\n=== FATFS Test ===\r\n");

	// Mount filesystem
	UART_SendString("1. Mounting filesystem...\r\n");
	res = f_mount(&fs, "", 1);
	if(res == FR_OK)
	{
		UART_SendString("   ✓ Filesystem mounted\r\n");
	}
	else
	{
		UART_SendString("   ✗ Mount failed, error: ");
		UART_SendNumber(res, 10);
		UART_SendString("\r\n");
		return;
	}

	// Create test file
	UART_SendString("2. Creating test file (test.txt)...\r\n");
	res = f_open(&fil, "test.txt", FA_CREATE_ALWAYS | FA_WRITE);
	if(res == FR_OK)
	{
		UART_SendString("   ✓ File created\r\n");
		const char* write_data = "Hello from STM32 Standard Library!\r\n";
		res = f_write(&fil, write_data, strlen(write_data), &bw);
		if(res == FR_OK)
		{
			UART_SendString("   ✓ Data written: ");
			UART_SendNumber(bw, 10);
			UART_SendString(" bytes\r\n");
		}
		f_close(&fil);
	}
	else
	{
		UART_SendString("   ✗ Create failed, error: ");
		UART_SendNumber(res, 10);
		UART_SendString("\r\n");
	}

	// Read test file
	UART_SendString("3. Reading test file...\r\n");
	res = f_open(&fil, "test.txt", FA_READ);
	if(res == FR_OK)
	{
		char read_buf[64];
		res = f_read(&fil, read_buf, sizeof(read_buf)-1, &br);
		if(res == FR_OK)
		{
			read_buf[br] = '\0';
			UART_SendString("   ✓ Read ");
			UART_SendNumber(br, 10);
			UART_SendString(" bytes: ");
			UART_SendString(read_buf);
		}
		f_close(&fil);
	}
	else
	{
		UART_SendString("   ✗ Read failed, error: ");
		UART_SendNumber(res, 10);
		UART_SendString("\r\n");
	}

	// Test file append
	UART_SendString("4. Appending to file...\r\n");
	res = f_open(&fil, "test.txt", FA_OPEN_ALWAYS | FA_WRITE);
	if(res == FR_OK)
	{
		const char* append_data = "This is appended data.\r\n";
		res = f_write(&fil, append_data, strlen(append_data), &bw);
		if(res == FR_OK)
		{
			UART_SendString("   ✓ Appended ");
			UART_SendNumber(bw, 10);
			UART_SendString(" bytes\r\n");
		}
		f_close(&fil);
	}

	// Get file info
	UART_SendString("5. File info:\r\n");
	FILINFO fno;
	res = f_stat("test.txt", &fno);
	if(res == FR_OK)
	{
		UART_SendString("   Size: ");
		UART_SendNumber(fno.fsize, 10);
		UART_SendString(" bytes\r\n");
	}

	// List root directory
	UART_SendString("6. Root directory listing:\r\n");
	DIR dir;
	res = f_opendir(&dir, "");
	if(res == FR_OK)
	{
		while(1)
		{
			res = f_readdir(&dir, &fno);
			if(res != FR_OK || fno.fname[0] == 0) break;
			if(fno.fattrib & AM_DIR)
			{
				UART_SendString("   [DIR]  ");
			}
			else
			{
				UART_SendString("   [FILE] ");
			}
			UART_SendString(fno.fname);
			UART_SendString(" (");
			UART_SendNumber(fno.fsize, 10);
			UART_SendString(" bytes)\r\n");
		}
		f_closedir(&dir);
	}

	UART_SendString("\r\n=== FATFS Test Complete ===\r\n");
}

/* Continuous write test (similar to original project) */
void Continuous_Write_Test(void)
{
	static uint32_t write_count = 0;
	char filename[32];
	char write_buf[64];

	// Create new file every 10 writes to avoid large files
	sprintf(filename, "log_%lu.txt", write_count / 10);

	res = f_open(&fil, filename, FA_OPEN_ALWAYS | FA_WRITE);
	if(res == FR_OK)
	{
		// Use simple counter instead of HAL_GetTick()
		sprintf(write_buf, "Write #%lu\r\n", write_count);
		f_write(&fil, write_buf, strlen(write_buf), &bw);
		f_close(&fil);

		UART_SendString("Written to ");
		UART_SendString(filename);
		UART_SendString(": ");
		UART_SendNumber(write_count, 10);
		UART_SendString("\r\n");
	}
	else
	{
		UART_SendString("Failed to write to ");
		UART_SendString(filename);
		UART_SendString(", error: ");
		UART_SendNumber(res, 10);
		UART_SendString("\r\n");
	}

	write_count++;
}

int main(void)
{
	/* Module initialization */
	UART_Init();						// UART initialization

	/* Print startup info via UART */
	UART_SendString("\r\n=== STM32F103 SD Card Project ===\r\n");
	UART_SendString("Standard Library + FATFS\r\n");
	UART_SendString("Pin Mapping:\r\n");
	UART_SendString("  PA4 - NSS (CS)\r\n");
	UART_SendString("  PA5 - SCK (Clock)\r\n");
	UART_SendString("  PA6 - MISO\r\n");
	UART_SendString("  PA7 - MOSI\r\n");
	UART_SendString("Baud Rate: 115200 (UART)\r\n");
	UART_SendString("SPI Speed: 18MHz (4 prescaler)\r\n\r\n");

	/* Execute SPI test */
	Test_SPI1_Init();
	SPI_Full_Test();

	/* Execute SD card driver SPI function test */
	Test_SD_SPI_ReadWrite();
	Test_SD_SPI_SetSpeed();
	Test_SD_CS();

	/* SD card initialization test */
	Test_SD_Init();

	/* FATFS file system test */
	Test_FATFS();

	/* Execute continuous write test in loop */
	UART_SendString("\r\n=== Starting Continuous Write Test ===\r\n");
	UART_SendString("This will write to SD card every 2 seconds...\r\n");
	UART_SendString("Press any key to see status updates\r\n\r\n");

	uint32_t last_write_time = 0;
	uint32_t current_time = 0;

	while (1)
	{
		// Execute write every 2 seconds
		if((current_time - last_write_time) >= 2000)
		{
			Continuous_Write_Test();
			last_write_time = current_time;
		}

		// Simple heartbeat display
		test_data++;
		if(test_data % 100000 == 0)  // Periodically show status
		{
			UART_SendString("Status: OK, Count=");
			UART_SendNumber(test_data, 10);
			UART_SendString("\r\n");
		}

		current_time += 1;  // Simple time counter
		Delay_ms(1);
	}
}
