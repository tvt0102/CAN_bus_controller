#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "can.h"
#include "mcp2515.h"
#include "freertos/queue.h"
#include "driver/twai.h"
#include "driver/uart.h"
#include "esp_err.h"

#include "esp_timer.h"
#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "esp_intr_alloc.h"
#include "esp_log.h"
#include "esp_task_wdt.h"
#include "../component/MCP2515/process_data.h"

#define PIN_NUM_MISO 19
#define PIN_NUM_MOSI 23
#define PIN_NUM_CLK  18
#define PIN_NUM_CS   33
#define PIN_NUM_INTERRUPT 25

#define UART_NUM UART_NUM_0      // Serial console
#define BUF_SIZE 256

#define RX_GPIO_NUM 4
#define TX_GPIO_NUM 5

#define QUEUE_LENGTH 100

#define TAG "CAN_MODULE"

CAN_FRAME_t can_frame_rx[1];

QueueHandle_t can_msg_queue;

void init_uart() {
    uart_config_t cfg = {
        .baud_rate = 115200,
        .data_bits = UART_DATA_8_BITS,
        .parity    = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE
    };
    uart_set_pin(UART_NUM, 1, 3, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE); // cấu hình chân
    uart_driver_install(UART_NUM, BUF_SIZE , 256, 0, NULL, 0);
    uart_param_config(UART_NUM, &cfg);
}

bool SPI_Init(void)
{
	printf("Hello from SPI_Init!\n\r");
	esp_err_t ret;
	//Configuration for the SPI bus
	spi_bus_config_t bus_cfg={
		.miso_io_num=PIN_NUM_MISO,
		.mosi_io_num=PIN_NUM_MOSI,
		.sclk_io_num=PIN_NUM_CLK,
		.quadwp_io_num=-1,
		.quadhd_io_num=-1,
		.max_transfer_sz = 0 // no limit
	};

	// Define MCP2515 SPI device configuration
	spi_device_interface_config_t dev_cfg = {
		.mode = 0, // (0,0)
		.clock_speed_hz = 4000000, // 4 mhz
		.spics_io_num = PIN_NUM_CS,
		.queue_size = 1024
	};

	// Initialize SPI bus
	ret = spi_bus_initialize(SPI2_HOST, &bus_cfg, SPI_DMA_CH_AUTO);
	ESP_ERROR_CHECK(ret);

    // Add MCP2515 SPI device to the bus
    ret = spi_bus_add_device(SPI2_HOST, &dev_cfg, &MCP2515_Object->spi);
    ESP_ERROR_CHECK(ret);

    return true;
}
uint32_t user_id = 0;

void uart_task(void* arg) {
    uint8_t buf[2]; // chỉ cần 2 byte
    while (true) {
        int len = uart_read_bytes(UART_NUM, buf, 2, pdMS_TO_TICKS(1000)); // đọc 2 byte mỗi lần
        if (len == 2) {
            uint16_t received_id = ((uint16_t)buf[0] << 8) | buf[1];  // Big endian: MSB first
            user_id = received_id;
            ESP_LOGI("UART", "CAN ID moi duoc chon: 0x%03lX", user_id);
        }
    }
}



