// THIS IS A TEMPLATE FILE
// Read the readme.md file. This file should be modified to suit your needs.

#ifndef INTERPRETER_COMMANDS_H_
#define INTERPRETER_COMMANDS_H_

#include "_config/_config.h"
#include "uCosmos/console.h"
#include "uCosmos/commands.h"

#if COMPONENT_CIPHER_AES128
	#include "cipher_aes128/aes128_demo.h"
#endif

#if COMPONENT_CIPHER_SBOX
	#include "cipher_sbox/sbox_demo.h"
#endif

#if COMPONENT_CRC
	#include "crc/crc_demo.h"
#endif

#if COMPONENT_TOOLS_ESP32
	#include "tools_esp32/tools_esp32.h"
#endif

#if COMPONENT_TOOLS_RP
	#include "tools_rp/tools_rp.h"
#endif

const command_struct command_list[] = {
	#include "uCosmos/commands.hxx"

	#if COMPONENT_CIPHER_AES128
		#include "cipher_aes128/aes128_demo.hxx"
	#endif
	
	#if COMPONENT_CIPHER_SBOX
		#include "cipher_sbox/sbox_demo.hxx"
	#endif

	#if COMPONENT_CRC
		#include "crc/crc_demo.hxx"
	#endif

	#if COMPONENT_TOOLS_ESP32
		#include "tools_esp32/tools_esp32.hxx"
	#endif

	#if COMPONENT_TOOLS_RP
		#include "tools_rp/tools_rp.hxx"
	#endif
};

#endif
