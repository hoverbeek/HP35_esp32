#pragma once

namespace hp35keyboard {
bool handleCommand(const char* line);
bool radioOn();
void poll(void (*onKey)(char));
}
