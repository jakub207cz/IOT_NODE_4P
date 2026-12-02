#include "cryptoauthlib.h"
#include "definitions.h"
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define ATCA_USE_ATCAB_FUNCTIONS
#include "atca_basic.h"

static ATCAIfaceCfg atecc608_0_init_data = {
    .iface_type = ATCA_I2C_IFACE,
    .devtype = ATECC608,
    .atcai2c.address = 0xB0,
    .atcai2c.baud = 100000,
    .atcai2c.bus = 0,
    .wake_delay = 1500,
    .rx_retries = 20,
    .cfg_data = &sercom0_plib_i2c_api
};

static void print_hex(const char *label, const uint8_t *buf, size_t len) {
  printf("%s (%u B): ", label, (unsigned)len);
  for (size_t i = 0; i < len; i++) {
    printf("%02X", buf[i]);
  }
  printf("\r\n");
}

int main(void) {
  SYS_Initialize(NULL);

  ATCAIfaceCfg atecc608_0_init_data = {.iface_type = ATCA_I2C_IFACE,
                                       .devtype = ATECC608,
                                       .atcai2c.address = 0XB0,
                                       .atcai2c.baud = 1000000,
                                       .atcai2c.bus = 0,
                                       .wake_delay = 1500,
                                       .rx_retries = 20,
                                       .cfg_data = &sercom0_plib_i2c_api};

  ATCA_STATUS status =
      atcab_init(&atecc608_0_init_data); // název ověřte v MCC Harmony
  if (status != ATCA_SUCCESS) {
    printf("[ERR] atcab_init selhal: 0x%02X\r\n", status);
    while (1)
      ;
  }

  uint8_t rev[4] = {0};
  uint8_t sn[9] = {0};
  uint8_t rnd[32] = {0};
  uint8_t digest[32] = {0};
  const char *msg = "PIC32CM_TEST";

  if (atcab_info(rev) == ATCA_SUCCESS)
    print_hex("Revize", rev, sizeof(rev));

  if (atcab_read_serial_number(sn) == ATCA_SUCCESS)
    print_hex("Serial", sn, sizeof(sn));

  if (atcab_random(rnd) == ATCA_SUCCESS)
    print_hex("Random", rnd, sizeof(rnd));

  if (atcab_sha((uint16_t)strlen(msg), (const uint8_t *)msg, digest) ==
      ATCA_SUCCESS)
    print_hex("SHA-256", digest, sizeof(digest));

  bool config_locked = false;
  bool data_locked = false;
  if (atcab_is_locked(LOCK_ZONE_CONFIG, &config_locked) == ATCA_SUCCESS)
    printf("Config zone locked: %s\r\n", config_locked ? "YES" : "NO");
  if (atcab_is_locked(LOCK_ZONE_DATA, &data_locked) == ATCA_SUCCESS)
    printf("Data zone locked: %s\r\n", data_locked ? "YES" : "NO");

  while (1) {
    SYS_Tasks();
  }
}

#if 0
#include "definitions.h"
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* EEPROM 25CSM04 commands */
#define EEPROM_WREN 0x06U
#define EEPROM_READ 0x03U
#define EEPROM_WRITE 0x02U
#define EEPROM_RDSR 0x05U
#define EEPROM_WIP 0x01U
#define EEPROM_PAGE_SIZE 256U
#define EEPROM_RW_BUFFER 384U
#define EEPROM_CONFIG_MARKER_ADDRESS 0x0400U
#define EEPROM_CONFIG_MARKER 0xA5U

typedef struct {
  char wifi_ssid[32];
  char wifi_password[64];
  char hostname[32];
  char mqtt_server[64];
  char mqtt_publish_topic[64];
  char mqtt_subscribe_topic[64];
} device_config_t;

typedef struct {
  uint8_t data[256];
  uint16_t read;
  uint16_t write;
} ring_buffer_t;

