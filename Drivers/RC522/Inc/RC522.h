#ifndef __RC522_H
#define __RC522_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f4xx_hal.h" // Update this according to your processor family.

/* --- User Configuration --- */
#define RC522_MAX_LEN         16
#define RC522_TIMEOUT         1000

/* --- MFRC522 Commands --- */
#define PCD_IDLE              0x00
#define PCD_AUTHENT           0x0E
#define PCD_RECEIVE           0x08
#define PCD_TRANSMIT          0x04
#define PCD_TRANSCEIVE        0x0C
#define PCD_RESETPHASE        0x0F
#define PCD_CALCCRC           0x03

/* --- Mifare Card Commands --- */
#define PICC_REQIDL           0x26
#define PICC_ANTICOLL         0x93
#define PICC_SELECTTAG        0x93
#define PICC_AUTHENT1A        0x60
#define PICC_READ             0x30
#define PICC_WRITE            0xA0
#define PICC_HALT             0x50

/* --- Registered Addresses --- */
#define CommandReg            0x01
#define CommIEnReg            0x02
#define CommIrqReg            0x04
#define ErrorReg              0x06
#define Status2Reg            0x08
#define FIFODataReg           0x09
#define FIFOLevelReg          0x0A
#define ControlReg            0x0C
#define BitFramingReg         0x0D
#define ModeReg               0x11
#define TxControlReg          0x14
#define TModeReg              0x2A
#define TPrescalerReg         0x2B
#define TReloadRegH           0x2C
#define TReloadRegL           0x2D

/* --- Status Codes --- */
typedef enum {
    RC522_OK = 0,
    RC522_NOTAGERR = 1,
    RC522_ERR = 2
} RC522_Status_t;

/* --- Function Prototypes --- */
void RC522_Init(SPI_HandleTypeDef *hspi, GPIO_TypeDef *CS_Port, uint16_t CS_Pin);
RC522_Status_t RC522_Check(uint8_t *id);
RC522_Status_t RC522_ReadBlock(uint8_t blockAddr, uint8_t *recvData);
RC522_Status_t RC522_WriteBlock(uint8_t blockAddr, uint8_t *writeData);
void RC522_Halt(void);

uint8_t RC522_ReadReg(uint8_t addr);
RC522_Status_t RC522_Auth(uint8_t authMode, uint8_t BlockAddr, uint8_t *Sectorkey, uint8_t *serNum);
void RC522_StopCrypto(void);
RC522_Status_t RC522_SelectTag(uint8_t *serNum);
#ifdef __cplusplus
}
#endif

#endif /* __RC522_H */