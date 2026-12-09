#ifndef UCOSMOS_COMMANDS_H_
#define UCOSMOS_COMMANDS_H_

#include "../_config/_config.h"
#include "../_config/uCosmos_config.h"
#include "task.h"

#if USE_CMD_EXIT
	void exit_cmd(int argc, char * argv[]);
#endif

// Task control commands
#if USE_CMD_TASK_COMMANDS
	void task_add_cmd(int argc, char * argv[]);
	void task_remove_cmd(int argc, char * argv[]);
	void task_period_change_cmd(int argc, char * argv[]);
	void task_exe_cmd(int argc, char * argv[]);
#endif

// System time
#if USE_CMD_TIME
	void time_print_cmd(int argc, char * argv[]);
#endif

// Demonstration tasks
#if USE_CMD_TASK_DEMO
	void demo1_task(run_mode_t run_mode);
	void demo2_task(run_mode_t run_mode);
	void demo1_add_cmd(int argc, char * argv[]);
	void demo2_add_cmd(int argc, char * argv[]);
	void demo1_remove_cmd(int argc, char * argv[]);
	void demo2_remove_cmd(int argc, char * argv[]);
#endif

#if USE_CMD_PARSE_DEMO
	void args_cmd(int argc, char * argv[]);
	void echo_cmd(int argc, char * argv[]);

	void dec8_cmd(int argc, char * argv[]);
	void dec16_cmd(int argc, char * argv[]);
	void dec32_cmd(int argc, char * argv[]);
	void dec64_cmd(int argc, char * argv[]);

	void hex8_cmd(int argc, char * argv[]);
	void hex16_cmd(int argc, char * argv[]);
	void hex32_cmd(int argc, char * argv[]);
	void hex64_cmd(int argc, char * argv[]);

	void bin8_cmd(int argc, char * argv[]);
	void bin16_cmd(int argc, char * argv[]);
	void bin32_cmd(int argc, char * argv[]);
	void bin64_cmd(int argc, char * argv[]);

	void int8_cmd(int argc, char * argv[]);
	void int16_cmd(int argc, char * argv[]);
	void int32_cmd(int argc, char * argv[]);
	void int64_cmd(int argc, char * argv[]);

	void float_cmd(int argc, char * argv[]);
	void double_cmd(int argc, char * argv[]);

	void ascstr_cmd(int argc, char * argv[]);
	void ascchr_cmd(int argc, char * argv[]);
	
	void hexstr_cmd(int argc, char * argv[]);
	void timestr_cmd(int argc, char * argv[]);

	void wrong1_cmd(int argc, char * argv[]);
	void wrong2_cmd(int argc, char * argv[]);
	void wrong3_cmd(int argc, char * argv[]);
	void wrong4_cmd(int argc, char * argv[]);
#endif

#if USE_CMD_COLORS
	void colors_cmd(int argc, char * argv[]);
#endif

#if USE_CMD_SLEEP
	void sleep_cmd(int argc, char * argv[]);
#endif

#if USE_CMD_AUTH
	void auth_cmd(int argc, char * argv[]);
	void auth_check_cmd(int argc, char * argv[]); 
#endif

#endif
