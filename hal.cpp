#include "hal.h"

#if ESP_PLATFORM
	#include "freertos/FreeRTOS.h"
	#include "freertos/semphr.h"
	#include "esp_timer.h"
	#include "driver/uart.h"

	uint64_t hal_time_us(void) {
		return uint64_t(esp_timer_get_time());
	}

	uint32_t hal_time_ms(void) {
		return uint32_t(hal_time_us() / 1000);
	}

	int hal_getchar(void) {
		// By default, the `getchar` function on the ESP32 platform operates in non-blocking mode.
		// If there is no input data in the buffer, `getchar` immediately returns -1.
		// Please don't report this as a bug! This is CORRECT.
		int chr = getchar();					
		return chr == EOF ? -1 : char(chr);
	}

	// static volatile bool hal_wakeup = false;
	// static esp_timer_handle_t hal_timer = nullptr;
	static SemaphoreHandle_t  hal_wakeup = nullptr;
	static esp_timer_handle_t hal_timer  = nullptr;

	static void scheduler_sleep_cb(void * arg) {
		// hal_wakeup = true;
		xSemaphoreGive(hal_wakeup);
	}

	void hal_sleep(uint32_t time_ms) {
		if(time_ms == 0) return;

		if(hal_timer == nullptr) {
			hal_wakeup = xSemaphoreCreateBinary();
			ESP_ERROR_CHECK(hal_wakeup ? ESP_OK : ESP_ERR_NO_MEM);

			esp_timer_create_args_t timer_args = {
				.callback              = scheduler_sleep_cb,
				.arg                   = nullptr,
				.dispatch_method       = ESP_TIMER_TASK,
				.name                  = "scheduler",
				.skip_unhandled_events = true,
			};

			ESP_ERROR_CHECK(esp_timer_create(&timer_args, &hal_timer));
		}
		
		// esp_timer_stop(hal_timer);
		// hal_wakeup = false;
		// ESP_ERROR_CHECK(esp_timer_start_once(hal_timer, uint64_t(time_ms) * 1000));

		// while(true) {
		// 	if(hal_wakeup) break;
		// 	asm volatile("waiti 0");
		// }
		ESP_ERROR_CHECK(esp_timer_start_once(hal_timer, uint64_t(time_ms) * 1000));
		xSemaphoreTake(hal_wakeup, portMAX_DELAY);									// Block, so that other FreeRTOS tasks (including idle) can run
	}

#elif PICO_RP2040 || PICO_RP2350
	#include "pico/time.h"
	#include "hardware/sync.h"

	uint64_t hal_time_us(void) {
		return time_us_64();
	}

	uint32_t hal_time_ms(void) {
		return uint32_t(hal_time_us() / 1000);
	}

	int hal_getchar(void) {
		int chr = getchar_timeout_us(0);											// Read a character from console input
		return chr == PICO_ERROR_TIMEOUT ? -1 : chr;
	}

	// static volatile bool hal_wakeup = false;

	// static int64_t scheduler_sleep_cb(alarm_id_t id, void * user_data) {
	// 	hal_wakeup = true;
	// 	return 0;
	// }

	void hal_sleep(uint32_t time_ms) {
		if(time_ms == 0) 	return;

		// hal_wakeup = false;
		// alarm_id_t alarm_id = add_alarm_in_ms(time_ms, scheduler_sleep_cb, nullptr, true);

		// while(true) {
		// 	if(hal_wakeup) break;
		// 	__wfi();
		// }

		// cancel_alarm(alarm_id);

		absolute_time_t deadline = make_timeout_time_ms(time_ms);
		while(!best_effort_wfe_or_timeout(deadline)) {}								// Sleep with WFE until the deadline is reached
	}

#else
	#error "Platform not supported"
#endif