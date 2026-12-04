#pragma once
// Mise a jour du firmware ESP32-S3 depuis la carte microSD (variante waveshare_game_sd).
// Au demarrage : si /MAJ/firmware.bin existe sur la SD, il est verifie puis installe dans
// l'autre emplacement d'application (table de partitions a deux emplacements), le fichier est
// efface apres succes et la carte redemarre. Sans fichier (ou sans SD), rien ne change :
// le jeu demarre normalement et les medias de la SD restent utilises comme avant.
// Active seulement avec -DSD_FW_UPDATE=1.
#ifdef SD_FW_UPDATE
#include <Arduino.h>
#include <SD_MMC.h>
#include <Update.h>
#include <Preferences.h>

namespace sdupdate {
constexpr const char* PATH = "/MAJ/firmware.bin";
constexpr size_t MIN_SIZE = 256 * 1024;       // un firmware complet fait toujours plus que cela
constexpr size_t MAX_SIZE = 0x300000;         // taille d'un emplacement d'application (3 Mo)
constexpr uint16_t CHIP_ESP32S3 = 9;          // identifiant de puce dans l'en-tete de l'image

using Progress = void (*)(const char*, unsigned);

inline bool mountSd() {
  if (!SD_MMC.setPins(1, 44, 17)) return false;
  if (SD_MMC.begin("/sdcard", true, false, 20000)) return true;
  SD_MMC.end();
  if (!SD_MMC.setPins(1, 44, 17)) return false;
  if (SD_MMC.begin("/sdcard", true, false, 10000)) return true;
  SD_MMC.end();
  return false;
}

// Signature du fichier (taille + date) : evite de reessayer en boucle un fichier deja refuse
// ou deja installe mais impossible a effacer (carte protegee en ecriture).
inline uint64_t signature(File& f) { return ((uint64_t)f.size() << 32) ^ (uint64_t)f.getLastWrite(); }

inline void run(Progress progress) {
  if (!mountSd()) return;                                   // pas de carte : demarrage normal
  if (!SD_MMC.exists(PATH)) { SD_MMC.end(); return; }       // pas de fichier : demarrage normal
  File f = SD_MMC.open(PATH, FILE_READ);
  if (!f || f.isDirectory()) { if (f) f.close(); SD_MMC.end(); return; }

  Preferences prefs;
  prefs.begin("sdupd", false);
  const uint64_t sig = signature(f);
  if (prefs.getULong64("skip", 0) == sig) {                 // deja refuse / deja installe
    Serial.println("MAJ SD: fichier deja traite, ignore");
    f.close(); SD_MMC.end(); prefs.end(); return;
  }

  const size_t size = f.size();
  const char* error = nullptr;
  uint8_t head[16] = {0};
  if (size < MIN_SIZE) error = "FICHIER TROP PETIT";
  else if (size > MAX_SIZE) error = "FICHIER TROP GROS";
  else if (f.read(head, sizeof(head)) != sizeof(head) || head[0] != 0xE9) error = "PAS UN FIRMWARE";
  else if ((uint16_t)(head[12] | (head[13] << 8)) != CHIP_ESP32S3) error = "AUTRE CARTE";   // ex. fichier de la SKR
  if (!error) {
    f.seek(0);
    if (!Update.begin(size)) error = "PAS DE PLACE";
  }
  if (!error) {
    Serial.printf("MAJ SD: installation de %u octets\n", (unsigned)size);
    progress("MISE A JOUR", 0);
    static uint8_t buf[4096];
    size_t done = 0; unsigned lastPct = 0;
    while (done < size) {
      const size_t n = f.read(buf, sizeof(buf));
      if (n == 0) { error = "LECTURE SD"; break; }
      if (Update.write(buf, n) != n) { error = "ECRITURE FLASH"; break; }
      done += n;
      const unsigned pct = (unsigned)((uint64_t)done * 100 / size);
      if (pct >= lastPct + 10) { lastPct = pct; progress("MISE A JOUR", pct); }
    }
    if (!error && !Update.end()) error = "FIRMWARE INVALIDE";
    if (error) Update.abort();
  }

  if (error) {
    Serial.printf("MAJ SD: ECHEC (%s) - ancien firmware conserve\n", error);
    prefs.putULong64("skip", sig);                          // ne pas reessayer en boucle ; le fichier reste sur la SD
    progress(error, 0);
    delay(4000);
    f.close(); SD_MMC.end(); prefs.end();
    return;                                                 // le jeu demarre avec l'ancien firmware
  }

  f.close();
  const bool erased = SD_MMC.remove(PATH);                  // efface seulement apres succes
  if (!erased) prefs.putULong64("skip", sig);               // carte protegee : ne pas reinstaller en boucle
  else prefs.remove("skip");
  prefs.end();
  SD_MMC.end();
  Serial.println(erased ? "MAJ SD: OK, fichier efface, redemarrage" : "MAJ SD: OK (fichier non efface), redemarrage");
  progress("MAJ OK", 100);
  delay(1500);
  ESP.restart();
}
}  // namespace sdupdate
#endif