typedef enum {
  ESP_EVENT_NONE,
  ESP_EVENT_READY,
  ESP_EVENT_WIFI_CONNECTED,
  ESP_EVENT_WIFI_GOT_IP,
  ESP_EVENT_OK,
  ESP_EVENT_ERROR
} esp_event_t;

typedef enum {
  ESP_RESET_IDLE,
  ESP_RESET_WAIT_ATE0,
  ESP_RESET_WAIT_MODE,
  ESP_RESET_WAIT_JOIN,
  ESP_RESET_CONNECTED
} esp_reset_state_t;

typedef struct {
  ring_buffer_t *ring_buffer;
  uint8_t rx_byte;
} esp_uart_context_t;

static void led_init(void) { LED_Set(); /* LED is active-low, so Set = off */ }

static void led_toggle(void) { LED_Toggle(); }

static bool button_is_pressed(void) { return SW0_Get() == 0U; }

static void cdc_send_char(char c) { SERCOM1_USART_WriteByte((int)c); }

static void cdc_send_string(const char *text) {
  while (*text != '\0')
    cdc_send_char(*text++);
}

static void esp_send_string(const char *text) {
  while (SERCOM4_USART_WriteIsBusy()) {
  }
  SERCOM4_USART_Write((void *)text, strlen(text));
  while (SERCOM4_USART_WriteIsBusy()) {
  }
}

static void ring_buffer_write(ring_buffer_t *buffer, uint8_t data) {
  uint16_t next = (uint16_t)((buffer->write + 1U) % sizeof(buffer->data));
  if (next != buffer->read) {
    buffer->data[buffer->write] = data;
    buffer->write = next;
  }
}

static bool ring_buffer_read(ring_buffer_t *buffer, uint8_t *data) {
  if (buffer->read == buffer->write)
    return false;
  *data = buffer->data[buffer->read];
  buffer->read = (uint16_t)((buffer->read + 1U) % sizeof(buffer->data));
  return true;
}

/* Called by MCC after each received ESP byte. */
static void esp_rx_callback(uintptr_t context) {
  esp_uart_context_t *uart = (esp_uart_context_t *)context;
  ring_buffer_write(uart->ring_buffer, uart->rx_byte);
  SERCOM4_USART_Read(&uart->rx_byte, 1U);
}

static void eeprom_wait_ready(void) {
  uint8_t command[2] = {EEPROM_RDSR, 0xFFU};
  uint8_t status[2];
  do {
    EEPROM_CS_Clear();
    SERCOM2_SPI_WriteRead(command, sizeof(command), status, sizeof(status));
    while (SERCOM2_SPI_IsBusy()) {
    }
    EEPROM_CS_Set();
  } while ((status[1] & EEPROM_WIP) != 0U);
}

static void eeprom_write_enable(void) {
  uint8_t command = EEPROM_WREN;
  EEPROM_CS_Clear();
  SERCOM2_SPI_Write(&command, 1U);
  while (SERCOM2_SPI_IsBusy()) {
  }
  EEPROM_CS_Set();
}

static void eeprom_read(uint32_t address, uint8_t *data, size_t length) {
  uint8_t tx[EEPROM_RW_BUFFER] = {0};
  uint8_t rx[EEPROM_RW_BUFFER];
  if (length > EEPROM_RW_BUFFER - 4U)
    return;
  tx[0] = EEPROM_READ;
  tx[1] = (uint8_t)(address >> 16);
  tx[2] = (uint8_t)(address >> 8);
  tx[3] = (uint8_t)address;
  EEPROM_CS_Clear();
  SERCOM2_SPI_WriteRead(tx, length + 4U, rx, length + 4U);
  while (SERCOM2_SPI_IsBusy()) {
  }
  EEPROM_CS_Set();
  memcpy(data, &rx[4], length);
}

