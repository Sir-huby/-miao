#include "oled.h"
#include "oledfont.h"
#include "stm32f1xx_hal.h"

uint8_t OLED_GRAM[128][8];

/* Software I2C on PB8(SCL) PB9(SDA) - matching working project pins */

static void OLED_W_SCL(uint8_t BitValue)
{
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_8, BitValue ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

static void OLED_W_SDA(uint8_t BitValue)
{
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_9, BitValue ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

static void OLED_I2C_Start(void)
{
    OLED_W_SDA(1);
    OLED_W_SCL(1);
    OLED_W_SDA(0);
    OLED_W_SCL(0);
}

static void OLED_I2C_Stop(void)
{
    OLED_W_SDA(0);
    OLED_W_SCL(1);
    OLED_W_SDA(1);
}

static void OLED_I2C_SendByte(uint8_t Byte)
{
    uint8_t i;
    for (i = 0; i < 8; i++)
    {
        OLED_W_SDA(!!(Byte & (0x80 >> i)));
        OLED_W_SCL(1);
        OLED_W_SCL(0);
    }
    OLED_W_SCL(1);
    OLED_W_SCL(0);
}

void OLED_WR_Byte(uint8_t dat, uint8_t mode)
{
    OLED_I2C_Start();
    OLED_I2C_SendByte(OLED_ADDRESS);
    if (mode)
        OLED_I2C_SendByte(0x40);
    else
        OLED_I2C_SendByte(0x00);
    OLED_I2C_SendByte(dat);
    OLED_I2C_Stop();
}

void OLED_Refresh(void)
{
    uint8_t i, n;
    for (i = 0; i < 8; i++)
    {
        OLED_WR_Byte(0xb0 + i, OLED_CMD);
        OLED_WR_Byte(0x00, OLED_CMD);
        OLED_WR_Byte(0x10, OLED_CMD);
        OLED_I2C_Start();
        OLED_I2C_SendByte(OLED_ADDRESS);
        OLED_I2C_SendByte(0x40);
        for (n = 0; n < 128; n++)
            OLED_I2C_SendByte(OLED_GRAM[n][i]);
        OLED_I2C_Stop();
    }
}

//void OLED_Clear(void)
//{
//    uint8_t i, n;
//    for (i = 0; i < 8; i++)
//        for (n = 0; n < 128; n++)
//            OLED_GRAM[n][i] = 0;
//    OLED_Refresh();
//}
void OLED_Clear(void)
{
    OLED_ClearBuffer();
    OLED_Refresh();
}
void OLED_DrawPoint(uint8_t x, uint8_t y, uint8_t t)
{
    uint8_t page = y / 8;
    uint8_t bit = 1 << (y % 8);
    if (t) OLED_GRAM[x][page] |= bit;
    else   OLED_GRAM[x][page] &= ~bit;
}

void OLED_ShowChar(uint8_t x, uint8_t y, uint8_t chr, uint8_t size1, uint8_t mode)
{
    uint8_t i, m, temp, size2, chr1;
    uint8_t x0 = x, y0 = y;

    if (size1 == 8) size2 = 6;
    else size2 = (size1 / 8 + ((size1 % 8) ? 1 : 0)) * (size1 / 2);

    chr1 = chr - ' ';

    for (i = 0; i < size2; i++)
    {
        if (size1 == 8)       temp = asc2_0806[chr1][i];
        else if (size1 == 12) temp = asc2_1206[chr1][i];
        else if (size1 == 16) temp = asc2_1608[chr1][i];
        else if (size1 == 24) temp = asc2_2412[chr1][i];
        else return;

        for (m = 0; m < 8; m++)
        {
            if (temp & 0x01) OLED_DrawPoint(x, y, mode);
            else             OLED_DrawPoint(x, y, !mode);
            temp >>= 1;
            y++;
        }
        x++;
        y = y0;
        if ((size1 != 8) && ((x - x0) == size1 / 2))
        {
            x = x0;
            y0 = y0 + 8;
            y = y0;
        }
    }
}

void OLED_ShowString(uint8_t x, uint8_t y, uint8_t *chr, uint8_t size1, uint8_t mode)
{
    while ((*chr >= ' ') && (*chr <= '~'))
    {
        OLED_ShowChar(x, y, *chr, size1, mode);
        if (size1 == 8) x += 6;
        else x += size1 / 2;
        chr++;
    }
}

static uint32_t OLED_Pow(uint8_t m, uint8_t n)
{
    uint32_t result = 1;
    while (n--) result *= m;
    return result;
}

void OLED_ShowNum(uint8_t x, uint8_t y, uint32_t num, uint8_t len, uint8_t size1, uint8_t mode)
{
    uint8_t t, temp, m = 0;
    if (size1 == 8) m = 2;
    for (t = 0; t < len; t++)
    {
        temp = (num / OLED_Pow(10, len - t - 1)) % 10;
        if (temp == 0)
            OLED_ShowChar(x + (size1 / 2 + m) * t, y, '0', size1, mode);
        else
            OLED_ShowChar(x + (size1 / 2 + m) * t, y, temp + '0', size1, mode);
    }
}

void OLED_ShowImage(uint8_t x, uint8_t y, uint8_t width, uint8_t height, const uint8_t *img)
{
    uint8_t i, j;
    uint8_t page = y / 8;
    uint8_t shift = y % 8;

    for (j = 0; j < (height + 7) / 8; j++)
    {
        for (i = 0; i < width; i++)
        {
            if (x + i < 128 && page + j < 8)
                OLED_GRAM[x + i][page + j] |= img[j * width + i] << shift;
            if (shift && x + i < 128 && page + j + 1 < 8)
                OLED_GRAM[x + i][page + j + 1] |= img[j * width + i] >> (8 - shift);
        }
    }
}

void OLED_Init(void)
{
    /* Initialize PB8(SCL) and PB9(SDA) as open-drain output */
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    __HAL_RCC_GPIOB_CLK_ENABLE();
    GPIO_InitStruct.Pin = GPIO_PIN_8 | GPIO_PIN_9;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    OLED_W_SCL(1);
    OLED_W_SDA(1);

    HAL_Delay(100);

    OLED_WR_Byte(0xAE, OLED_CMD); // Display OFF
    OLED_WR_Byte(0xD5, OLED_CMD); // Set display clock div
    OLED_WR_Byte(0x80, OLED_CMD);
    OLED_WR_Byte(0xA8, OLED_CMD); // Set multiplex ratio
    OLED_WR_Byte(0x3F, OLED_CMD);
    OLED_WR_Byte(0xD3, OLED_CMD); // Set display offset
    OLED_WR_Byte(0x00, OLED_CMD);
    OLED_WR_Byte(0x40, OLED_CMD); // Set start line
    OLED_WR_Byte(0xA1, OLED_CMD); // Set segment re-map
    OLED_WR_Byte(0xC8, OLED_CMD); // Set COM output scan direction
    OLED_WR_Byte(0xDA, OLED_CMD); // Set COM pins hardware config
    OLED_WR_Byte(0x12, OLED_CMD);
    OLED_WR_Byte(0x81, OLED_CMD); // Set contrast
    OLED_WR_Byte(0xCF, OLED_CMD);
    OLED_WR_Byte(0xD9, OLED_CMD); // Set pre-charge period
    OLED_WR_Byte(0xF1, OLED_CMD);
    OLED_WR_Byte(0xDB, OLED_CMD); // Set VCOMH deselect level
    OLED_WR_Byte(0x30, OLED_CMD);
    OLED_WR_Byte(0xA4, OLED_CMD); // Entire display ON (resume)
    OLED_WR_Byte(0xA6, OLED_CMD); // Normal display (not inverted)
    OLED_WR_Byte(0x8D, OLED_CMD); // Charge pump
    OLED_WR_Byte(0x14, OLED_CMD);
    OLED_Clear();
    OLED_WR_Byte(0xAF, OLED_CMD); // Display ON
}
void OLED_ClearBuffer(void)
{
    uint8_t i, n;
    for (i = 0; i < 8; i++)
    {
        for (n = 0; n < 128; n++)
        {
            OLED_GRAM[n][i] = 0;
        }
    }
}