#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>

namespace calibration {
constexpr uint32_t MAGIC = 0x534D4341, VERSION = 1;
constexpr uint64_t COMMIT = 0x43414C4942524154ULL;
struct alignas(8) Record {
  uint32_t magic = MAGIC, version = VERSION, generation = 0, signature = 0;
  int32_t travel[4] = {};
  uint16_t threshold[4] = {};
  uint16_t backoff = 0, currentPercent = 0, stepDelay = 0, reserved16 = 0;
  uint32_t checksum = 0, reserved32 = 0;
  uint64_t commit = COMMIT;
};
static_assert(sizeof(Record) == 64 && offsetof(Record, checksum) == 48 &&
              offsetof(Record, commit) == 56, "Stable calibration flash layout");
inline uint32_t crc32(const void* data, size_t size) {
  const uint8_t* bytes = static_cast<const uint8_t*>(data);
  uint32_t crc = 0xFFFFFFFF;
  while (size--) {
    crc ^= *bytes++;
    for (unsigned bit = 0; bit < 8; ++bit)
      crc = (crc >> 1) ^ ((crc & 1) ? 0xEDB88320U : 0);
  }
  return ~crc;
}
inline bool valid(const Record& record, uint32_t signature) {
  if (record.magic != MAGIC || record.version != VERSION || record.signature != signature ||
      record.commit != COMMIT || record.checksum != crc32(&record, offsetof(Record, checksum)))
    return false;
  if (!record.backoff || record.backoff > 1000 || record.currentPercent < 10 ||
      record.currentPercent > 100 || record.stepDelay < 100 || record.stepDelay > 5000) return false;
  for (unsigned axis = 0; axis < 4; ++axis)
    if (record.travel[axis] < 1000 || record.travel[axis] > 20000 ||
        record.threshold[axis] < 1 || record.threshold[axis] > 255) return false;
  return true;
}
inline int newest(const Record& first, const Record& second, uint32_t signature) {
  const bool a = valid(first, signature), b = valid(second, signature);
  if (!a) return b ? 1 : -1;
  if (!b) return 0;
  return int32_t(second.generation - first.generation) > 0 ? 1 : 0;
}

// Storage writes only the inactive page. The commit doubleword is written last.
template<class Storage>
bool save(Storage& storage, Record candidate, uint32_t signature) {
  Record first, second;
  storage.read(0, first);
  storage.read(1, second);
  const int previous = newest(first, second, signature);
  const unsigned target = previous == 0 ? 1 : 0;
  candidate.magic = MAGIC; candidate.version = VERSION; candidate.signature = signature;
  candidate.generation = previous < 0 ? 1 : (previous == 0 ? first.generation : second.generation) + 1;
  candidate.commit = COMMIT;
  candidate.checksum = crc32(&candidate, offsetof(Record, checksum));
  if (!valid(candidate, signature) || !storage.erase(target)) return false;
  const uint8_t* bytes = reinterpret_cast<const uint8_t*>(&candidate);
  for (unsigned offset = 0; offset < sizeof(Record); offset += 8) {
    uint64_t word;
    memcpy(&word, bytes + offset, sizeof(word));
    if (!storage.program(target, offset, word)) return false;
  }
  Record verified;
  storage.read(target, verified);
  return valid(verified, signature) && !memcmp(&verified, &candidate, sizeof(Record));
}
}