static void eeprom_write(uint32_t address, const uint8_t *data, size_t length) {
  uint8_t tx[EEPROM_PAGE_SIZE + 4U];
  size_t part;
  while (length > 0U) {
    part = EEPROM_PAGE_SIZE - (address % EEPROM_PAGE_SIZE);
    if (part > length)
      part = length;
    eeprom_write_enable();
    tx[0] = EEPROM_WRITE;
    tx[1] = (uint8_t)(address >> 16);
    tx[2] = (uint8_t)(address >> 8);
    tx[3] = (uint8_t)address;
    memcpy(&tx[4], data, part);
    EEPROM_CS_Clear();
    SERCOM2_SPI_Write(tx, part + 4U);
    while (SERCOM2_SPI_IsBusy()) {
    }
    EEPROM_CS_Set();
    eeprom_wait_ready();
    address += part;
    data += part;
    length -= part;
  }
}

static void config_set_defaults(device_config_t *config) {
  device_config_t default_config = {.wifi_ssid = "kubovomokrysny",
                                    .wifi_password = "vemeno123",
                                    .hostname = "pic32cm-node",
                                    .mqtt_server = "192.168.88.1",
                                    .mqtt_publish_topic = "pic32cm/status",
                                    .mqtt_subscribe_topic = "pic32cm/cmd"};

  *config = default_config;
}

static bool config_is_valid(const device_config_t *config) {
  return config->wifi_ssid[0] != '\0' && (uint8_t)config->wifi_ssid[0] != 0xFFU;
}

static void config_print(const device_config_t *config) {
  cdc_send_string("\r\n--- EEPROM configuration ---\r\n");
  cdc_send_string("WiFi SSID: ");
  cdc_send_string(config->wifi_ssid);
  cdc_send_string("\r\n");
  cdc_send_string("WiFi password: ");
  cdc_send_string(config->wifi_password);
  cdc_send_string("\r\n");
  cdc_send_string("Hostname: ");
  cdc_send_string(config->hostname);
  cdc_send_string("\r\n");
  cdc_send_string("MQTT server: ");
  cdc_send_string(config->mqtt_server);
  cdc_send_string("\r\n");
  cdc_send_string("MQTT publish: ");
  cdc_send_string(config->mqtt_publish_topic);
  cdc_send_string("\r\n");
  cdc_send_string("MQTT subscribe: ");
  cdc_send_string(config->mqtt_subscribe_topic);
  cdc_send_string("\r\n");
}

/* Converts complete CRLF terminated ESP lines into events. */
static void esp_parser_FSM(ring_buffer_t *buffer, esp_event_t *event) {
  static char line[128];
  static uint8_t length = 0U;
  static bool got_cr = false;
  uint8_t character;
  *event = ESP_EVENT_NONE;
  while (ring_buffer_read(buffer, &character)) {
    cdc_send_char((char)character); /* raw ESP output for TeraTerm */
    if (character == '\r')
      got_cr = true;
    else if (character == '\n' && got_cr) {
      line[length] = '\0';
      if (strcmp(line, "ready") == 0)
        *event = ESP_EVENT_READY;
      else if (strcmp(line, "WIFI CONNECTED") == 0)
        *event = ESP_EVENT_WIFI_CONNECTED;
      else if (strcmp(line, "WIFI GOT IP") == 0)
        *event = ESP_EVENT_WIFI_GOT_IP;
      else if (strcmp(line, "OK") == 0)
        *event = ESP_EVENT_OK;
      else if (strcmp(line, "ERROR") == 0)
        *event = ESP_EVENT_ERROR;
      length = 0U;
      got_cr = false;
      return;
    } else {
      got_cr = false;
      if (length < sizeof(line) - 1U)
        line[length++] = (char)character;
    }
  }
}

static void event_print(esp_event_t event) {
  if (event == ESP_EVENT_READY)
    cdc_send_string("[EVENT] ESP_EVENT_READY\r\n");
  if (event == ESP_EVENT_WIFI_CONNECTED)
    cdc_send_string("[EVENT] ESP_EVENT_WIFI_CONNECTED\r\n");
  if (event == ESP_EVENT_WIFI_GOT_IP)
    cdc_send_string("[EVENT] ESP_EVENT_WIFI_GOT_IP\r\n");
  if (event == ESP_EVENT_OK)
    cdc_send_string("[EVENT] ESP_EVENT_OK\r\n");
  if (event == ESP_EVENT_ERROR)
    cdc_send_string("[EVENT] ESP_EVENT_ERROR\r\n");
}

