#ifndef _STM_PRO_MODE_H
#define _STM_PRO_MODE_H

#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include "esp_err.h"
#include "driver/uart.h"
#include "driver/gpio.h"
#include "esp_spiffs.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

// ---------------- UART config ----------------
#define UART_BAUD_RATE     115200
#define UART_BUF_SIZE      1024
#define UART_CONTROLLER    UART_NUM_2
#define TXD_PIN            GPIO_NUM_17
#define RXD_PIN            GPIO_NUM_16

// ---------------- STM32 Bootloader Protocol ---
#define ACK                0x79
#define NACK               0x1F
#define SERIAL_TIMEOUT     2000  // ms

// ---------------- Prototypes -----------------
void initFlashUART(void);
void initSPIFFS(void);
void initGPIO(void);
void resetSTM(void);
void endConn(void);

void setupSTM(void);
int cmdSync(void);
int cmdGet(void);
int cmdVersion(void);
int cmdId(void);
int cmdErase(void);
int cmdExtErase(void);
int cmdWrite(void);
int cmdRead(void);
int loadAddress(const char adrMS, const char adrMI, const char adrLI, const char adrLS);

int sendBytes(const char *bytes, int count, int resp);
int sendData(const char *logName, const char *data, const int count);
int waitForSerialData(int dataCount, int timeout);

void incrementLoadAddress(char *loadAddr);
esp_err_t flashPage(const char *address, const char *data);
esp_err_t readPage(const char *address, const char *data);

#endif

