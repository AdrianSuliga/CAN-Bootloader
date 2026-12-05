#ifndef __CAN_UTILS_H
#define __CAN_UTILS_H

#include <zephyr/device.h>

// Max payload size of standard CAN frame
#define CAN_FRAME_MAX_PAYLOAD 8

// Timeout for accessing CAN TX mailbox
#define CAN_TX_MAILBOX_TIMEOUT 5

// Timeout waiting for CAN control message back
#define CAN_CTRL_MSG_TIMEOUT 10

// Accept frame with any ID
#define CAN_FILTER_MASK 0x0

// No flags, CAN working with standard 11-bit id frames
#define CAN_FILTER_FLAGS 0x0
#define CAN_FRAME_FLAGS  0x0

// Command messages used in payload of
// bootloader control messages
#define BOOTLOADER_COMMAND_START    0
#define BOOTLOADER_COMMAND_SETUP    1
#define BOOTLOADER_COMMAND_PING     2
#define BOOTLOADER_COMMAND_PINGPONG 3
#define BOOTLOADER_COMMAND_FINISH   4
#define BOOTLOADER_COMMAND_ACK      5
#define BOOTLOADER_COMMAND_ABORT    6

// Configure CAN filter and start CAN
int setup_can_device();

// Send given number of bytes from data in CAN frame
int send_can_frame(int id, uint8_t *data, size_t size);

// Send control frame to node
int send_control_frame(int ctrl_frame_id, uint8_t command, uint32_t *crc);

// Send control frame to node and wait for control frame back
int send_wait_control_frame(int ctrl_frame_id, uint8_t command, uint32_t *crc);

#endif /* __CAN_UTILS_H */
