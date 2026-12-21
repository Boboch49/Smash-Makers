#pragma once
// Volumes par jeu sauvegardes dans la flash de la SKR (emulation EEPROM du coeur STM32, derniere page).
// Ecriture uniquement depuis le menu service (moteurs coupes) ou en PAUSE par USB : l'effacement de page
// bloque le processeur environ 20 ms.
// Les valeurs par defaut du Studio sont memorisees avec la sauvegarde : si le Studio change un defaut
// et que l'on recompile, la sauvegarde est ignoree et les nouveaux defauts du Studio s'appliquent.
#include <EEPROM.h>   // bibliotheque EEPROM du coeur STM32 (fournit utility/stm32_eeprom.h)
#ifndef SOUND_VOL_SMASH
#define SOUND_VOL_SMASH 65
#endif
#ifndef SOUND_VOL_HOCKEY
#define SOUND_VOL_HOCKEY 65
#endif
#ifndef SOUND_VOL_STRANGE
#define SOUND_VOL_STRANGE 65
#endif
namespace service_store {
constexpr uint8_t GAMES = 3;
constexpr uint8_t DEFAULTS[GAMES] = {SOUND_VOL_SMASH, SOUND_VOL_HOCKEY, SOUND_VOL_STRANGE};
constexpr uint8_t MAGIC0 = 0x53, MAGIC1 = 0x56;   // "SV"
constexpr uint8_t SIZE = 2 + 2 * GAMES + 1;
inline uint8_t sum(const uint8_t *b) { uint8_t c = 0xA5; for (uint8_t i = 0; i < SIZE - 1; ++i) c = uint8_t((c << 1 | c >> 7) ^ b[i]); return c; }
inline bool load(uint8_t *volume) {
  uint8_t b[SIZE];
  for (uint8_t i = 0; i < SIZE; ++i) b[i] = eeprom_read_byte(i);
  if (b[0] != MAGIC0 || b[1] != MAGIC1 || b[SIZE - 1] != sum(b)) return false;
  for (uint8_t g = 0; g < GAMES; ++g) if (b[2 + g] != DEFAULTS[g] || b[2 + GAMES + g] > 100) return false;
  for (uint8_t g = 0; g < GAMES; ++g) volume[g] = b[2 + GAMES + g];
  return true;
}
// Derniere erreur (texte court, 15 caracteres max) : octets 32 a 49 de la meme page.
constexpr uint8_t ERR_AT = 32, ERR_LEN = 16;
inline bool loadError(char *text) {
  if (eeprom_read_byte(ERR_AT) != 0x45 || eeprom_read_byte(ERR_AT + 1) != 0x52) { text[0] = 0; return false; }
  for (uint8_t i = 0; i < ERR_LEN; ++i) { const uint8_t c = eeprom_read_byte(ERR_AT + 2 + i); text[i] = (c >= 32 && c <= 126) ? char(c) : 0; }
  text[ERR_LEN - 1] = 0; return text[0] != 0;
}
inline void saveError(const char *text) {      // texte vide = effacer
  eeprom_buffer_fill();
  eeprom_buffered_write_byte(ERR_AT, text[0] ? 0x45 : 0xFF); eeprom_buffered_write_byte(ERR_AT + 1, text[0] ? 0x52 : 0xFF);
  bool end = false;
  for (uint8_t i = 0; i < ERR_LEN; ++i) { if (!text[i]) end = true; eeprom_buffered_write_byte(ERR_AT + 2 + i, end ? 0 : uint8_t(text[i])); }
  eeprom_buffer_flush();
}
inline void save(const uint8_t *volume) {
  uint8_t b[SIZE] = {MAGIC0, MAGIC1};
  for (uint8_t g = 0; g < GAMES; ++g) { b[2 + g] = DEFAULTS[g]; b[2 + GAMES + g] = volume[g] > 100 ? 100 : volume[g]; }
  b[SIZE - 1] = sum(b);
  eeprom_buffer_fill();
  for (uint8_t i = 0; i < SIZE; ++i) eeprom_buffered_write_byte(i, b[i]);
  eeprom_buffer_flush();                       // une seule ecriture de page
}
}
