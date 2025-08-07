#ifndef PROCESS_DATA_H
#define PROCESS_DATA_H

#include <stdint.h>
#include <stdio.h>
#include "esp_err.h"
#include "esp_log.h"

#define CAN_DATA_SIZE 8

#define CAR_VEHICLE_SPEED_ID 0x125
#define CAR_VEHICLE_SPEED_DATA_START_BIT 23
#define CAR_VEHICLE_SPEED_DATA_LENGTH 13
#define CAR_VEHICLE_SPEED_FACTOR 0.05625 
#define ODO_VEHICLE_SPEED_ID 0x100

#define CAR_GEAR_INF_ID 0x162
#define CAR_GEAR_INF_DATA_START_BIT 19
#define CAR_GEAR_INF_DATA_LENGTH 3
#define ODO_GEAR_INF_ID 0x100

#define CAR_SOC_ID 0x215
#define CAR_SOC_DATA_START_BIT 25
#define CAR_SOC_DATA_LENGTH 10
#define ODO_SOC_ID 0x101

#define CAR_ODO_ID 0x3f1
#define ODO_ODO_ID 0x101
#define CAR_ODO_DATA_START_BIT 23
#define CAR_ODO_DATA_LENGTH 24

#define CAR_TIME_ID 0x29E
#define ODO_TIME_ID 0x103
#define CAR_TIME_MINUTE_START_BIT 13
#define CAR_TIME_MINUTE_LENGTH 6

#define CAR_TIME_HOUR_START_BIT 20
#define CAR_TIME_HOUR_LENGTH 5

#define CAR_TIME_DAY_START_BIT 28
#define CAR_TIME_DAY_LENGTH 5

#define CAR_TIME_MONTH_START_BIT 35
#define CAR_TIME_MONTH_LENGTH 4

#define ODO_BATT_TEMP_ID 0x103
#define CAR_BATT_TEMP_ID 0x10A
#define CAR_BATT_TEMP_START_BIT 39
#define CAR_BATT_TEMP_LENGTH 8
#define CAR_BATT_TEMP_OFFSET -40

#define CAR_DOOR_ID 0x4D4
#define ODO_DOOR_ID 0x100
#define CAR_DRIVER_DOOR_START_BIT 3
#define CAR_CODRIVER_DOOR_START_BIT 5
#define CAR_REAR_LEFT_START_BIT 1
#define CAR_REAR_LEFT_DATA_LENGTH 1
#define CAR_REAR_RIGHT_START_BIT 30
#define CAR_TRUNK_START_BIT 6
#define CAR_DOOR_DATA_LENGTH 1
#define CAR_TRUNK_DATA_LENGTH 1


#define CAR_LIGHT_SIGNAL_ID 0x106

// Remote Key Signal ID
#define CAR_REMOTE_KEY_ID 0x2F1

// Unlock vehicle
#define CAR_REMOTE_UNLOCK_START_BIT 7
#define CAR_REMOTE_UNLOCK_LENGTH    2

// Lock vehicle
#define CAR_REMOTE_LOCK_START_BIT   5
#define CAR_REMOTE_LOCK_LENGTH      2

// Search for car
#define CAR_REMOTE_SEARCH_START_BIT 3
#define CAR_REMOTE_SEARCH_LENGTH    2

// One-key window up
#define CAR_REMOTE_WIN_UP_START_BIT 13
#define CAR_REMOTE_WIN_UP_LENGTH    2

// One-click window down
#define CAR_REMOTE_WIN_DOWN_START_BIT 11
#define CAR_REMOTE_WIN_DOWN_LENGTH    2

// UI Brightness Data
#define CAR_UI_BRIGHTNESS_ID        0x3C7
#define CAR_UI_BRIGHTNESS_START_BIT 7
#define CAR_UI_BRIGHTNESS_LENGTH    8
#define CAR_UI_BRIGHTNESS_FACTOR    0.4f
#define CAR_UI_BRIGHTNESS_OFFSET    0

const char* gear_position_to_str(uint8_t val); 
uint32_t extract_signal_be(uint8_t *data, uint8_t start_bit, uint8_t length);
void control_data(uint32_t can_id, uint8_t *data);

#endif