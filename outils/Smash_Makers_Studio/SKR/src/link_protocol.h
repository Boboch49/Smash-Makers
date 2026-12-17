#pragma once
// SMASH MAKERS - protocole binaire commun SKR <-> ESP32-S3 (fichier IDENTIQUE dans SKR/src et ESP32/src).
// Enveloppe : A5 5A | version | type | seq_id (2) | longueur | contenu (0..MAX_PAYLOAD) | CRC-16/CCITT (2)
// Le CRC couvre version, type, seq_id, longueur et contenu. Nombres en petit-boutiste, sans remplissage.
// Etape 1 de la refonte : les trames d'aujourd'hui (etat SKR 108 octets, accuse ESP32 30 octets) voyagent
// telles quelles dans le contenu (types LEGACY_*). Les types 0x10.. et 0x20.. sont reserves aux etapes suivantes.
#include <stdint.h>
#include <stddef.h>
#include <string.h>
namespace smash_wire {
constexpr uint32_t LINK_BAUDRATE = 921600;
constexpr uint8_t SOF0 = 0xA5, SOF1 = 0x5A, VERSION = 1;
constexpr uint8_t MAX_PAYLOAD = 128;
constexpr uint8_t OVERHEAD = 9;   // 2 debut + version + type + 2 seq + longueur + 2 CRC
enum Type : uint8_t {
  LEGACY_STATE = 0x01,  // SKR -> ESP32 : trame d'etat actuelle (display_protocol.h)
  LEGACY_ACK = 0x02,    // ESP32 -> SKR : accuse actuel (display_protocol.h)
  // Etapes suivantes (reserve) : SKR -> ESP32
  TELEMETRY = 0x10, BALL_EVENT = 0x11, INPUT_EVENT = 0x12, FAULT_EVENT = 0x13, HELLO = 0x14,
  // Etapes suivantes (reserve) : ESP32 -> SKR
  BALL_START = 0x20, BALL_REDIRECT = 0x21, BALL_RUNOUT_Y = 0x22, CANCEL_SEGMENT = 0x23, ARM_IMPACT = 0x24,
  AI_PADDLE = 0x25, STATE_REQUEST = 0x26, LED = 0x27, SETTING = 0x28, HEARTBEAT = 0x2F
};
// CRC-16/CCITT-FALSE (polynome 0x1021, depart 0xFFFF).
inline uint16_t crc16(const uint8_t *p, size_t n, uint16_t c = 0xFFFF) {
  while (n--) { c ^= uint16_t(*p++) << 8; for (uint8_t b = 0; b < 8; ++b) c = (c & 0x8000) ? uint16_t((c << 1) ^ 0x1021) : uint16_t(c << 1); }
  return c;
}
// Numero de sequence plus recent que le dernier execute, rebouclage 65535 -> 0 compris.
inline bool seqNewer(uint16_t candidate, uint16_t last) { return int16_t(uint16_t(candidate - last)) > 0; }
// Ecrit une trame complete dans out (taille OVERHEAD + len) ; renvoie sa longueur, 0 si contenu trop long.
inline size_t encode(uint8_t type, uint16_t seq, const uint8_t *payload, uint8_t len, uint8_t *out) {
  if (len > MAX_PAYLOAD) return 0;
  out[0] = SOF0; out[1] = SOF1; out[2] = VERSION; out[3] = type;
  out[4] = uint8_t(seq); out[5] = uint8_t(seq >> 8); out[6] = len;
  if (len) memcpy(out + 7, payload, len);
  const uint16_t c = crc16(out + 2, size_t(5) + len);
  out[7 + len] = uint8_t(c); out[8 + len] = uint8_t(c >> 8);
  return size_t(OVERHEAD) + len;
}
struct Frame { uint8_t type = 0; uint16_t seq = 0; uint8_t len = 0; uint8_t data[MAX_PAYLOAD] = {}; };
struct Stats { uint32_t frames = 0, crcErrors = 0, badVersion = 0, oversize = 0; };
// Lecteur octet par octet : aucune allocation, aucune attente. push() renvoie true quand une trame valide est prete.
class Parser {
  uint8_t buf[OVERHEAD + MAX_PAYLOAD] = {};
  uint16_t n = 0;
public:
  Stats stats;
  void reset() { n = 0; }
  bool push(uint8_t b, Frame &f) {
    if (n == 0) { if (b == SOF0) buf[n++] = b; return false; }
    if (n == 1) { if (b == SOF1) buf[n++] = b; else n = (b == SOF0) ? 1 : 0; return false; }
    buf[n++] = b;
    if (n == 3 && b != VERSION) { ++stats.badVersion; n = 0; return false; }
    if (n == 7 && buf[6] > MAX_PAYLOAD) { ++stats.oversize; n = 0; return false; }
    if (n < 7 || n < uint16_t(OVERHEAD + buf[6])) return false;
    const uint8_t len = buf[6];
    const uint16_t got = uint16_t(buf[7 + len] | (uint16_t(buf[8 + len]) << 8));
    n = 0;
    if (crc16(buf + 2, size_t(5) + len) != got) { ++stats.crcErrors; return false; }
    f.type = buf[3]; f.seq = uint16_t(buf[4] | (uint16_t(buf[5]) << 8)); f.len = len;
    if (len) memcpy(f.data, buf + 7, len);
    ++stats.frames;
    return true;
  }
};
}  // namespace smash_wire
