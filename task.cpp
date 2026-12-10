#include "../_config/_config.h"
#include "hal.h"
#include "task.h"
#include "uCosmos.h"
#include <inttypes.h>
#include <string.h>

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
	diag_begin_us = hal_time_us();
	print_ok();
}

#endif

#if USE_CMD_TASK_MONITOR
void task_monitor_cmd(int argc, char * argv[]) {
	printf(TEXT_WHITE_BRIGHT " No  Pointer Period [ms] Name\n" FORMAT_RESET);
	
	for(int i=0; i<TASK_MAXCOUNT; i++) {
		if(task_table[i].task_ptr) {
			printf("%3d %08" PRIXPTR " %11" PRIu32 " %s\n", 
				i, 
				uintptr_t(task_table[i].task_ptr), 
				task_table[i].period, 
				task_get_name(task_table[i].task_ptr)
			);
		}
	}
	
	#if DIAG_USE
		uint64_t period_us = hal_time_us() - diag_begin_us;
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

				printf("%3d %10" PRIu32 " %10" PRIu32 " %17" PRIu64 ".%03" PRIu16 " %17" PRIu64 ".%03" PRIu16 " %17" PRIu64 ".%03" PRIu16 " %10.6f  %s\n", 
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
		printf("Measurement time: %" PRIu64 " days %02" PRIu8 ":%02" PRIu8 ":%02" PRIu8 "\n", period_us, hours, minutes, seconds);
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
		case os_ok: LOGI("%s(%s, %" PRIu32 "): %s", function_name, name, period_ms, text);	break;
		default:	LOGE("%s(%s, %" PRIu32 "): %s", function_name, name, period_ms, text);	break;
	}

	return res;
}

// ========================================
// Static functions
// ========================================

// The function finds the first available slot and returns its number via a pointer. If no slots are available, it returns os_no_free_slot.
static os_t task_find_free_slot(int * slot_number) {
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
static os_t task_find(void (*task_ptr)(run_mode_t), int * slot_number = nullptr) {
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

void task_scheduler(void) {
	while(1) {
		uint32_t now_ms = hal_time_ms();													// Save the current time to a variable so that it does not need to be read repeatedly within the loop

		for(int i=0; i<TASK_MAXCOUNT; i++) {												// Loop for each task
			void (*task_ptr)(run_mode_t) = task_table[i].task_ptr;							// A copy of the task pointer, in case it is modified while the task is being executed

			if(task_ptr) {
				if((int32_t)(now_ms - task_table[i].next_run_ms) >= 0) {					// Check whether the current time is later than or equal to the scheduled execution time.
					uint32_t next_run_ms = task_table[i].next_run_ms;						// A copy of the scheduled time, to detect if it is modified while the task is being executed

					#if DIAG_USE
						uint32_t period = task_table[i].period;								// A copy of the period, in case it is modified while the task is being executed
						ExecutionTimer execution_timer = ExecutionTimer();					// Create an instance of a timer to measure the task's execution time
					#endif
					
					task_ptr(os_run);														// Task execution

					if(task_table[i].task_ptr == task_ptr) {								// If the task is still present in the slot and has not been changed to other one
						if(task_table[i].next_run_ms == next_run_ms) {						// If the task period has not been changed during its execution
							now_ms = hal_time_ms();											// Determine the time after the task has been completed
							uint32_t delta = now_ms - task_table[i].next_run_ms;
							uint32_t skips = delta / task_table[i].period;					// How many execution times were skipped due to delay
							task_table[i].next_run_ms += (skips+1) * task_table[i].period;	// Calculate the next execution time
						}
					}

					#if DIAG_USE
						diag_update(task_ptr, execution_timer.get(), period);				// Calculate the diagnostics
					#endif
				}
			}
		}

		if(exit_request) {																	// In case the system is expected to be shut down
			LOGW("Exit request");
			for(int i=0; i<TASK_MAXCOUNT; i++) {											// Loop for each task
				if(task_table[i].task_ptr) {
					task_remove(task_table[i].task_ptr);									// Remove all the tasks
				}
			}

			return;
		}

		now_ms = hal_time_ms();
		uint32_t sleep_time_ms = UINT32_MAX;

		for(int i=0; i<TASK_MAXCOUNT; i++) {												// A loop to determine how much time remains until the next task is due to start
			if(task_table[i].task_ptr) {
				int32_t task_delay = int32_t(task_table[i].next_run_ms - now_ms);

				if(task_delay <= 0) {														// If the task is overdue
					sleep_time_ms = 0;														// Then don't sleep
					break;
				}

				if(uint32_t(task_delay) < sleep_time_ms) {
					sleep_time_ms = uint32_t(task_delay);
				}
			}
		}

		if(sleep_time_ms == UINT32_MAX) {													// In case there are no more tasks to execute
			LOGW("No tasks");
			return;
		}

		hal_sleep(sleep_time_ms);
	}
}

// Adding a task to the task array and invoking its constructor
os_t task_add(void (*task_ptr)(run_mode_t), uint32_t period_ms) {
	int slot_number;
	if(task_ptr == nullptr)										return debug_print(os_nullptr, __func__, task_ptr, period_ms);
	if(period_ms == 0)											return debug_print(os_period_under_range, __func__, task_ptr, period_ms);
	if(period_ms > INT32_MAX)									return debug_print(os_period_over_range, __func__, task_ptr, period_ms);
	if(task_check_running(task_ptr)) 							return debug_print(os_task_already_created, __func__, task_ptr, period_ms);
	if(task_find_free_slot(&slot_number) == os_no_free_slot)	return debug_print(os_no_free_slot, __func__, task_ptr, period_ms);

	task_table[slot_number].task_ptr    = task_ptr;
	task_table[slot_number].period      = period_ms;
	task_table[slot_number].next_run_ms = hal_time_ms() + period_ms;

	#if DIAG_USE
		diag_add(task_ptr);
	#endif

	task_ptr(os_constructor);
	return debug_print(os_ok, __func__, task_ptr, period_ms);
}

// Execute task destructor and then remove it from the array
os_t task_remove(void (*task_ptr)(run_mode_t)) {
	int slot_number;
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
	int slot_number;
	if(task_ptr == nullptr)										return debug_print(os_nullptr, __func__, task_ptr, period_ms);
	if(period_ms == 0)											return debug_print(os_period_under_range, __func__, task_ptr, period_ms);
	if(period_ms > INT32_MAX)									return debug_print(os_period_over_range, __func__, task_ptr, period_ms);
	if(task_find(task_ptr, &slot_number))						return debug_print(os_not_found, __func__, task_ptr, period_ms);
	
	task_table[slot_number].period      = period_ms;
	task_table[slot_number].next_run_ms = hal_time_ms() + period_ms;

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

// ========================================
// Task control commands (remove, kill)
// ========================================

#if USE_CMD_TASK_REMOVE
	void remove_cmd(int argc, char * argv[]) {
		CMD_HELP("task_name:str");
	
		char task_name[100] = {0};
		size_t task_name_length = 0;
		if(parse_ascii_string(argv[1], task_name, &task_name_length, sizeof(task_name), 1)) return;

		for(int i=0; i<TASK_MAXCOUNT; i++) {
			if(task_table[i].task_ptr) {
				if(strcmp(task_name, task_get_name(task_table[i].task_ptr)) == 0) {
					LOGI("Found %d", i);
					task_remove(task_table[i].task_ptr);
					return;
				}
			}
		}

		LOGE("Not found");
	}
#endif
