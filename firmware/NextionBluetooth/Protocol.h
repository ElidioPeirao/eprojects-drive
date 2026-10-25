#pragma once
#include <Arduino.h>
// Aceita somente quadros @COMANDO\n; ignora mensagens binarias de boot do Nextion.
class CommandParser {
 public:
  bool feed(uint8_t byte) {
    if (byte == '@') { active = true; used = 0; return false; }
    if (!active) return false;
    if (byte == '\r') return false;
    if (byte == '\n') { line[used] = 0; active = false; return used > 0; }
    if (byte < 32 || byte > 126 || used >= sizeof(line)-1) {
      active = false; used = 0; return false;
    }
    line[used++] = static_cast<char>(byte); return false;
  }
  bool receiving() const { return active; }
  const char *value() const { return line; }
 private:
  bool active = false;
  size_t used = 0;
  char line[80] = {};
};
// Nunca permite que nomes remotos injetem comandos no Nextion.
inline String safeText(const String &input, size_t limit = 54) {
  String out;
  for (size_t i = 0; i < input.length() && out.length() < limit; ++i) {
    const uint8_t c = input[i];
    out += (c >= 32 && c <= 126 && c != '"' && c != '\\') ? static_cast<char>(c) : '?';
  }
  return out;
}
