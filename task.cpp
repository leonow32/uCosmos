#include "../_config/_config.h"
#include "log.h"
#include "task.h"
#include "uCosmos.h"
// #include <string.h>

#if ESP_PLATFORM
	#include "freertos/FreeRTOS.h"
	#include "esp_timer.h"

	uint64_t time_get_us(void) {
		return uint64_t(esp_timer_get_time());
	}

	uint32_t time_get_ms(void) {
		return uint32_t(time_get_us() / 1000);
	}

	static volatile bool scheduler_wakeup = false;
	static esp_timer_handle_t scheduler_timer = nullptr;

	static void scheduler_sleep_cb(void * arg) {
		scheduler_wakeup = true;
	}

	static void scheduler_sleep(uint32_t time_ms) {
		// LOGD("%s(%lu)", __func__, time_ms);
		if(time_ms == 0) return;

		if(scheduler_timer == nullptr) {
			esp_timer_create_args_t timer_args = {
				.callback = scheduler_sleep_cb,
				.arg = nullptr,
				.dispatch_method = ESP_TIMER_TASK,
				.name = "scheduler"
			};

			ESP_ERROR_CHECK(esp_timer_create(&timer_args, &scheduler_timer));
		}
		
		scheduler_wakeup = false;
		esp_timer_stop(scheduler_timer);
		ESP_ERROR_CHECK(esp_timer_start_once(scheduler_timer, uint64_t(time_ms) * 1000));

		while(true) {
			if(scheduler_wakeup) break;
			asm volatile("waiti 0");
		}
	}

#elif PICO_RP2040 || PICO_RP2350
	#include "pico/time.h"
	#include "hardware/sync.h"

	uint64_t time_get_us(void) {
		return time_us_64();
	}

	uint32_t time_get_ms(void) {
		return uint32_t(time_get_us() / 1000);
	}

	static volatile bool scheduler_wakeup = false;

	static int64_t scheduler_sleep_cb(alarm_id_t id, void * user_data) {
		scheduler_wakeup = true;
		return 0;
	}

	static void scheduler_sleep(uint32_t time_ms) {
		// LOGD("%s(%lu)", __func__, time_ms);
		if(time_ms == 0) 	return;

		scheduler_wakeup = false;
		alarm_id_t alarm_id = add_alarm_in_ms(time_ms, scheduler_sleep_cb, nullptr, true);

		while(true) {
			if(scheduler_wakeup) break;
			__wfi();
		}

		cancel_alarm(alarm_id);
	}

#else
	#error "Platform not supported"
#endif

const char * task_name = nullptr;
bool exit_request = false;
task_control_t task_table[TASK_MAXCOUNT] = {};

// ========================================
// Task diagnostics
// ========================================

#if DIAG_USE
struct diag_t {
	void (*task_ptr)(run_mode_t);
	uint32_t run_count;
	uint32_t overrun_count;
	uint64_t time_total;
	uint64_t time_max;
};

static diag_t   diag_table[DIAG_COUNT] = {};
static uint64_t diag_begin_us = 0;

static void diag_add(void (*task_ptr)(run_mode_t)) {
	for(int i=0; i<DIAG_COUNT; i++) {
		if(diag_table[i].task_ptr == task_ptr) {
			return;
		}

		if(diag_table[i].task_ptr == nullptr) {
			diag_table[i].task_ptr = task_ptr;
			return;
		}
	}

	LOGE("%s(%s) - no free space", __func__, task_get_name(task_ptr));
}

static void diag_update(void (*task_ptr)(run_mode_t), uint64_t time_us, uint32_t period_ms) {
	uint64_t period_us = uint64_t(period_ms) * 1000;

	for(int i=0; i<DIAG_COUNT; i++) {
		if(diag_table[i].task_ptr == task_ptr) {
			if(diag_table[i].run_count == UINT32_MAX)				return;
			if(diag_table[i].overrun_count == UINT32_MAX)			return;
			if(diag_table[i].time_total > (UINT64_MAX - time_us))	return;
			if(time_us > diag_table[i].time_max) 					diag_table[i].time_max = time_us;
			if(time_us > period_us) 								diag_table[i].overrun_count++;
			diag_table[i].run_count++;
			diag_table[i].time_total += time_us;
			return;
		}
	}
}

