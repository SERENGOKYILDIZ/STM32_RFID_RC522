#include "RC522.h"
#include <string.h>

static SPI_HandleTypeDef *_rc522_hspi;
static GPIO_TypeDef *_rc522_cs_port;
static uint16_t _rc522_cs_pin;

/* --- Private Functions --- */
static void RC522_CS_Select(void) {
    HAL_GPIO_WritePin(_rc522_cs_port, _rc522_cs_pin, GPIO_PIN_RESET);
}

static void RC522_CS_Deselect(void) {
    HAL_GPIO_WritePin(_rc522_cs_port, _rc522_cs_pin, GPIO_PIN_SET);
}

static uint8_t RC522_SPI_Transfer(uint8_t data) {
    uint8_t rx_data;
    HAL_SPI_TransmitReceive(_rc522_hspi, &data, &rx_data, 1, RC522_TIMEOUT);
    return rx_data;
}

void RC522_WriteReg(uint8_t addr, uint8_t val) {
    RC522_CS_Select();
    RC522_SPI_Transfer((addr << 1) & 0x7E);
    RC522_SPI_Transfer(val);
    RC522_CS_Deselect();
}

uint8_t RC522_ReadReg(uint8_t addr) {
    uint8_t val;
    RC522_CS_Select();
    RC522_SPI_Transfer(((addr << 1) & 0x7E) | 0x80);
    val = RC522_SPI_Transfer(0x00);
    RC522_CS_Deselect();
    return val;
}

static void RC522_SetBitMask(uint8_t reg, uint8_t mask) {
    uint8_t tmp = RC522_ReadReg(reg);
    RC522_WriteReg(reg, tmp | mask);
}

static void RC522_ClearBitMask(uint8_t reg, uint8_t mask) {
    uint8_t tmp = RC522_ReadReg(reg);
    RC522_WriteReg(reg, tmp & (~mask));
}

static void RC522_CalculateCRC(uint8_t *pIndata, uint8_t len, uint8_t *pOutData) {
    uint8_t i, n;
    RC522_ClearBitMask(CommIrqReg, 0x04);
    RC522_SetBitMask(FIFOLevelReg, 0x80);

    for (i = 0; i < len; i++) {
        RC522_WriteReg(FIFODataReg, *(pIndata + i));
    }
    RC522_WriteReg(CommandReg, PCD_CALCCRC);

    i = 0xFF;
    do {
        n = RC522_ReadReg(CommIrqReg);
        i--;
    } while ((i != 0) && !(n & 0x04));

    pOutData[0] = RC522_ReadReg(0x22); // CRCResultRegL
    pOutData[1] = RC522_ReadReg(0x21); // CRCResultRegM
}

static RC522_Status_t RC522_ToCard(uint8_t command, uint8_t *sendData, uint8_t sendLen, uint8_t *backData, uint16_t *backLen) {
    RC522_Status_t status = RC522_ERR;
    uint8_t irqEn = 0x00;
    uint8_t waitIRq = 0x00;
    uint8_t lastBits;
    uint8_t n;
    uint16_t i;

    switch (command) {
        case PCD_AUTHENT:
            irqEn = 0x12;
            waitIRq = 0x10;
            break;
        case PCD_TRANSCEIVE:
            irqEn = 0x77;
            waitIRq = 0x30;
            break;
        default:
            break;
    }

    RC522_WriteReg(CommIEnReg, irqEn | 0x80);
    RC522_ClearBitMask(CommIrqReg, 0x80);
    RC522_SetBitMask(FIFOLevelReg, 0x80);
    RC522_WriteReg(CommandReg, PCD_IDLE);

    for (i = 0; i < sendLen; i++) {
        RC522_WriteReg(FIFODataReg, sendData[i]);
    }

    RC522_WriteReg(CommandReg, command);
    if (command == PCD_TRANSCEIVE) {
        RC522_SetBitMask(BitFramingReg, 0x80);
    }

    i = 2000;
    do {
        n = RC522_ReadReg(CommIrqReg);
        i--;
    } while ((i != 0) && !(n & 0x01) && !(n & waitIRq));

    RC522_ClearBitMask(BitFramingReg, 0x80);

    if (i != 0) {
        if (!(RC522_ReadReg(ErrorReg) & 0x1B)) {
            status = RC522_OK;
            if (n & irqEn & 0x01) {
                status = RC522_NOTAGERR;
            }
            if (command == PCD_TRANSCEIVE) {
                n = RC522_ReadReg(FIFOLevelReg);
                lastBits = RC522_ReadReg(ControlReg) & 0x07;
                if (lastBits) {
                    *backLen = (n - 1) * 8 + lastBits;
                } else {
                    *backLen = n * 8;
                }
                if (n == 0) {
                    n = 1;
                }
                if (n > RC522_MAX_LEN) {
                    n = RC522_MAX_LEN;
                }
                for (i = 0; i < n; i++) {
                    backData[i] = RC522_ReadReg(FIFODataReg);
                }
            }
        } else {
            status = RC522_ERR;
        }
    }
    return status;
}

static RC522_Status_t RC522_Request(uint8_t reqMode, uint8_t *TagType) {
    RC522_Status_t status;
    uint16_t backBits;

    RC522_WriteReg(BitFramingReg, 0x07);
    TagType[0] = reqMode;
    status = RC522_ToCard(PCD_TRANSCEIVE, TagType, 1, TagType, &backBits);

    if ((status != RC522_OK) || (backBits != 0x10)) {
        status = RC522_ERR;
    }
    return status;
}

