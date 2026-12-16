#include "../_config/_config.h"
#include "uCosmos.h"

void uCosmos_init(void) {
	hal_init();
	LOGI("init");

	#if UCOSMOS_SPLASH_SCREEN == 1
		printf(TEXT_YELLOW "              __________  _____ __  _______  _____ \n");
		printf(TEXT_YELLOW "       __  __/ ____/ __ \\/ ___//  |/  / __ \\/ ___/ \n");
		printf(TEXT_YELLOW "      / / / / /   / / / /\\__ \\/ /|_/ / / / /\\__ \\  \n");
		printf(TEXT_YELLOW "     / /_/ / /___/ /_/ /___/ / /  / / /_/ /___/ /  \n");
		printf(TEXT_YELLOW "    / ____/\\____/\\____//____/_/  /_/\\____//____/   \n");
		printf(TEXT_CYAN "----" TEXT_YELLOW "\\/" TEXT_CYAN);
		for(uint8_t i=0; i<48; i++) printf("-");
		printf("\n" TEXT_CYAN_BRIGHT "System version: " TEXT_CYAN "%d.%d.%d" FORMAT_RESET "\n\n", UCOSMOS_VERSION_MAJOR, UCOSMOS_VERSION_MINOR, UCOSMOS_VERSION_PATCH);
	#elif UCOSMOS_SPLASH_SCREEN == 2
		printf("\n");
		printf(TEXT_YELLOW_BRIGHT "       ╭───╮╭───╮╭───╮╭─┬─╮╭───╮╭───╮  \n");
		printf(TEXT_YELLOW_BRIGHT "       │    │   ││    │ │ ││   ││      \n");
		printf(TEXT_YELLOW_BRIGHT "  ╷   ╷│    │   │╰───╮│ ╵ ││   │╰───╮  \n");
		printf(TEXT_YELLOW_BRIGHT "  │   ││    │   │    ││   ││   │    │  \n");
		printf(TEXT_YELLOW_BRIGHT "  ├───╯╰───╯╰───╯╰───╯╵   ╵╰───╯╰───╯  \n");
		printf(TEXT_CYAN_BRIGHT "──" TEXT_YELLOW_BRIGHT "│" TEXT_CYAN_BRIGHT "────────────────────────────────────\n");
		printf(TEXT_CYAN_BRIGHT "System version: %d.%d.%d" FORMAT_RESET "\n\n", UCOSMOS_VERSION_MAJOR, UCOSMOS_VERSION_MINOR, UCOSMOS_VERSION_PATCH);
	#endif

	#if UCOSMOS_SPLASH_HELP
		#if USE_CMD_ALL
			printf(FORMAT_RESET "Type " TEXT_YELLOW_BRIGHT "?" FORMAT_RESET " to see the command list\n");
		#endif
		#if USE_CMD_TASK_MONITOR
			printf(FORMAT_RESET "Type " TEXT_YELLOW_BRIGHT "`" FORMAT_RESET " to run the task monitor\n");
		#endif
		#if USE_CMD_EXIT
			printf(FORMAT_RESET "Type " TEXT_YELLOW_BRIGHT "exit" FORMAT_RESET " to shut down the system\n");
		#endif
		printf("\n");
	#endif
	
	task_init();

	#if CONSOLE_USE
		console_init();
	#endif
}

void uCosmos_deinit(void) {
	task_deinit();
}

void uCosmos_scheduler(void) {
	task_scheduler();
	hal_deinit();
}
