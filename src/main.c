/*
 * ESP-IDF Hello World + Built-in LED Blink (Modular + Commented)
 *
 * Overview:
 *  This program demonstrates basic ESP-IDF development concepts:
 *   - Configuring UART0 for serial logging at 9600 baud.
 *   - Controlling the onboard LED (commonly GPIO2) using the GPIO driver.
 *   - Implementing a simple blink loop using FreeRTOS delays.
 *   - Modular C code structure with constants, memory allocation, and functions.
 *
 *  It’s a clean, maintainable starting point for any ESP32 firmware project.
 */

#include <stdio.h>
#include <stdlib.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "driver/uart.h"
#include "driver/gpio.h"

// =============================================================
// ========== Configuration Constants and Macros ===============
// =============================================================

// UART configuration
#define UART_PORT_NUM      UART_NUM_0     // Default UART port for console
#define UART_BAUD_RATE     9600           // Baud rate for serial communication
#define UART_BUF_SIZE      256            // Buffer size for UART RX/TX

// LED configuration
#define LED_GPIO_PIN       GPIO_NUM_2     // Built-in LED pin on most ESP32 DevKit boards
#define LED_ON_DELAY_MS    2000           // Time LED stays ON (in milliseconds)
#define LED_OFF_DELAY_MS   2000           // Time LED stays OFF (in milliseconds)

// Logging tag for this source file
static const char *TAG = "MAIN";

// =============================================================
// ========== Data Structures ==================================
// =============================================================

/**
 * @struct led_t
 * @brief Represents a single LED and its state.
 *
 * This structure encapsulates the LED’s GPIO pin number
 * and its current logical state (on/off).
 */
typedef struct {
    gpio_num_t pin;  // GPIO pin number used for LED
    bool state;      // Current LED state (true = ON, false = OFF)
} led_t;

// =============================================================
// ========== UART Initialization ==============================
// =============================================================

/**
 * @brief Initialize UART0 for console logging.
 *
 * The ESP-IDF framework uses UART0 by default for console output.
 * We reconfigure it here to use a custom baud rate and buffer.
 * This function sets up UART parameters and ensures communication stability.
 */
static void init_uart(void) {
    // Remove existing driver (if any) to allow reconfiguration
    uart_driver_delete(UART_PORT_NUM);

    // Install a fresh UART driver with the desired buffer size
    uart_driver_install(UART_PORT_NUM, UART_BUF_SIZE, 0, 0, NULL, 0);

    // Apply UART configuration parameters
    uart_config_t uart_config = {
        .baud_rate = UART_BAUD_RATE,
        .data_bits = UART_DATA_8_BITS,
        .parity    = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE
    };
    uart_param_config(UART_PORT_NUM, &uart_config);

    // Use default pins for TX/RX (no change)
    uart_set_pin(UART_PORT_NUM, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE,
                 UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);

    ESP_LOGI(TAG, "UART initialized at %d baud", UART_BAUD_RATE);
}

// =============================================================
// ========== LED Initialization ===============================
// =============================================================

/**
 * @brief Dynamically allocate and initialize an LED structure.
 *
 * This function configures the specified GPIO pin for output
 * and returns a pointer to a newly allocated led_t structure.
 *
 * Using dynamic allocation here demonstrates manual memory
 * management — not always required for a single LED, but useful
 * if you plan to handle multiple LEDs or devices dynamically.
 *
 * @param pin GPIO pin to use for the LED
 * @return Pointer to allocated led_t structure, or NULL on failure
 */
static led_t *init_led(gpio_num_t pin) {
    // Allocate memory for LED structure
    led_t *led = (led_t *)malloc(sizeof(led_t));
    if (led == NULL) {
        ESP_LOGE(TAG, "Failed to allocate memory for LED");
        return NULL;
    }

    // Initialize struct fields
    led->pin = pin;
    led->state = false;

    // Reset and configure the GPIO pin as output
    gpio_reset_pin(led->pin);
    gpio_set_direction(led->pin, GPIO_MODE_OUTPUT);

    ESP_LOGI(TAG, "LED initialized on GPIO %d", pin);
    return led;
}

// =============================================================
// ========== LED Control ======================================
// =============================================================

/**
 * @brief Set the LED state (on/off) and log the change.
 *
 * This function writes a logical level to the LED’s GPIO pin
 * and updates the state stored in the led_t structure.
 *
 * @param led Pointer to LED structure
 * @param on  Boolean indicating desired LED state (true = ON)
 */
static void set_led_state(led_t *led, bool on) {
    if (!led) return;  // Safety check for the null pointer

    led->state = on;
    gpio_set_level(led->pin, on ? 1 : 0);

    ESP_LOGI(TAG, "LED %s", on ? "ON" : "OFF");
}

// =============================================================
// ========== LED Blinking Loop ================================
// =============================================================

/**
 * @brief Blink the LED indefinitely.
 *
 * This function creates a repeating pattern:
 *  - LED turns ON, waits for the ON delay.
 *  - LED turns OFF, waits for the OFF delay.
 *
 * FreeRTOS’s vTaskDelay() is used to suspend the task
 * without blocking other tasks in the system.
 *
 * @param led        Pointer to LED structure
 * @param on_delay   Duration LED stays on (in FreeRTOS ticks)
 * @param off_delay  Duration LED stays off (in FreeRTOS ticks)
 */
static void blink_led(led_t *led, TickType_t on_delay, TickType_t off_delay) {
    if (!led) return;

    while (true) {
        // Turn LED ON
        set_led_state(led, true);
        vTaskDelay(on_delay);  // Delay while LED is on

        // Turn LED OFF
        set_led_state(led, false);
        vTaskDelay(off_delay); // Delay while LED is off
    }
}

// =============================================================
// ========== Main Application Entry ===========================
// =============================================================

/**
 * @brief Entry point for the ESP-IDF application.
 *
 * app_main() is the equivalent of main() in a traditional C program,
 * but in ESP-IDF it runs as a FreeRTOS task by default.
 */
void app_main(void) {
    // Configure logging verbosity for this module
    esp_log_level_set(TAG, ESP_LOG_INFO);

    ESP_LOGI(TAG, "System booting up...");
    ESP_LOGI(TAG, "Initializing peripherals...");

    // --- Initialize UART ---
    init_uart();

    // --- Initialize LED ---
    led_t *led = init_led(LED_GPIO_PIN);
    if (!led) {
        ESP_LOGE(TAG, "LED initialization failed, halting program.");
        return; // Early exit if memory allocation failed
    }

    // --- Convert human-readable delays (ms) to FreeRTOS ticks ---
    TickType_t on_delay  = pdMS_TO_TICKS(LED_ON_DELAY_MS);
    TickType_t off_delay = pdMS_TO_TICKS(LED_OFF_DELAY_MS);

    ESP_LOGI(TAG, "Starting LED blink loop...");

    // --- Begin LED blinking (infinite loop) ---
    blink_led(led, on_delay, off_delay);

    // This line is never reached, but freeing here is good practice
    free(led);
}
