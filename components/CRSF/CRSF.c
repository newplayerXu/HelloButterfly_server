#include <stdio.h>
#include "CRSF.h"
#include "byteswap.h"

#define RX_BUF_SIZE 1024    //UART buffer size

// CRC8 lookup table (poly 0xd5)
static uint8_t crc8_table[256] = {0};

void generate_CRC(uint8_t poly)
{
    for (int idx=0; idx<256; ++idx)
    {
        uint8_t crc = idx;
        for (int shift=0; shift<8; ++shift)
        {
            crc = (crc << 1) ^ ((crc & 0x80) ? poly : 0);
        }
        crc8_table[idx] = crc & 0xff;
    }
}

// Function to calculate CRC8 checksum
uint8_t crc8(const uint8_t *data, uint8_t len) {
    uint8_t crc = 0;
    while (len--)
    {
        crc = crc8_table[crc ^ *data++];
    }

    return crc;
}

void crsf_decode_channels(const uint8_t *p, crsf_channels_t *ch)
{
    // CRSF: 16 channels × 11 bits = 176 bits = 22 bytes
    ch->ch1  = ((p[0]    | p[1]<<8)                 ) & 0x7FF;
    ch->ch2  = ((p[1]>>3 | p[2]<<5)                 ) & 0x7FF;
    ch->ch3  = ((p[2]>>6 | p[3]<<2 | p[4]<<10)      ) & 0x7FF;
    ch->ch4  = ((p[4]>>1 | p[5]<<7)                 ) & 0x7FF;
    ch->ch5  = ((p[5]>>4 | p[6]<<4)                 ) & 0x7FF;
    ch->ch6  = ((p[6]>>7 | p[7]<<1 | p[8]<<9)       ) & 0x7FF;
    ch->ch7  = ((p[8]>>2 | p[9]<<6)                 ) & 0x7FF;
    ch->ch8  = ((p[9]>>5 | p[10]<<3)                ) & 0x7FF;
    ch->ch9  = ((p[11]   | p[12]<<8)                ) & 0x7FF;
    ch->ch10 = ((p[12]>>3| p[13]<<5)                ) & 0x7FF;
    ch->ch11 = ((p[13]>>6| p[14]<<2 | p[15]<<10)    ) & 0x7FF;
    ch->ch12 = ((p[15]>>1| p[16]<<7)                ) & 0x7FF;
    ch->ch13 = ((p[16]>>4| p[17]<<4)                ) & 0x7FF;
    ch->ch14 = ((p[17]>>7| p[18]<<1 | p[19]<<9)     ) & 0x7FF;
    ch->ch15 = ((p[19]>>2| p[20]<<6)                ) & 0x7FF;
    ch->ch16 = ((p[20]>>5| p[21]<<3)                ) & 0x7FF;
}


SemaphoreHandle_t xMutex;

static int uart_num = 1;
static QueueHandle_t uart_queue;
crsf_channels_t received_channels = {0};
crsf_battery_t received_battery = {0};


// static void rx_task(void *arg)
// {
//     uart_event_t event;
//     uint8_t* dtmp = (uint8_t*) malloc(RX_BUF_SIZE);
//     for (;;) {
//         //Waiting for UART event.
//         if (xQueueReceive(uart_queue, (void *)&event, (TickType_t)portMAX_DELAY)) {
//             bzero(dtmp, RX_BUF_SIZE);
//             if (event.type == UART_DATA ) {
//                 //ESP_LOGI(TAG, "[UART DATA]: %d", event.size);
//                 uart_read_bytes(uart_num, dtmp, event.size, portMAX_DELAY);

//                 //extract length and type
//                 uint8_t type = dtmp[2];
//                 uint8_t length = dtmp[1];
//                 uint8_t dest = dtmp[0];

//                 //read the rest of the frame
//                 uint8_t payload_length = length - 2;
//                 uint8_t payload[payload_length];

//                 for (int i = 0; i < payload_length; i++) {
//                     payload[i] = dtmp[i+3];
//                 }

//                 if (type == CRSF_TYPE_CHANNELS) {
                    
//                     xSemaphoreTake(xMutex, portMAX_DELAY);
//                     received_channels = *(crsf_channels_t*)payload;
//                     xSemaphoreGive(xMutex);