void diag_clear_cmd(int argc, char * argv[]) {
	for(int i=0; i<DIAG_COUNT; i++) {
		diag_table[i].run_count     = 0;
		diag_table[i].overrun_count = 0;
		diag_table[i].time_max      = 0;
		diag_table[i].time_total    = 0;
	}
	diag_begin_us = time_get_us();
	print_ok();
}

#endif

#if USE_CMD_TASK_MONITOR
void task_monitor_cmd(int argc, char * argv[]) {
	printf(TEXT_WHITE_BRIGHT " No  Pointer Period [ms] Name\n" FORMAT_RESET);
	
	for(int i=0; i<TASK_MAXCOUNT; i++) {
		if(task_table[i].task_ptr) {
			printf("%3u %08lX %11lu %s\n", 
				i, 
				uint32_t(task_table[i].task_ptr), 
				task_table[i].period, 
				task_get_name(task_table[i].task_ptr)
			);
		}
	}
	
	#if DIAG_USE
		uint64_t period_us = time_get_us() - diag_begin_us;
		double   percent_total = 0.0;

		#if DIAG_SORT_BEFORE_PRINT
			for(int i=0; i<DIAG_COUNT-1; i++) {
				for(int j=0; j<DIAG_COUNT-1-i; j++) {
					if(diag_table[j].time_total < diag_table[j+1].time_total) {
						diag_t temp     = diag_table[j];
						diag_table[j]   = diag_table[j+1];
						diag_table[j+1] = temp;
					}
				}
			}
		#endif

		printf("\n" TEXT_WHITE_BRIGHT " No  Run count   Overruns            Total [ms]              Max [ms]              Avg [ms]  Usage [%%]  Name\n" FORMAT_RESET);
		for(int i=0; i<DIAG_COUNT; i++) {
			if(diag_table[i].task_ptr) {
				uint32_t count   = diag_table[i].run_count;
				uint32_t over    = diag_table[i].overrun_count;
				uint64_t total   = diag_table[i].time_total;
				uint64_t max     = diag_table[i].time_max;
				uint64_t avg     = count ? total / count : 0;
				double   percent = period_us ? double(total) * 100.0 / double(period_us) : 0;
				percent_total   += percent;

				printf("%3u %10lu %10lu %17llu.%03u %17llu.%03u %17llu.%03u %10.6f  %s\n", 
					i, 
					count,
					over,
					total / 1000, uint16_t(total % 1000),
					max / 1000,   uint16_t(max % 1000),
					avg / 1000,   uint16_t(avg % 1000),
					percent,
					task_get_name(diag_table[i].task_ptr)
				);
			}
		}

		period_us = period_us / 1000000ul;
		uint8_t seconds = period_us % 60;
		period_us = period_us / 60;
		uint8_t minutes = period_us % 60;
		period_us = period_us / 60;
		uint8_t hours = period_us % 24;
		period_us = period_us / 24;
		printf("Measurement time: %llu days %02u:%02u:%02u\n", period_us, hours, minutes, seconds);
		printf("Total CPU usage:  %.6f %%\n", percent_total);
	#endif
}
#endif

// ========================================
// Debug
// ========================================

static const char * debug_res(os_t result) {
	switch(result) {
		case os_ok:							return("ok");
		case os_nullptr:					return("nullptr");
		case os_no_free_slot:				return("no free slot");
		case os_not_found:					return("not found");
		case os_task_already_created:		return("already created");
		case os_period_under_range:			return("period under range");
		case os_period_over_range:			return("period over range");
	}

	return "?";
}

static os_t debug_print(os_t res, const char * function_name, void (*task_ptr)(run_mode_t), uint32_t period_ms) {
	const char * name = task_get_name(task_ptr);
	const char * text = debug_res(res);

	switch(res) {
		case os_ok: 						LOGI("%s(%s, %lu): %s", function_name, name, period_ms, text);		break;
		default:							LOGE("%s(%s, %lu): %s", function_name, name, period_ms, text);	 	break;
	}

	return res;
}

