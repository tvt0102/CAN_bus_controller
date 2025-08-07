#include "process_data.h"
#include "mcp2515.h"

const char* gear_position_to_str(uint8_t val) {
    switch (val) {
        case 1: return "P";
        case 2: return "R";
        case 3: return "N";
        case 4: return "D";
        default: return "Invalid";
    }
}
uint32_t extract_signal_be(uint8_t *data, uint8_t start_bit, uint8_t length) {
    uint32_t result = 0;
    for (int i = 0; i < length; ++i) {
        uint8_t bit_index = start_bit + i;
        uint8_t byte_index = bit_index / 8;
        uint8_t bit_in_byte = 7 - (bit_index % 8); // Big endian!

        uint8_t bit = (data[byte_index] >> bit_in_byte) & 0x01;
        result = (result << 1) | bit;
    }
    return result;
}
void control_data(uint32_t can_id, uint8_t *data)
{
    CAN_FRAME_t can_frame_rx[1];
    switch (can_id)
    {
    case CAR_VEHICLE_SPEED_ID:
        {
            // printf("\nID: 0x%03lX\n", can_id);
            // for (int i = 0; i < 8; i++) {
            //     printf("%02X ", data[i]);
            // }
            uint16_t speed_raw = extract_signal_be(data, CAR_VEHICLE_SPEED_DATA_START_BIT, CAR_VEHICLE_SPEED_DATA_LENGTH);
            float speed_kph = speed_raw * CAR_VEHICLE_SPEED_FACTOR;
            printf("Vehicle Speed: %.2f km/h (raw: %d)\n", speed_kph, speed_raw);
            break;
        }
    case CAR_GEAR_INF_ID:
        {
            // printf("\nID: 0x%03lX\n", can_id);
            // for (int i = 0; i < 8; i++) {
            //     printf("%02X ", data[i]);
            // }
            // printf("\n");
            uint8_t gear_bits = extract_signal_be(data, CAR_GEAR_INF_DATA_START_BIT, CAR_GEAR_INF_DATA_LENGTH);
            can_frame_rx[0]->can_id = ODO_GEAR_INF_ID;
            can_frame_rx[0]->can_dlc = CAN_DATA_SIZE;
            for(int i=0; i<8; i++){
                can_frame_rx[0]->data[i] = 0;
            }
            can_frame_rx[0]->data[1] = 5-gear_bits;
            // if(MCP2515_sendMessageAfterCtrlCheck(can_frame_rx[0]) == ERROR_OK){
            //     ESP_LOGI(__func__, "Successfully sent message.");
            // }
            // else{
            //     ESP_LOGE(__func__, "Couldn't send message.");
            // }
            printf("Gear Position: %s (raw: %d)\n", gear_position_to_str(gear_bits), gear_bits);
            break;
        }

    case CAR_SOC_ID:
        {
            // printf("\nID: 0x%03lX\n", can_id);
            // for (int i = 0; i < 8; i++) {
            //     printf("%02X ", data[i]);
            // }
            // printf("\n");
            uint16_t soc_raw = extract_signal_be(data, CAR_SOC_DATA_START_BIT, CAR_SOC_DATA_LENGTH);
            float soc_percent = soc_raw * 0.1f;
            printf("SOC: %.1f%% (raw: %d)\n", soc_percent, soc_raw);
            break;
        }
    case CAR_ODO_ID:
        {
            // printf("\nID: 0x%03lX\n", can_id);
            // for (int i = 0; i < 8; i++) {
            //     printf("%02X ", data[i]);
            // }
            // printf("\n");
            // Đọc 24 bit từ bit 23 (Big Endian)
            uint32_t odo_raw = extract_signal_be(data, 23, 24);
            float odo_km = odo_raw * 0.1f;

            printf("Odometer: %.1f km (raw: %lu)\n", odo_km, odo_raw);
            break;
        }
    case CAR_TIME_ID:
        {
            // printf("\nID: 0x%03lX\n", can_id);
            // for (int i = 0; i < 8; i++) {
            //     printf("%02X ", data[i]);
            // }
            // printf("\n");
            uint8_t minute = extract_signal_be(data, CAR_TIME_MINUTE_START_BIT, CAR_TIME_MINUTE_LENGTH);
            uint8_t hour   = extract_signal_be(data, CAR_TIME_HOUR_START_BIT, CAR_TIME_HOUR_LENGTH);
            uint8_t day    = extract_signal_be(data, CAR_TIME_DAY_START_BIT, CAR_TIME_DAY_LENGTH);
            uint8_t month  = extract_signal_be(data, CAR_TIME_MONTH_START_BIT, CAR_TIME_MONTH_LENGTH);

            printf("Time Info: %02d:%02d, Date: %02d/%02d\n", hour, minute, day, month);
            break;
        }
    case CAR_BATT_TEMP_ID:
        {
            // printf("\nID: 0x%03lX\n", can_id);
            // for (int i = 0; i < 8; i++) {
            //     printf("%02X ", data[i]);
            // }
            // printf("\n");
            uint8_t raw_temp = extract_signal_be(data, CAR_BATT_TEMP_START_BIT, CAR_BATT_TEMP_LENGTH);
            int temp_c = (int)raw_temp + CAR_BATT_TEMP_OFFSET;

            printf("Battery Temperature: %d°C (raw: 0x%02X)\n", temp_c, raw_temp);
            break;
        }
    case CAR_DOOR_ID:
        {
            // printf("\nID: 0x%03lX\n", can_id);
            // for (int i = 0; i < 8; i++) {
            //     printf("%02X ", data[i]);
            // }
            // printf("\n");
            uint8_t door1 = extract_signal_be(data, CAR_DRIVER_DOOR_START_BIT, CAR_DOOR_DATA_LENGTH);
            uint8_t door2 = extract_signal_be(data, CAR_CODRIVER_DOOR_START_BIT, CAR_DOOR_DATA_LENGTH);
            uint8_t door3 = extract_signal_be(data, CAR_REAR_LEFT_START_BIT, CAR_REAR_LEFT_DATA_LENGTH);
            uint8_t door4 = extract_signal_be(data, CAR_REAR_RIGHT_START_BIT, CAR_DOOR_DATA_LENGTH);
            uint8_t trunk = extract_signal_be(data, CAR_TRUNK_START_BIT, CAR_TRUNK_DATA_LENGTH);

            const char* door_status[]  = {"DoorClosed", "DoorAjar", "Reserved", "Signal Invalid"};
            const char* trunk_status[] = {"TrunkClosed", "TrunkAjar"};

            printf("Driver: %s, CoDriver: %s, Rear left: %s, Rear right: %s, Trunk: %s\n",
                door_status[door1], door_status[door2], door_status[door3], door_status[door4],
                trunk_status[trunk]);

            break;
        }
    case CAR_LIGHT_SIGNAL_ID:
        {
            // printf("\nID: 0x%03lX\n", can_id);
            // for (int i = 0; i < 8; i++) {
            //     printf("%02X ", data[i]);
            // }
            // printf("\n");

            // Các tín hiệu nằm ở byte 2 = data[2]
            uint8_t byte2 = data[2];

            uint8_t high_beam  = (byte2 >> 6) & 0x03; // bit 7-6
            uint8_t low_beam   = (byte2 >> 4) & 0x03; // bit 5-4
            uint8_t position   = (byte2 >> 2) & 0x03; // bit 3-2
            uint8_t turn_light = (byte2 >> 0) & 0x03; // bit 1-0

            const char* signal_state[4] = {"OFF", "ON", "Fault", "Signal Invalid"};
            const char* turn_state[4]   = {"OFF", "Left", "Right", "Both"};

            printf("High Beam:  %s\n", signal_state[high_beam]);
            printf("Low Beam:   %s\n", signal_state[low_beam]);
            printf("Position:   %s\n", signal_state[position]);
            printf("Turn Light: %s\n", turn_state[turn_light]);

            break;
        }
    case CAR_REMOTE_KEY_ID:
        {
            // printf("\nID: 0x%03lX\n", can_id);
            // for (int i = 0; i < 8; i++) {
            //     printf("%02X ", data[i]);
            // }
            // printf("\n");

            uint8_t unlock   = extract_signal_be(data, CAR_REMOTE_UNLOCK_START_BIT, CAR_REMOTE_UNLOCK_LENGTH);
            uint8_t lock     = extract_signal_be(data, CAR_REMOTE_LOCK_START_BIT, CAR_REMOTE_LOCK_LENGTH);
            uint8_t find_car = extract_signal_be(data, CAR_REMOTE_SEARCH_START_BIT, CAR_REMOTE_SEARCH_LENGTH);
            uint8_t win_up   = extract_signal_be(data, CAR_REMOTE_WIN_UP_START_BIT, CAR_REMOTE_WIN_UP_LENGTH);
            uint8_t win_down = extract_signal_be(data, CAR_REMOTE_WIN_DOWN_START_BIT, CAR_REMOTE_WIN_DOWN_LENGTH);

            const char* req_status[] = {"No Request", "Request", "Reserved", "Invalid"};

            printf("Remote Unlock:   %s\n", req_status[unlock]);
            printf("Remote Lock:     %s\n", req_status[lock]);
            printf("Find Car:        %s\n", req_status[find_car]);
            printf("Window Up:       %s\n", req_status[win_up]);
            printf("Window Down:     %s\n", req_status[win_down]);
            break;
        }
    case CAR_UI_BRIGHTNESS_ID:
        {
            // printf("\nID: 0x%03lX\n", can_id);
            // for (int i = 0; i < 8; i++) {
            //     printf("%02X ", data[i]);
            // }
            // printf("\n");

            uint16_t raw_brightness = extract_signal_be(data, CAR_UI_BRIGHTNESS_START_BIT, CAR_UI_BRIGHTNESS_LENGTH);
            float brightness = raw_brightness * CAR_UI_BRIGHTNESS_FACTOR + CAR_UI_BRIGHTNESS_OFFSET;

            printf("UI Brightness: %.1f%% (raw: %d)\n", brightness, raw_brightness);
            break;
        }
    
    default:
        break;
    }
}

