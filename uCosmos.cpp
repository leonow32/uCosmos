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
		printf(TEXT_YELLOW "       ╭───╮╭───╮╭───╮╭─┬─╮╭───╮╭───╮\n");
		printf(TEXT_YELLOW "       │    │   ││    │ │ ││   ││\n");
		printf(TEXT_YELLOW "  ╷   ╷│    │   │╰───╮│   ││   │╰───╮\n");
		printf(TEXT_YELLOW "  │   ││    │   │    ││   ││   │    │\n");
		printf(TEXT_YELLOW "  ├───╯╰───╯╰───╯╰───╯╵   ╵╰───╯╰───╯\n");
		printf(TEXT_CYAN "──" TEXT_YELLOW "│" TEXT_CYAN "────────────────────────────────────\n");
		printf(TEXT_CYAN_BRIGHT "System version: " TEXT_CYAN "%d.%d.%d" FORMAT_RESET "\n\n", UCOSMOS_VERSION_MAJOR, UCOSMOS_VERSION_MINOR, UCOSMOS_VERSION_PATCH);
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
}