void receive_task(void *pvParameters) {
    twai_message_t message;
    
    while (1) {
        if (twai_receive(&message, portMAX_DELAY) == ESP_OK) {
            // Đẩy vào queue để xử lý sau
            if (xQueueSend(can_msg_queue, &message, pdMS_TO_TICKS(10)) != pdTRUE) {
                ESP_LOGW(TAG, "Queue full! Dropping CAN message.");
            }
        }
        
    }

    // while (1) {
    //     // twai_status_info_t status;
    //     // twai_get_status_info(&status);
    //     // ESP_LOGI(TAG, "Rx msgs: %ld, Tx msgs: %ld, Rx errors: %ld, Tx errors: %ld", 
    //     //         status.msgs_to_rx, status.msgs_to_tx, 
    //     //         status.rx_error_counter, status.tx_error_counter);
    //     twai_message_t message;
    //     if (twai_receive(&message, portMAX_DELAY) == ESP_OK) {
    //         printf("Received CAN frame from the bus:\n");
    //         printf("  ID: 0x%03lX\n", message.identifier);
    //         printf("  DLC: %d\n", message.data_length_code);
    //         printf("  Data: ");
    //         for (int i = 0; i < message.data_length_code; i++) {
    //             printf("%02X ", message.data[i]);
    //         }
    //         printf("\n");
    //         can_frame_rx[0]->can_id = message.identifier;
    //         can_frame_rx[0]->can_dlc = message.data_length_code;
    //         for (int i = 0; i < message.data_length_code; i++) {
    //                 can_frame_rx[0]->data[i] = message.data[i];
    //         }
    //         if(MCP2515_sendMessageAfterCtrlCheck(can_frame_rx[0]) == ERROR_OK){
    //             ESP_LOGI(TAG, "Successfully sent message to display.");
    //         }
    //         else{
    //             ESP_LOGE(TAG, "Couldn't send message.");
    //         }    
    //     }
    // }
}
twai_message_t latest_message;
bool has_new_data = false;
SemaphoreHandle_t data_mutex;

void can_process_task(void *pvParameters) {
    twai_message_t message;

    while (1) {
        if (xQueueReceive(can_msg_queue, &message, portMAX_DELAY) == pdTRUE) {
            if (message.identifier == user_id) {
                xSemaphoreTake(data_mutex, portMAX_DELAY);
                latest_message = message;
                has_new_data = true;
                xSemaphoreGive(data_mutex);
            }
        }
    }
}

uint8_t previous_data[8] = {0}; // Giữ dữ liệu CAN trước đó để so sánh
void print_task(void *pvParameters) {
    TickType_t last_time = xTaskGetTickCount();

    while (1) {
        vTaskDelayUntil(&last_time, pdMS_TO_TICKS(1000));

        xSemaphoreTake(data_mutex, portMAX_DELAY);
        if (has_new_data) {
            printf("\n[CAN ID 0x%03lX] DLC: %d, Data: ", latest_message.identifier, latest_message.data_length_code);
            for (int i = 0; i < latest_message.data_length_code; i++) {
                printf("%02X ", latest_message.data[i]);
            }
            printf("\n");

            // So sánh dữ liệu mới với dữ liệu cũ
            printf("Bit thay doi: ");
            bool has_change = false;
            for (int byte = 0; byte < 8; byte++) {
                uint8_t diff = previous_data[byte] ^ latest_message.data[byte]; // XOR để tìm sự khác biệt
                for (int bit = 0; bit < 8; bit++) {
                    if ((diff >> (7 - bit)) & 0x01) {
                        int bit_index = byte * 8 + bit;
                        uint8_t new_val = (latest_message.data[byte] >> (7 - bit)) & 0x01;
                        printf("bit[%d] = %d; ", bit_index, new_val);
                        has_change = true;
                    }
                }
            }
            // if (!has_change) {
            //     printf("Không có bit thay đổi.");
            // }
            printf("\n");

            // Gọi phân tích nội dung
            if(latest_message.data_length_code == 8)
                control_data(latest_message.identifier, latest_message.data);

            // Cập nhật previous_data
            memcpy(previous_data, latest_message.data, 8);

            has_new_data = false;
        }
        xSemaphoreGive(data_mutex);
    }
}


// void print_task(void *pvParameters) {
//     TickType_t last_time = xTaskGetTickCount();

//     while (1) {
//         vTaskDelayUntil(&last_time, pdMS_TO_TICKS(1000));

//         xSemaphoreTake(data_mutex, portMAX_DELAY);
//         if (has_new_data) {
//             printf("\n[CAN ID 0x%03lX] DLC: %d, Data: ", latest_message.identifier, latest_message.data_length_code);
//             for (int i = 0; i < latest_message.data_length_code; i++) {
//                 printf("%02X ", latest_message.data[i]);
//             }
//             printf("\n");
//             if(latest_message.data_length_code == 8)
//             control_data(latest_message.identifier, latest_message.data);
//             has_new_data = false;
//         }
//         xSemaphoreGive(data_mutex);
//     }
// }


