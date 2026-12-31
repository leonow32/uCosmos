#ifndef UCOSMOS_TASK_H
#define UCOSMOS_TASK_H

#include "_config/_config.h"
#include "_config/uCosmos_config.h"
#include "hal.h"
#include <cstdio>
#include <inttypes.h>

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
	os_period_under_range,
	os_period_over_range,
};

struct task_control_t {														// Task control structure
	void (*task_ptr)(run_mode_t);											// Pointer to the task which has to be executed
	uint32_t period;
	uint32_t next_run_ms;
};

// Task management
void task_init(void);
void task_deinit(void);
void task_scheduler(void);
os_t task_add(void (*task_ptr)(run_mode_t), uint32_t period_ms);
os_t task_remove(void (*task_ptr)(run_mode_t));
os_t task_period_change(void (*task_ptr)(run_mode_t), uint32_t period_ms);
bool task_is_running(void (*task_ptr)(run_mode_t));
const char * task_get_name(void (*task_ptr)(run_mode_t));
extern const char * task_name;

#if USE_CMD_TASK_MONITOR
	void task_monitor_cmd(int argc, char * argv[]);
#endif

#if DIAG_USE
	void diag_clear_cmd(int argc, char * argv[]);
#endif

#if USE_CMD_TASK_REMOVE
	void remove_cmd(int argc, char * argv[]);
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
			time_begin = hal_time_us();
		}

		void end(void) {
			time_end = hal_time_us();
		}

		uint64_t get(void) {
			return time_end ? (time_end - time_begin) : (hal_time_us() - time_begin);
		}

		void print(const char * text = nullptr) {
			uint64_t time_elapsed = get();
			uint64_t milliseconds = time_elapsed / 1000;
			uint16_t microseconds = uint16_t(time_elapsed % 1000);
			printf("%s%s%" PRIu64 ".%03" PRIu16 " ms\n", text ? text : "", text ? ": " : "", milliseconds, microseconds);
		}
};

#endif
