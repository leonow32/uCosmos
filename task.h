#ifndef UCOSMOS_TASK_H
#define UCOSMOS_TASK_H

#include "../_config/_config.h"
#include "../_config/uCosmos_config.h"
#include <cstdio>

#if ESP_PLATFORM
	#include "esp_timer.h"
	#include "freertos/FreeRTOS.h"
#elif PICO_RP2040 || PICO_RP2350
	#include "pico/stdlib.h"
#endif

#if TICK_COUNTER_BITS == 8
	typedef uint8_t period_t;
#elif TICK_COUNTER_BITS == 16
	typedef uint16_t period_t;
#elif TICK_COUNTER_BITS == 32
	typedef uint32_t period_t;
#else
	#error "Wrong TICK_COUNTER_BITS. Please use 8, 16 or 32.".
#endif

// Task execution mode
enum run_mode_t {
	os_run = 0,
	os_constructor,
	os_destructor,
	os_id,
};

// Return value for task management functions
enum os_t {
	os_ok = 0,
	os_nullptr,
	os_no_free_slot,
	os_not_found,
	os_task_already_created,
	os_task_period_under_range,
	os_period_rounded,
};

struct task_control_t {														// Task control structure
	void (*task_ptr)(run_mode_t);											// Pointer to the task which has to be executed
	period_t counter;
	period_t period;
	bool flag;																// True is the task has to be executed in the next loop of the scheduler
};

// Task management
void task_init(void);
void task_deinit(void);
void task_scheduler(void);
os_t task_add(void (*task_ptr)(run_mode_t), period_t period_ms);
os_t task_remove(void (*task_ptr)(run_mode_t));
os_t task_period_change(void (*task_ptr)(run_mode_t), period_t period_ms);
bool task_is_running(void (*task_ptr)(run_mode_t));
const char * task_get_name(void (*task_ptr)(run_mode_t));
extern const char * task_name;

uint64_t get_time_us(void);

#if USE_CMD_TASK_MONITOR
	void task_monitor_cmd(int argc, char * argv[]);
#endif

#if DIAG_USE
	void diag_clear_cmd(int argc, char * argv[]);
#endif

class ExecutionTimer {
	private:
		uint64_t time_begin;
		uint64_t time_end;

	public:
		ExecutionTimer() {
			begin();
		}

		void begin(void) {
			time_end   = 0;
			time_begin = get_time_us();
		}

		void end(void) {
			time_end = get_time_us();
		}

		uint64_t get(void) {
			return time_end ? (time_end - time_begin) : (get_time_us() - time_begin);
		}

		void print(const char * text = nullptr) {
			uint64_t time_elapsed = get();
			uint64_t milliseconds = time_elapsed / 1000;
			uint16_t microseconds = time_elapsed % 1000;
			printf("%s%s%llu.%03u ms\n", text ? text : "", text ? ": " : "", milliseconds, microseconds);
		}
};

#endif