void insert_signal_be(uint8_t *data, uint8_t start_bit, uint8_t length, uint32_t value) {
    for (int i = 0; i < length; i++) {
        uint8_t bit_index = start_bit + i;
        uint8_t byte_index = bit_index / 8;
        uint8_t bit_in_byte = 7 - (bit_index % 8); // Big endian

        uint8_t bit_val = (value >> (length - 1 - i)) & 0x01;

        if (bit_val)
            data[byte_index] |= (1 << bit_in_byte);
        else
            data[byte_index] &= ~(1 << bit_in_byte);
    }
}

volatile int gear_value = 1;

void gear_change_task(void *pvParameters) {
    while (1) {
        for (int i = 1; i <= 4; i++) {
            gear_value = i;
            ESP_LOGI(TAG, "Gear changed to %d", gear_value);
            vTaskDelay(pdMS_TO_TICKS(2500)); // Thay đổi mỗi 2.5 giây
        }
    }
}

void send_task(void *pvParameters) {
    can_frame_rx[0]->can_id = (0x162);
	can_frame_rx[0]->can_dlc = 8;
	// can_frame_rx[0]->data[0] = 0x3C;
	// can_frame_rx[0]->data[1] = 0x01;
	// can_frame_rx[0]->data[2] = 0b10100110;
	// can_frame_rx[0]->data[3] = 0b00010110;
	// can_frame_rx[0]->data[4] = 0b11000000;
	// can_frame_rx[0]->data[5] = 0b00101010;
	// can_frame_rx[0]->data[6] = 0xFF;
	// can_frame_rx[0]->data[7] = 0x00;
    printf("can_frame_rx[0]->can_id = %lx\n", can_frame_rx[0]->can_id);
    printf("can_frame_rx[0]->can_dlc = %d\n", can_frame_rx[0]->can_dlc);
    // for(int i = 0; i < 8; i++){
    //     printf("can_frame_rx[0]->data[%d] = %x\n", i, can_frame_rx[0]->data[i]);
    // }
	
	while(1){
        memset(can_frame_rx[0]->data, 0, 8); // Clear frame
        insert_signal_be(can_frame_rx[0]->data, 19, 3, gear_value); // Ghi giá trị gear

        // Gửi frame
        if (MCP2515_sendMessageAfterCtrlCheck(can_frame_rx[0]) == ERROR_OK) {
            ESP_LOGI(TAG, "Sent GEAR = %d", gear_value);
        } else {
            ESP_LOGE(TAG, "Send failed");
        }

        vTaskDelay(pdMS_TO_TICKS(20)); // Gửi mỗi 20ms
	}
}

void app_main(void)
{
        printf("Hello from app_main!\n");

     // 1. config
    twai_general_config_t gcfg = TWAI_GENERAL_CONFIG_DEFAULT(TX_GPIO_NUM, RX_GPIO_NUM, TWAI_MODE_NORMAL);
    twai_timing_config_t tcfg = TWAI_TIMING_CONFIG_500KBITS();
    twai_filter_config_t fcfg = TWAI_FILTER_CONFIG_ACCEPT_ALL();
    
    // 2. init
    ESP_ERROR_CHECK(twai_driver_install(&gcfg, &tcfg, &fcfg));
    ESP_ERROR_CHECK(twai_start());

    can_msg_queue = xQueueCreate(QUEUE_LENGTH, sizeof(twai_message_t));
    data_mutex = xSemaphoreCreateMutex();

    init_uart();    
	MCP2515_init();
	SPI_Init();
	MCP2515_reset();
	MCP2515_setBitrate(CAN_500KBPS, MCP_16MHZ);
	MCP2515_setNormalMode();
 
	// xTaskCreate(send_task, "send_task", 2*1024, NULL, 1, NULL);
    // xTaskCreate(gear_change_task, "gear_change_task", 2048, NULL, 4, NULL);

    xTaskCreate(can_process_task, "can_process_task", 2*1024, NULL, 9, NULL);
    xTaskCreate(receive_task, "receive_task", 4*1024, NULL, 10, NULL);
    xTaskCreate(uart_task, "uart", 2048, xTaskGetCurrentTaskHandle(), 6, NULL);
    xTaskCreate(print_task, "print", 2048, NULL, 6, NULL);
    
}