// ========================================
// Static functions
// ========================================

// The function finds the first available slot and returns its number via a pointer. If no slots are available, it returns os_no_free_slot.
static os_t task_find_free_slot(uint8_t * slot_number) {
	for(int i=0; i<TASK_MAXCOUNT; i++) {
		if(task_table[i].task_ptr == nullptr) {
			*slot_number = i;
			return os_ok;
		}
	}
	
	return os_no_free_slot;
}

// Check whether the task provided as an argument is present in the task_table array.
static bool task_check_running(void (*task_ptr)(run_mode_t)) {
	for(int i=0; i<TASK_MAXCOUNT; i++) {
		if(task_table[i].task_ptr == task_ptr) {
			return true;
		}
	}

	return false;
}

// Look for a slot that contains a function with the specified `task_ptr` value.
// - task_ptr - task pointer to be found
// - slot_number - a pointer to a variable in which the result will be returned, or nullptr if not used
static os_t task_find(void (*task_ptr)(run_mode_t), uint8_t * slot_number = nullptr) {
	if(task_ptr == nullptr)					return os_nullptr;
	
	for(int i=0; i<TASK_MAXCOUNT; i++) {
		if(task_table[i].task_ptr == task_ptr) {
			if(slot_number != nullptr) {
				*slot_number = i;
			}
			return os_ok;
		}
	}
	
	return os_not_found;
}

// ========================================
// Task management
// ========================================

void task_init(void) {
	LOGI("init");
	exit_request = false;
}

void task_deinit(void) {
	exit_request = true;
}

// int64_t wakeup_callback(alarm_id_t id, void *user_data) {
// 	LOGI("%s(id=%ld, user_data=%08lX)", __func__, id, user_data);
// 	return 0;
// }

void task_scheduler(void) {
	while(1) {
		for(int i=0; i<TASK_MAXCOUNT; i++) {
			void (*task_ptr)(run_mode_t) = task_table[i].task_ptr;
			uint32_t now_ms = time_get_ms();

			if(task_ptr) {
				if((int32_t)(now_ms - task_table[i].next_run_ms) >= 0) {

					#if DIAG_USE
						uint32_t period = task_table[i].period;	
						ExecutionTimer execution_timer = ExecutionTimer();
					#endif
					
					task_ptr(os_run);													// Task execution
					
					if(task_table[i].task_ptr) {
						now_ms = time_get_ms();
						do {
							task_table[i].next_run_ms += task_table[i].period;
						} while((int32_t)(now_ms - task_table[i].next_run_ms) >= 0);
					}

					#if DIAG_USE
						diag_update(task_ptr, execution_timer.get(), period);
					#endif
				}
			}
		}

		if(exit_request) {
			LOGI("exit request");

			for(int i=0; i<TASK_MAXCOUNT; i++) {
				void (*task_ptr)(run_mode_t) = task_table[i].task_ptr;

				if(task_ptr) {
					task_remove(task_ptr);
				}
			}

			return;
		}

		// uint32_t next_wake = UINT32_MAX;
		// for(int i=0; i<TASK_MAXCOUNT; i++) {
		// 	if(task_table[i].task_ptr) {
		// 		if(task_table[i].next_run_ms < next_wake) {
		// 			next_wake = task_table[i].next_run_ms;
		// 		}
		// 	}
		// }

		uint32_t sleep_time_ms = UINT32_MAX;
		uint32_t now_ms = time_get_ms();
		for(int i=0; i<TASK_MAXCOUNT; i++) {
			if(task_table[i].task_ptr) {
				uint32_t task_delay = task_table[i].next_run_ms - now_ms;
				if(task_delay < sleep_time_ms) {
					sleep_time_ms = task_delay;
				}
			}
		}

		// uint32_t sleep_time = next_wake - time_get_ms();
		// printf("%lu\n", sleep_time);

		// if(next_wake == UINT32_MAX) {
		// 	LOGW("No more tasks");
		// 	// return;
		// }

		// scheduler_sleep(sleep_time);
		scheduler_sleep(sleep_time_ms);

		// #if ESP_PLATFORM
		// 	vTaskDelay(1);
		// #elif PICO_RP2040 || PICO_RP2350
		// 	// sleep_ms(sleep_time);
		// 	// sleep_until(make_timeout_time_ms(sleep_time));
		// 	sleep_until(make_timeout_time_ms(5000));
		// 	// add_alarm_in_ms(sleep_time, wakeup_callback, nullptr, true);
		// 	// __asm("  wfi");
		// 	tight_loop_contents();
		// #endif
	}
}