static RC522_Status_t RC522_Anticoll(uint8_t *serNum) {
    RC522_Status_t status;
    uint8_t i;
    uint8_t serNumCheck = 0;
    uint16_t unLen;

    RC522_WriteReg(BitFramingReg, 0x00);
    serNum[0] = PICC_ANTICOLL;
    serNum[1] = 0x20;
    status = RC522_ToCard(PCD_TRANSCEIVE, serNum, 2, serNum, &unLen);

    if (status == RC522_OK) {
        for (i = 0; i < 4; i++) {
            serNumCheck ^= serNum[i];
        }
        if (serNumCheck != serNum[i]) {
            status = RC522_ERR;
        }
    }
    return status;
}

/* --- Public Functions --- */

void RC522_Init(SPI_HandleTypeDef *hspi, GPIO_TypeDef *CS_Port, uint16_t CS_Pin) {
    _rc522_hspi = hspi;
    _rc522_cs_port = CS_Port;
    _rc522_cs_pin = CS_Pin;

    RC522_CS_Deselect();

    RC522_WriteReg(CommandReg, PCD_RESETPHASE);
    RC522_WriteReg(TModeReg, 0x8D);
    RC522_WriteReg(TPrescalerReg, 0x3E);
    RC522_WriteReg(TReloadRegL, 30);
    RC522_WriteReg(TReloadRegH, 0);
    RC522_WriteReg(TxControlReg, 0x03);
    RC522_WriteReg(ModeReg, 0x3D);
}

RC522_Status_t RC522_Check(uint8_t *id) {
    RC522_Status_t status;
    status = RC522_Request(PICC_REQIDL, id);
    if (status == RC522_OK) {
        status = RC522_Anticoll(id);
        if (status == RC522_OK) {
            status = RC522_SelectTag(id);
        }
    }
    return status;
}

RC522_Status_t RC522_ReadBlock(uint8_t blockAddr, uint8_t *recvData) {
    RC522_Status_t status;
    uint16_t unLen;

    recvData[0] = PICC_READ;
    recvData[1] = blockAddr;
    RC522_CalculateCRC(recvData, 2, &recvData[2]);
    status = RC522_ToCard(PCD_TRANSCEIVE, recvData, 4, recvData, &unLen);

    if ((status != RC522_OK) || (unLen != 0x90)) {
        status = RC522_ERR;
    }
    return status;
}

RC522_Status_t RC522_WriteBlock(uint8_t blockAddr, uint8_t *writeData) {
    RC522_Status_t status;
    uint16_t recvBits;
    uint8_t i;
    uint8_t buff[18];

    buff[0] = PICC_WRITE;
    buff[1] = blockAddr;
    RC522_CalculateCRC(buff, 2, &buff[2]);
    status = RC522_ToCard(PCD_TRANSCEIVE, buff, 4, buff, &recvBits);

    if ((status != RC522_OK) || (recvBits != 4) || ((buff[0] & 0x0F) != 0x0A)) {
        status = RC522_ERR;
    }

    if (status == RC522_OK) {
        for (i = 0; i < 16; i++) {
            buff[i] = *(writeData + i);
        }
        RC522_CalculateCRC(buff, 16, &buff[16]);
        status = RC522_ToCard(PCD_TRANSCEIVE, buff, 18, buff, &recvBits);

        if ((status != RC522_OK) || (recvBits != 4) || ((buff[0] & 0x0F) != 0x0A)) {
            status = RC522_ERR;
        }
    }
    return status;
}

void RC522_Halt(void) {
    uint16_t unLen;
    uint8_t buff[4];

    buff[0] = PICC_HALT;
    buff[1] = 0;
    RC522_CalculateCRC(buff, 2, &buff[2]);

    RC522_ToCard(PCD_TRANSCEIVE, buff, 4, buff, &unLen);
}

RC522_Status_t RC522_Auth(uint8_t authMode, uint8_t BlockAddr, uint8_t *Sectorkey, uint8_t *serNum) {
    uint16_t recvBits;
    uint8_t buff[16];

    buff[0] = authMode;
    buff[1] = BlockAddr;
    for (uint8_t i = 0; i < 6; i++) buff[i + 2] = Sectorkey[i];
    for (uint8_t i = 0; i < 4; i++) buff[i + 8] = serNum[i];

    RC522_Status_t status = RC522_ToCard(PCD_AUTHENT, buff, 12, buff, &recvBits);
    
    // Şifreleme aktif oldu mu? (Status2Reg kontrolü)
    if (!(RC522_ReadReg(0x08) & 0x08)) { 
        status = RC522_ERR;
    }
    return status;
}

void RC522_StopCrypto(void) {
    uint8_t tmp = RC522_ReadReg(0x08);
    RC522_WriteReg(0x08, tmp & (~0x08));
}

RC522_Status_t RC522_SelectTag(uint8_t *serNum) {
    uint16_t recvBits;
    uint8_t buffer[9];

    buffer[0] = PICC_SELECTTAG;
    buffer[1] = 0x70;
    for (uint8_t i = 0; i < 5; i++) {
        buffer[i + 2] = serNum[i];
    }
    RC522_CalculateCRC(buffer, 7, &buffer[7]);
    
    RC522_Status_t status = RC522_ToCard(PCD_TRANSCEIVE, buffer, 9, buffer, &recvBits);

    if ((status != RC522_OK) || (recvBits != 0x18)) {
        status = RC522_ERR;
    }
    return status;
}