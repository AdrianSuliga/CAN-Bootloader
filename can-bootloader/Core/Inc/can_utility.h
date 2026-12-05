#ifndef __CAN_UTILITY_H
#define __CAN_UTILITY_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f7xx_hal.h"

// Default timeout for transmitting CAN
// frame, in ms.
#define CAN_MAILBOX_TX_DEFAULT_TIMEOUT 100

// CAN frame ID for frames indicating all
// fragments of user applications were sent.
// Has to be set during compilation via -DCTRL_FRAME_ID=
#define CAN_FRAME_BOOTLOADER_CTRL_ID SYSBUILD_CAN_CTRL_FRAME_ID

// CAN frame ID for frames containing
// new user application fragments.
// Has to be set during compilation via -DFIRMWARE_FRAME_ID=
#define CAN_FRAME_FIRMWARE_FRAGMENT_ID SYSBUILD_CAN_FIRMWARE_FRAME_ID

// Command messages used in payload of
// bootloader control messages
#define BOOTLOADER_COMMAND_START    0
#define BOOTLOADER_COMMAND_SETUP    1
#define BOOTLOADER_COMMAND_PING     2
#define BOOTLOADER_COMMAND_PINGPONG 3
#define BOOTLOADER_COMMAND_FINISH   4
#define BOOTLOADER_COMMAND_ACK      5
#define BOOTLOADER_COMMAND_ABORT    6

// Size of buffer for user application.
#define CAN_RX_BUFFER_SIZE 8192U

// Declared in can_utility.h, defined in can_utility.c
// Buffer for new user application
extern volatile uint8_t can_rx_buffer[CAN_RX_BUFFER_SIZE];

// Declared in can_utility.h, defined in can_utility.c
// Number of bytes of the received app that have been written to flash memory.
extern volatile uint32_t flash_new_app_offset;

// Declared in can_utility.h, defined in can_utility.c
// Indicate that new user application is ready
extern volatile int app_ready;

// Declared in can_utility.h, defined in can_utility.c
// Indicate that error occured and abort is needed
extern volatile int abort_required;

// Declared in can_utility.h, defined in can_utility.c
// Indicate whether bootloader setup was requested or not.
extern volatile int setup_request;

// Declared in can_utility.h, defined in can_utility.c
// Indicate whether old user application was erased or not.
extern volatile int slot_erased;

// Declared in can_utility.h, defined in can_utility.c
// Indicate whether bootloader has to send ACK control frame
extern volatile int ack_required;

// Callback for receiving new CAN frame
void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *hcan);

// Function to send control message with ACK command via CAN
HAL_StatusTypeDef CAN_Send_ControlFrame(CAN_HandleTypeDef *hcan, uint32_t timeout_ms);

#ifdef __cplusplus
}
#endif

#endif /* __CAN_UTILITY_H */
