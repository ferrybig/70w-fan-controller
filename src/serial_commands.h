#ifndef SERIAL_COMMANDS_H
#define SERIAL_COMMANDS_H

#include "config.h"
#include "state.h"

struct serial_state {
  char commandBuffer[CMD_BUFFER_SIZE];
  uint8_t commandIndex;
  bool commandIgnored;
};

extern struct serial_state serial;

void serial_init();
void serial_update();

#endif