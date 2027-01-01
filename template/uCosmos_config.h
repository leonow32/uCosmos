// THIS IS A TEMPLATE FILE
// Read the readme.md file. This file should be modified to suit your needs.

#ifndef UCOSMOS_CONFIG_H_
#define UCOSMOS_CONFIG_H_

#define UCOSMOS_CONFIG_VERSION				261215

#if PRODUCT_DEMO

	// Task manager config
	#define TASK_MAXCOUNT					10				// Maximum number of tasks running simultaneously
	
	// Console config
	#define CONSOLE_USE						true			// Should a command-line task be launched automatically upon system startup
	#define CONSOLE_TASK_PERIOD_MS			20				// Time between console task execution
	#define CONSOLE_COMMAND_LENGTH			250				// Size of the command buffer in RAM
	#define CONSOLE_MAX_ARGC				11				// Max count of arguments, including command name
	#define CONSOLE_USE_AUTH				true			// Enable the second list of commands, available after prior authentication
	#define CONSOLE_USE_HELP				true			// Enable CMD_HELP macro in all commands which support it
	#define CONSOLE_USE_CTRL_Z				true			// CTRL-Z recalls the last used command

	// Available console commands
	#define USE_CMD_ALL						true			// Command "?" to display all the available commands
	#define USE_CMD_EXIT					true			// Command "exit" to close the system
	#define USE_CMD_TIME					true			// Command "time" to print the time
	#define USE_CMD_COLORS					true			// Command "colors" to demonstrate how to use text color and formatting features
	#define USE_CMD_SLEEP					true			// Command "sleep" to demonstrate how to use hal_sleep()
	#define USE_CMD_TASK_MONITOR			true			// Command "`" to print all running tasks
	#define USE_CMD_TASK_REMOVE				true			// Command `remove` for manually deleting a task
	#define USE_CMD_PARSE_DEMO				true			// Demo of argument parsers
	#define USE_CMD_TASK_DEMO				true			// Demo of tasks
	#define USE_CMD_AUTH					true			// Authentication command - for demonstration only!!!

	// Diagnostic tools for measuring task times
	#define DIAG_USE						true			// Include diagnostic functions to track the time spent by all the executed tasks
	#define DIAG_COUNT						20				// Maximum number of tasks to be tracked
	#define DIAG_SORT_BEFORE_PRINT			true			// Display tasks in order from most time-consuming

	// Other
	#define UCOSMOS_SPLASH_SCREEN			1				// 0: no splash screen, 1: basic ASCII, 2: UNICODE
	#define UCOSMOS_SPLASH_HELP				true			// Display help on the splash screen
	#define UCOSMOS_USE_COLORS				true			// Enable text color and formatting features

	#define OS_CONFIG_DONE
#endif

// ========================================
// Error handling
// ========================================

#ifndef OS_CONFIG_DONE
	#error "Missing config"
#endif

#endif /* UCOSMOS_CONFIG_H_ */