static void esp_reset_FSM(esp_reset_state_t *state, esp_event_t event,
                          const device_config_t *config, bool *esp_state) {
  if (*state == ESP_RESET_IDLE)
    return;
  if (*state == ESP_RESET_WAIT_ATE0 && event == ESP_EVENT_OK) {
    esp_send_string("AT+CWMODE=1\r\n");
    *state = ESP_RESET_WAIT_MODE;
  } else if (*state == ESP_RESET_WAIT_MODE && event == ESP_EVENT_OK) {
    esp_send_string("AT+CWJAP=\"");
    esp_send_string(config->wifi_ssid);
    esp_send_string("\",\"");
    esp_send_string(config->wifi_password);
    esp_send_string("\"\r\n");
    *state = ESP_RESET_WAIT_JOIN;
  } else if (*state == ESP_RESET_WAIT_JOIN && event == ESP_EVENT_WIFI_GOT_IP) {
    *esp_state = true;
    *state = ESP_RESET_CONNECTED;
    esp_send_string("AT+CIFSR\r\n");
  } else if (event == ESP_EVENT_ERROR) {
    cdc_send_string("[ESP] Configuration failed. Press SW0 and try again.\r\n");
    *state = ESP_RESET_IDLE;
  }
}

static void app_run_FSM(bool esp_state) {
  if (esp_state) {
    /* Application code belongs here. Runs only after ESP has an IP address. */
  }
}

int main(void) {
  device_config_t config;
  ring_buffer_t esp_ring_buffer = {0};
  esp_uart_context_t esp_uart = {.ring_buffer = &esp_ring_buffer,
                                 .rx_byte = 0U};
  esp_event_t esp_event = ESP_EVENT_NONE;
  esp_reset_state_t reset_state = ESP_RESET_IDLE;
  bool esp_state = false;
  bool button_was_pressed = false;
  uint8_t config_marker;

  SYS_Initialize(NULL);
  led_init();
  SERCOM4_USART_ReadCallbackRegister(esp_rx_callback, (uintptr_t)&esp_uart);
  SERCOM4_USART_Read(&esp_uart.rx_byte, 1U);
  eeprom_read(0x0000U, (uint8_t *)&config, sizeof(config));
  eeprom_read(EEPROM_CONFIG_MARKER_ADDRESS, &config_marker, 1U);
  if (config_marker != EEPROM_CONFIG_MARKER || !config_is_valid(&config)) {
    config_set_defaults(&config);
    eeprom_write(0x0000U, (const uint8_t *)&config, sizeof(config));
    config_marker = EEPROM_CONFIG_MARKER;
    eeprom_write(EEPROM_CONFIG_MARKER_ADDRESS, &config_marker, 1U);
    cdc_send_string("\r\n[EEPROM] Default configuration was saved.\r\n");
  }
  config_print(&config);
  cdc_send_string(
      "\r\nPIC32CM ready. Normal boot waits for ESP saved WiFi.\r\n");
  cdc_send_string("Press SW0 for factory WiFi configuration from EEPROM.\r\n");

  while (1) {
    esp_parser_FSM(&esp_ring_buffer, &esp_event);
    if (esp_event != ESP_EVENT_NONE) {
      event_print(esp_event);
      if (esp_event == ESP_EVENT_WIFI_GOT_IP)
        esp_state = true;
      esp_reset_FSM(&reset_state, esp_event, &config, &esp_state);
    }
    if (button_is_pressed() && !button_was_pressed) {
      cdc_send_string("[SW0] Sending WiFi configuration to ESP...\r\n");
      esp_state = false;
      esp_send_string("ATE0\r\n");
      reset_state = ESP_RESET_WAIT_ATE0;
    }
    button_was_pressed = button_is_pressed();
    app_run_FSM(esp_state);
  }
}
#endif
