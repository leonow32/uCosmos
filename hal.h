#ifndef UCOSMOS_HAL_H_
#define UCOSMOS_HAL_H_

#include "../_config/_config.h"
#include "../_config/uCosmos_config.h"
#include <stdio.h>
#include <inttypes.h>

void     hal_init(void);
void     hal_deinit(void);
uint64_t hal_time_us(void);
uint32_t hal_time_ms(void);
void     hal_sleep(uint32_t time_ms);
int      hal_getchar(void);

#if UCOSMOS_USE_COLORS
	// ANSI text format and color codes
	#define FORMAT_RESET		"\x1B[0m"
	#define FORMAT_BOLD   		"\x1B[1m"
	#define FORMAT_FAINT   		"\x1B[2m"
	#define FORMAT_ITALIC   	"\x1B[3m"
	#define FORMAT_UNDERLINE   	"\x1B[4m"
	#define FORMAT_BLINK_SLOW   "\x1B[5m"
	#define FORMAT_BLINK_FAST   "\x1B[6m"

	// Foreground colors
	#define TEXT_BLACK			"\x1B[30m"
	#define TEXT_RED			"\x1B[31m"
	#define TEXT_GREEN			"\x1B[32m"
	#define TEXT_YELLOW			"\x1B[33m"
	#define TEXT_BLUE			"\x1B[34m"
	#define TEXT_MAGENTA		"\x1B[35m"
	#define TEXT_CYAN			"\x1B[36m"
	#define TEXT_WHITE			"\x1B[37m"
	#define TEXT_BLACK_BRIGHT	"\x1B[90m"
	#define TEXT_RED_BRIGHT		"\x1B[91m"
	#define TEXT_GREEN_BRIGHT	"\x1B[92m"
	#define TEXT_YELLOW_BRIGHT	"\x1B[93m"
	#define TEXT_BLUE_BRIGHT	"\x1B[94m"
	#define TEXT_MAGENTA_BRIGHT	"\x1B[95m"
	#define TEXT_CYAN_BRIGHT	"\x1B[96m"
	#define TEXT_WHITE_BRIGHT	"\x1B[97m"

	// Background colors
	#define BACK_BLACK			"\x1B[40m"
	#define BACK_RED			"\x1B[41m"
	#define BACK_GREEN			"\x1B[42m"
	#define BACK_YELLOW			"\x1B[43m"
	#define BACK_BLUE			"\x1B[44m"
	#define BACK_MAGENTA		"\x1B[45m"
	#define BACK_CYAN			"\x1B[46m"
	#define BACK_WHITE			"\x1B[47m"
	#define BACK_BLACK_BRIGHT	"\x1B[100m"
	#define BACK_RED_BRIGHT		"\x1B[101m"
	#define BACK_GREEN_BRIGHT	"\x1B[102m"
	#define BACK_YELLOW_BRIGHT	"\x1B[103m"
	#define BACK_BLUE_BRIGHT	"\x1B[104m"
	#define BACK_MAGENTA_BRIGHT	"\x1B[105m"
	#define BACK_CYAN_BRIGHT	"\x1B[106m"
	#define BACK_WHITE_BRIGHT	"\x1B[107m"
#else
	#define FORMAT_RESET		""
	#define FORMAT_BOLD   		""
	#define FORMAT_FAINT   		""
	#define FORMAT_ITALIC   	""
	#define FORMAT_UNDERLINE   	""
	#define FORMAT_BLINK_SLOW   ""
	#define FORMAT_BLINK_FAST   ""

	#define TEXT_BLACK			""
	#define TEXT_RED			""
	#define TEXT_GREEN			""
	#define TEXT_YELLOW			""
	#define TEXT_BLUE			""
	#define TEXT_MAGENTA		""
	#define TEXT_CYAN			""
	#define TEXT_WHITE			""
	#define TEXT_BLACK_BRIGHT	""
	#define TEXT_RED_BRIGHT		""
	#define TEXT_GREEN_BRIGHT	""
	#define TEXT_YELLOW_BRIGHT	""
	#define TEXT_BLUE_BRIGHT	""
	#define TEXT_MAGENTA_BRIGHT	""
	#define TEXT_CYAN_BRIGHT	""
	#define TEXT_WHITE_BRIGHT	""

	#define BACK_BLACK			""
	#define BACK_RED			""
	#define BACK_GREEN			""
	#define BACK_YELLOW			""
	#define BACK_BLUE			""
	#define BACK_MAGENTA		""
	#define BACK_CYAN			""
	#define BACK_WHITE			""
	#define BACK_BLACK_BRIGHT	""
	#define BACK_RED_BRIGHT		""
	#define BACK_GREEN_BRIGHT	""
	#define BACK_YELLOW_BRIGHT	""
	#define BACK_BLUE_BRIGHT	""
	#define BACK_MAGENTA_BRIGHT	""
	#define BACK_CYAN_BRIGHT	""
	#define BACK_WHITE_BRIGHT	""