// Adding a task to the task array and invoking its constructor
os_t task_add(void (*task_ptr)(run_mode_t), uint32_t period_ms) {
	uint8_t slot_number;
	if(task_ptr == nullptr)										return debug_print(os_nullptr, __func__, task_ptr, period_ms);
	if(period_ms == 0)											return debug_print(os_period_under_range, __func__, task_ptr, period_ms);
	if(period_ms > INT32_MAX)									return debug_print(os_period_over_range, __func__, task_ptr, period_ms);
	if(task_check_running(task_ptr)) 							return debug_print(os_task_already_created, __func__, task_ptr, period_ms);
	if(task_find_free_slot(&slot_number) == os_no_free_slot)	return debug_print(os_no_free_slot, __func__, task_ptr, period_ms);

	task_table[slot_number].task_ptr    = task_ptr;
	task_table[slot_number].period      = period_ms;
	task_table[slot_number].next_run_ms = time_get_ms() + period_ms;

	#if DIAG_USE
		diag_add(task_ptr);
	#endif

	task_ptr(os_constructor);
	return debug_print(os_ok, __func__, task_ptr, period_ms);
}

// Execute task destructor and then remove it from the array
os_t task_remove(void (*task_ptr)(run_mode_t)) {
	uint8_t slot_number;
	if(task_ptr == nullptr)										return debug_print(os_nullptr, __func__, task_ptr, 0);
	if(task_find(task_ptr, &slot_number)) 						return debug_print(os_not_found, __func__, task_ptr, 0);
	
	task_ptr(os_destructor);													// Execute task destructor

	task_table[slot_number].task_ptr    = nullptr;								// Clear task from the array
	task_table[slot_number].period      = 0;
	task_table[slot_number].next_run_ms = 0;

	return debug_print(os_ok, __func__, task_ptr, 0);
}

// Change the period of task execution
os_t task_period_change(void (*task_ptr)(run_mode_t), uint32_t period_ms) {
	uint8_t slot_number;
	if(task_ptr == nullptr)										return debug_print(os_nullptr, __func__, task_ptr, period_ms);
	if(period_ms == 0)											return debug_print(os_period_under_range, __func__, task_ptr, period_ms);
	if(period_ms > INT32_MAX)									return debug_print(os_period_over_range, __func__, task_ptr, period_ms);
	if(task_find(task_ptr, &slot_number))						return debug_print(os_not_found, __func__, task_ptr, period_ms);
	
	task_table[slot_number].period      = period_ms;
	task_table[slot_number].next_run_ms = time_get_ms() + period_ms;

	return debug_print(os_ok, __func__, task_ptr, period_ms);
}

// Checking whether a task has been added to the array of tasks (rather than whether it is currently being executed)
bool task_is_running(void (*task_ptr)(run_mode_t)) {
	if(task_ptr == nullptr)										return false;
	bool result = task_check_running(task_ptr);
	return result;
}

// Retrieving the name of a task provided as an argument. IMPORTANT – this function is not re-entrant. 
// It uses a global variable, `task_name`. Each task must store its name in flash memory; it cannot be an array that is dynamically created and destroyed.
const char * task_get_name(void (*task_ptr)(run_mode_t)) {
	if(task_ptr) {
		task_name = "unknown";
		task_ptr(os_id);
		return task_name;
	}
	else {
		return "nullptr";
	}
}
