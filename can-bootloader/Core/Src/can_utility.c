#include "can_utility.h"
#include "crc_utility.h"
#include "flash_utility.h"
#include "boot_utility.h"
#include "stm32f7xx_hal.h"
#include "string.h"
#include "main.h"

_Alignas(uint32_t) volatile uint8_t can_rx_buffer[CAN_RX_BUFFER_SIZE] = { 0x0 };

// Offsets for writing operations
static volatile uint32_t can_rx_buffer_offset = 0;
volatile uint32_t flash_new_app_offset        = 0;

// Flags for bootloader control
volatile int setup_request   = 0;
volatile int slot_erased     = 0;
volatile int abort_required  = 0;
volatile int app_ready       = 0;
volatile int ack_required    = 0;

static HAL_StatusTypeDef CAN_Write_RxBuffer(uint32_t buffer_size)
{
  // Update the CRC32 checksum with data in the buffer before flushing
  CRC_Checksum_Update((const uint8_t *)can_rx_buffer, buffer_size);

  // Write the app to the right slot
  HAL_StatusTypeDef res = Flash_Write(
#ifdef TWO_SLOT_SOLUTION
      SWAP_SLOT,
#else
      USER_APP_SLOT,
#endif
      flash_new_app_offset,
      (uint8_t*)can_rx_buffer,
      CAN_RX_BUFFER_SIZE
  );
  if (res != HAL_OK) {
    return res;
  }

  flash_new_app_offset += buffer_size;
  // Reset buffer state after write
  can_rx_buffer_offset = 0;
  memset((void*)can_rx_buffer, 0xFF, CAN_RX_BUFFER_SIZE);

  return HAL_OK;
}

void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *hcan)
{
  HAL_StatusTypeDef res;
  CAN_RxHeaderTypeDef rxHeader;
  uint8_t data[8];

  // Get frame payload
  HAL_CAN_GetRxMessage(hcan, CAN_RX_FIFO0, &rxHeader, data);

  // Timer reset when communication still active
  switch (rxHeader.StdId) {
    case CAN_FRAME_FIRMWARE_FRAGMENT_ID:
    case CAN_FRAME_BOOTLOADER_CTRL_ID:
      __HAL_TIM_SET_COUNTER(&htim6, 0);
      break;

    default:
      break;
  }

  // Handle frame
  switch (rxHeader.StdId) {

    // New app fragment received
    case CAN_FRAME_FIRMWARE_FRAGMENT_ID:

      // Write new fragment to CAN receive buffer
      memcpy((void*)(can_rx_buffer + can_rx_buffer_offset), data, rxHeader.DLC);
      can_rx_buffer_offset += rxHeader.DLC;

      // If buffer is full, write it to Flash
      if (can_rx_buffer_offset == CAN_RX_BUFFER_SIZE) {
        res = CAN_Write_RxBuffer(CAN_RX_BUFFER_SIZE);
        if (res != HAL_OK) {
          abort_required = 1;
        }
      }

      break;

    // App transmition finished
    case CAN_FRAME_BOOTLOADER_CTRL_ID:

      // Early return on malformed control frame
      if (rxHeader.DLC < 1) {
        break;
      }

      uint8_t command = data[0];

      if ((command != BOOTLOADER_COMMAND_FINISH && rxHeader.DLC != 1) ||
          (command == BOOTLOADER_COMMAND_FINISH && rxHeader.DLC != 5)) {
          break;
      }

      switch (command) {
        case BOOTLOADER_COMMAND_START:
        case BOOTLOADER_COMMAND_PINGPONG:
          ack_required = 1;
          break;

        case BOOTLOADER_COMMAND_SETUP:
          CRC_Checksum_Initialize();
          setup_request = 1;
          break;

        case BOOTLOADER_COMMAND_FINISH:
          // If transmission ended with success,
          // flash what remains in receive buffer
          res = CAN_Write_RxBuffer(can_rx_buffer_offset);

          uint32_t crc32_calculated = CRC_Checksum_Finalize();

          // Aligning the bytes, received in little endian
          uint32_t crc32_received =
            ((uint32_t)data[1]      ) |
            ((uint32_t)data[2] <<  8) |
            ((uint32_t)data[3] << 16) |
            ((uint32_t)data[4] << 24);

          if (res == HAL_OK && crc32_calculated == crc32_received) {
            app_ready = 1;
          } else {
            abort_required = 1;
          }
          break;

        case BOOTLOADER_COMMAND_ABORT:
          abort_required = 1;
          break;

        default:
          break;
      }

      break;

    // Every other CAN frame is ignored
    default:
      break;
  }
}

HAL_StatusTypeDef CAN_Send_ControlFrame(CAN_HandleTypeDef *hcan, uint32_t timeout_ms)
{
  CAN_TxHeaderTypeDef TxHeader = {
    .IDE   = CAN_ID_STD,
    .StdId = CAN_FRAME_BOOTLOADER_CTRL_ID,
    .RTR   = CAN_RTR_DATA,
    .DLC   = 1
  };
  uint32_t TxMailbox;

  uint8_t command = BOOTLOADER_COMMAND_ACK;

  HAL_StatusTypeDef res = HAL_CAN_AddTxMessage(hcan, &TxHeader, &command, &TxMailbox);
  if (res != HAL_OK) {
    return res;
  }

  uint32_t start = HAL_GetTick();

  while (HAL_CAN_IsTxMessagePending(hcan, TxMailbox)) {
    if (HAL_GetTick() - start > timeout_ms) {
      return HAL_TIMEOUT;
    }
  }

  return HAL_OK;
}