//                 }
//             }
//         }
//     }
//     free(dtmp);
//     dtmp = NULL;
//     vTaskDelete(NULL);
// }

#define CRSF_ADDR_RC      0xEE
#define CRSF_LEN_CHANNELS 0x18
#define CRSF_TYPE_CHANNELS 0x16
#define CRSF_FRAME_TOTAL  (CRSF_LEN_CHANNELS + 2) // 26
#define CRSF_PAYLOAD_LEN  (CRSF_LEN_CHANNELS - 2) // 22

static void rx_task(void *arg)
{
    uart_event_t event;
    uint8_t *dtmp = (uint8_t *)malloc(RX_BUF_SIZE);
    if (!dtmp) {
        vTaskDelete(NULL);
        return;
    }

    static uint8_t stream[RX_BUF_SIZE * 2];
    static int stream_len = 0;

    for (;;) {
        if (!xQueueReceive(uart_queue, (void *)&event, portMAX_DELAY)) {
            continue;
        }

        if (event.type != UART_DATA) {
            if (event.type == UART_FIFO_OVF || event.type == UART_BUFFER_FULL) {
                uart_flush_input(uart_num);
                xQueueReset(uart_queue);
                stream_len = 0;
            }
            continue;
        }

        int rd = uart_read_bytes(uart_num, dtmp, event.size, portMAX_DELAY);
        if (rd <= 0) continue;

        if (stream_len + rd > (int)sizeof(stream)) {
            stream_len = 0; // 防止溢出，重同步
        }
        memcpy(&stream[stream_len], dtmp, rd);
        stream_len += rd;

        int i = 0;
        while (i + CRSF_FRAME_TOTAL <= stream_len) {
            // 同步帧头: EE 18 16
            if (stream[i] != CRSF_ADDR_RC ||
                stream[i + 1] != CRSF_LEN_CHANNELS ||
                stream[i + 2] != CRSF_TYPE_CHANNELS) {
                i++;
                continue;
            }

            uint8_t crc_rx = stream[i + CRSF_FRAME_TOTAL - 1];
            uint8_t crc_calc = crc8(&stream[i + 2], CRSF_LEN_CHANNELS - 1); // type+payload

            if (crc_rx == crc_calc) {
                xSemaphoreTake(xMutex, portMAX_DELAY);
                crsf_decode_channels(&stream[i + 3], &received_channels);
                // ESP_LOGI(TAG, "ch1=%u ch2=%u ch3=%u ch4=%u", 
                // received_channels.ch1, received_channels.ch2, 
                // received_channels.ch3, received_channels.ch4);
                xSemaphoreGive(xMutex);
                i += CRSF_FRAME_TOTAL;
            } else {
                i++; // CRC失败，继续找下一个可能帧头
            }
        }

        if (i > 0) {
            memmove(stream, &stream[i], stream_len - i);
            stream_len -= i;
        }
    }

    // 不可达
    free(dtmp);
    vTaskDelete(NULL);
}

void CRSF_init(crsf_config_t *config)
{

    generate_CRC(0xd5);

    uart_num = config->uart_num;

    //begin uart communication with RX
    uart_config_t uart_config = {
        .baud_rate = 420000,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE
        
    };
    uart_param_config(config->uart_num, &uart_config);
    uart_set_pin(uart_num, config->tx_pin, config->rx_pin, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);

    // 若硬件链路是反相CRSF，打开这一行测试
    uart_set_line_inverse(uart_num, UART_SIGNAL_RXD_INV);

    // Install UART driver
    ESP_ERROR_CHECK(uart_driver_install(uart_num, RX_BUF_SIZE, RX_BUF_SIZE, 10, &uart_queue, 0));

    //create semaphore
    xMutex = xSemaphoreCreateMutex();
    //create task
    xTaskCreate(rx_task, "uart_rx_task", 1024*4, NULL, configMAX_PRIORITIES-1, NULL);
    
}

//receive uart data frame
void CRSF_receive_channels(crsf_channels_t *channels)
{
    xSemaphoreTake(xMutex, portMAX_DELAY);
    *channels = received_channels;
    xSemaphoreGive(xMutex);
}