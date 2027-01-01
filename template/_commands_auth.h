// THIS IS A TEMPLATE FILE
// Read the readme.md file. This file should be modified to suit your needs.

#ifndef INTERPRETER_COMMANDS_AUTH_H_
#define INTERPRETER_COMMANDS_AUTH_H_

#include "_config/_config.h"
#include "uCosmos/console.h"
#include "uCosmos/commands.h"

const command_struct command_auth_list[] = {
	{"auth_check",		auth_check_cmd},
};

#endif
