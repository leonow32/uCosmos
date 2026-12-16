#include "hal.h"

#if ESP_PLATFORM
	#include "freertos/FreeRTOS.h"
	#include "freertos/semphr.h"
	#include "esp_timer.h"
	#include "driver/uart.h"

	void hal_init(void) {
		return;
	}

	void hal_deinit(void) {
		return;
	}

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
		return chr == EOF ? -1 : chr;
	}

	static SemaphoreHandle_t  hal_wakeup = nullptr;
	static esp_timer_handle_t hal_timer  = nullptr;

	static void scheduler_sleep_cb(void * arg) {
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
		
		ESP_ERROR_CHECK(esp_timer_start_once(hal_timer, uint64_t(time_ms) * 1000));
		xSemaphoreTake(hal_wakeup, portMAX_DELAY);									// Block, so that other FreeRTOS tasks (including idle) can run
	}

#elif PICO_RP2040 || PICO_RP2350
	#include "pico/time.h"
	#include "hardware/sync.h"

	void hal_init(void) {
		return;
	}

	void hal_deinit(void) {
		return;
	}

	uint64_t hal_time_us(void) {
		return time_us_64();
	}

	uint32_t hal_time_ms(void) {
		return uint32_t(hal_time_us() / 1000);
	}

	int hal_getchar(void) {
		int chr = getchar_timeout_us(0);
		return chr == PICO_ERROR_TIMEOUT ? -1 : chr;
	}

	void hal_sleep(uint32_t time_ms) {
		if(time_ms == 0) return;
		absolute_time_t deadline = make_timeout_time_ms(time_ms);
		while(!best_effort_wfe_or_timeout(deadline));								// Sleep with WFE until the deadline is reached
	}

#elif WIN32 || WIN64
	#include <conio.h>
	#include <chrono>
	#include <thread>
	#include <windows.h>

	static const auto hal_start_time = std::chrono::steady_clock::now();

	void hal_init(void) {
		HANDLE output_handle = GetStdHandle(STD_OUTPUT_HANDLE);
		DWORD console_mode;
		if(output_handle != nullptr &&
			output_handle != INVALID_HANDLE_VALUE &&
			GetConsoleMode(output_handle, &console_mode) &&
			!SetConsoleOutputCP(CP_UTF8)) {
			LOGE("SetConsoleOutputCP failed (error %lu)", GetLastError());
		}
	}

	void hal_deinit(void) {
		return;
	}

	uint64_t hal_time_us(void) {
		auto elapsed = std::chrono::steady_clock::now() - hal_start_time;
		return uint64_t(std::chrono::duration_cast<std::chrono::microseconds>(elapsed).count());
	}

	uint32_t hal_time_ms(void) {
		return uint32_t(hal_time_us() / 1000);
	}

	int hal_getchar(void) {
		return _kbhit() ? _getch() : -1;
	}

	void hal_sleep(uint32_t time_ms) {
		std::this_thread::sleep_for(std::chrono::milliseconds(time_ms));
	}
#elif __linux__
	#include <chrono>	
	#include <fcntl.h>
	#include <termios.h>
	#include <time.h>
	#include <unistd.h>

	static const auto hal_start_time = std::chrono::steady_clock::now();

	static struct termios hal_tty_original;										// Terminal settings saved before hal_init() changed them
	static bool           hal_tty_saved   = false;
	static int            hal_fcntl_original;										// stdin file status flags saved before hal_init() changed them
	static bool           hal_fcntl_saved = false;

	void hal_init(void) {
		if(tcgetattr(STDIN_FILENO, &hal_tty_original) == 0) {						// Only if stdin is a terminal
			hal_tty_saved = true;
			struct termios tty = hal_tty_original;
			tty.c_lflag &= ~(ICANON | ECHO);										// Disable canonical mode and echo
			tty.c_cc[VSUSP] = _POSIX_VDISABLE;										// Pass CTRL-Z through instead of suspending the process
			tcsetattr(STDIN_FILENO, TCSANOW, &tty);
		}

		hal_fcntl_original = fcntl(STDIN_FILENO, F_GETFL);
		if(hal_fcntl_original != -1) {
			hal_fcntl_saved = true;
			fcntl(STDIN_FILENO, F_SETFL, hal_fcntl_original | O_NONBLOCK);			// Set stdin to non-blocking mode, keep other flags
		}
	}

	void hal_deinit(void) {
		fflush(stdout);

		if(hal_fcntl_saved) {														// Restore blocking mode - stdin is shared with the parent shell
			fcntl(STDIN_FILENO, F_SETFL, hal_fcntl_original);
			hal_fcntl_saved = false;
		}

		if(hal_tty_saved) {															// Restore canonical mode, echo and CTRL-Z, discard unread input
			tcsetattr(STDIN_FILENO, TCSAFLUSH, &hal_tty_original);
			hal_tty_saved = false;
		}
	}

	uint64_t hal_time_us(void) {
		auto elapsed = std::chrono::steady_clock::now() - hal_start_time;
		return uint64_t(std::chrono::duration_cast<std::chrono::microseconds>(elapsed).count());
	}

	uint32_t hal_time_ms(void) {
		return uint32_t(hal_time_us() / 1000);
	}

	int hal_getchar(void) {
		int chr = getchar();
		return chr == EOF ? -1 : chr;
	}

	void hal_sleep(uint32_t time_ms) {
		if(time_ms == 0) return;
		usleep(time_ms * 1000);
	}
#else
	#error "Platform not supported"
#endif