#endif

// Logs
#if ESP_PLATFORM
	#include "esp_log.h"
	#define LOGE(text, ...) ESP_LOGE(__FILE_NAME__, text, ##__VA_ARGS__)
	#define LOGW(text, ...) ESP_LOGW(__FILE_NAME__, text, ##__VA_ARGS__)
	#define LOGI(text, ...) ESP_LOGI(__FILE_NAME__, text, ##__VA_ARGS__)
	#define LOGD(text, ...) ESP_LOGD(__FILE_NAME__, text, ##__VA_ARGS__)
#elif PICO_RP2040 || PICO_RP2350
	#include "pico/stdlib.h"
	#define LOGE(text, ...) printf(TEXT_RED    "E (%" PRIu64 ") %s: " text FORMAT_RESET "\n", time_us_64() / 1000, __FILE_NAME__, ##__VA_ARGS__)
	#define LOGW(text, ...) printf(TEXT_YELLOW "W (%" PRIu64 ") %s: " text FORMAT_RESET "\n", time_us_64() / 1000, __FILE_NAME__, ##__VA_ARGS__)
	#define LOGI(text, ...) printf(TEXT_GREEN  "I (%" PRIu64 ") %s: " text FORMAT_RESET "\n", time_us_64() / 1000, __FILE_NAME__, ##__VA_ARGS__)
	#define LOGD(text, ...) printf(TEXT_WHITE  "D (%" PRIu64 ") %s: " text FORMAT_RESET "\n", time_us_64() / 1000, __FILE_NAME__, ##__VA_ARGS__)
#elif WIN32 || WIN64
	#define LOGE(text, ...) printf(TEXT_RED    "E (%" PRIu32 ") %s: " text FORMAT_RESET "\n", hal_time_ms(), __FILE_NAME__, ##__VA_ARGS__)
	#define LOGW(text, ...) printf(TEXT_YELLOW "W (%" PRIu32 ") %s: " text FORMAT_RESET "\n", hal_time_ms(), __FILE_NAME__, ##__VA_ARGS__)
	#define LOGI(text, ...) printf(TEXT_GREEN  "I (%" PRIu32 ") %s: " text FORMAT_RESET "\n", hal_time_ms(), __FILE_NAME__, ##__VA_ARGS__)
	#define LOGD(text, ...) printf(TEXT_WHITE  "D (%" PRIu32 ") %s: " text FORMAT_RESET "\n", hal_time_ms(), __FILE_NAME__, ##__VA_ARGS__)
#elif __linux__
	#define LOGE(text, ...) printf(TEXT_RED    "E (%" PRIu32 ") %s: " text FORMAT_RESET "\n", hal_time_ms(), __FILE_NAME__, ##__VA_ARGS__)
	#define LOGW(text, ...) printf(TEXT_YELLOW "W (%" PRIu32 ") %s: " text FORMAT_RESET "\n", hal_time_ms(), __FILE_NAME__, ##__VA_ARGS__)
	#define LOGI(text, ...) printf(TEXT_GREEN  "I (%" PRIu32 ") %s: " text FORMAT_RESET "\n", hal_time_ms(), __FILE_NAME__, ##__VA_ARGS__)
	#define LOGD(text, ...) printf(TEXT_WHITE  "D (%" PRIu32 ") %s: " text FORMAT_RESET "\n", hal_time_ms(), __FILE_NAME__, ##__VA_ARGS__)
#else
	#error "Platform not supported"
#endif

#endif