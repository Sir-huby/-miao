#include "dht11.h"

static void delay_us(uint32_t us)
{
    uint32_t start = DWT->CYCCNT;
    uint32_t ticks = us * (SystemCoreClock / 1000000);
    while ((DWT->CYCCNT - start) < ticks);
}

static void DHT11_DQ_OUT(uint8_t val)
{
    if (val)
        DHT11_PORT->BSRR = (1 << DHT11_PIN);
    else
        DHT11_PORT->BRR = (1 << DHT11_PIN);
}

static uint8_t DHT11_DQ_IN(void)
{
    return (DHT11_PORT->IDR >> DHT11_PIN) & 1;
}

static void DHT11_EnableDWT(void)
{
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0;
    DWT->CTRL  |= DWT_CTRL_CYCCNTENA_Msk;
}

void DHT11_Rst(void)
{
    DHT11_DQ_OUT(0);
    HAL_Delay(20);
    DHT11_DQ_OUT(1);
    delay_us(30);
}

uint8_t DHT11_Check(void)
{
    uint8_t retry = 0;
    while (DHT11_DQ_IN() && retry < 100) { retry++; delay_us(1); }
    if (retry >= 100) return 1;
    retry = 0;
    while (!DHT11_DQ_IN() && retry < 100) { retry++; delay_us(1); }
    if (retry >= 100) return 1;
    return 0;
}

uint8_t DHT11_Read_Bit(void)
{
    uint8_t retry = 0;
    while (DHT11_DQ_IN() && retry < 100) { retry++; delay_us(1); }
    retry = 0;
    while (!DHT11_DQ_IN() && retry < 100) { retry++; delay_us(1); }
    delay_us(40);
    return DHT11_DQ_IN();
}

uint8_t DHT11_Read_Byte(void)
{
    uint8_t i, dat = 0;
    for (i = 0; i < 8; i++) {
        dat <<= 1;
        dat |= DHT11_Read_Bit();
    }
    return dat;
}

uint8_t DHT11_Init(void)
{
    DHT11_EnableDWT();
    DHT11_Rst();
    return DHT11_Check();
}

uint8_t DHT11_Read_Data(uint8_t *temp, uint8_t *humi)
{
    uint8_t buf[5];
    uint8_t i;
    DHT11_Rst();
    if (DHT11_Check() == 0) {
        for (i = 0; i < 5; i++) {
            buf[i] = DHT11_Read_Byte();
        }
        if ((buf[0] + buf[1] + buf[2] + buf[3]) == buf[4]) {
            *humi = buf[0];
            *temp = buf[2];
            return 0;
        }
    }
    return 1;
}
