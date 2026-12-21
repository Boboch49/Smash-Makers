#pragma once
// SMASH MAKERS - protocole binaire commun SKR <-> ESP32-S3 (fichier IDENTIQUE dans SKR/src et ESP32/src).
// Enveloppe : A5 5A | version | type | seq_id (2) | longueur | contenu (0..MAX_PAYLOAD) | CRC-16/CCITT (2)
// Le CRC couvre version, type, seq_id, longueur et contenu. Nombres en petit-boutiste, sans remplissage.
// Etape 1 : les trames d'aujourd'hui (etat SKR 108 octets, accuse ESP32 30 octets) voyagent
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
  AI_PADDLE = 0x25, STATE_REQUEST = 0x26, LED = 0x27, SETTING = 0x28, ESP_TEXT = 0x2D, ESP_DIAG = 0x2E, HEARTBEAT = 0x2F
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
// ---------------------------------------------------------------------------------------------------------
// Etape 2 de la refonte : contenu des trames SKR -> ESP32 (TELEMETRY 100 Hz et evenements).
// Ecriture/lecture champ par champ en petit-boutiste : aucune dependance a l'alignement des structures.
// ---------------------------------------------------------------------------------------------------------
namespace smash_wire {
enum MachineState : uint8_t { ST_BOOT = 0, ST_HOMING = 1, ST_READY = 2, ST_PLAYING = 3, ST_PAUSED = 4, ST_SERVICE = 5, ST_FAULT = 6 };
enum TelemetryFlag : uint16_t {
  TF_REFERENCED = 1u << 0, TF_WAIT_SERVE = 1u << 1, TF_BALL_ACTIVE = 1u << 2, TF_RUNOUT = 1u << 3,
  TF_REPOSITION = 1u << 4, TF_MATCH_OVER = 1u << 5, TF_WARM = 1u << 6, TF_HOT = 1u << 7,
  TF_TMC_FAULT = 1u << 8, TF_STOP_BUTTON = 1u << 9, TF_ESP_SEEN = 1u << 10
};
enum ButtonBit : uint8_t { BTN_1P = 1, BTN_2P = 2, BTN_MODE = 4, BTN_SELECT = 8 };
enum BallEventKind : uint8_t {
  BE_LINE = 1,          // balle arrivee sur la ligne d'une raquette (avant la decision frappe / rate)
  BE_HIT = 2,           // frappe : la raquette a touche, balle renvoyee
  BE_POST = 3,          // raquette ratee hors du but au HOCKEY : la balle repart
  BE_RUNOUT_START = 4,  // raquette ratee : sortie de balle vers le fond
  BE_RUNOUT_DONE = 5,   // sortie terminee
  BE_POINT = 6,         // point accorde (side = joueur qui marque)
  BE_WALL = 7,          // rebond sur un mur (side 1 = mur A cote Y bas, 2 = mur B cote Y haut)
  BE_REFUSED = 8        // trajet refuse par la SKR
};
enum InputKind : uint8_t {
  IN_PRESS = 1, IN_RELEASE = 2, IN_LONG = 3,
  IN_MENU = 4,         // etape 5a : entree reellement donnee au menu de la SKR. button : bit0 MODE/codeur, bit1 J1, bit2 J2 ; heldMs : 1 = sens +, 0xFFFF = sens -
  IN_MATCH_START = 5,  // etape 5a : partie lancee sans passer par le menu (firmware FILM). button = jeu, heldMs = joueurs
  IN_TEST_REQUEST = 6  // etape 5b : test depuis l'USB de la SKR (commande ESPREQ) : l'ESP32 renvoie STATE_REQUEST button
};
// Etape 5b : demande de changement d'etat, ESP32 -> SKR (type STATE_REQUEST). REQ_MENU porte l'etat du menu,
// dont l'ESP32 est maitre, et l'action a executer (memes effets qu'avant sur la SKR : remise a zero, depart...).
enum Request : uint8_t { REQ_HOME = 1, REQ_ARM = 2, REQ_PAUSE = 3, REQ_RESUME = 4, REQ_STOP = 5, REQ_SERVICE = 6, REQ_MENU = 7, REQ_RULES = 8 };
// Etape 5c : l'ESP32 est maitre des regles. STATE_REQUEST / REQ_RULES porte le score complet et ce que la SKR doit faire.
enum RulesResult : uint8_t { RR_SYNC = 0, RR_POINT = 1, RR_SET = 2, RR_MATCH = 3, RR_NEXT_SET = 4, RR_HOCKEY_END = 5, RR_SERVE = 6 };
enum RulesFlag : uint8_t { RF_BETWEEN_SETS = 1, RF_OVER = 2 };
enum MenuAction : uint8_t { MA_NONE = 0, MA_SHOW_MENU = 1, MA_SHOW_PLAYERS = 2, MA_START_MATCH = 3, MA_ENTER_SERVICE = 4 };   // = makers::Action
enum MenuFlag : uint8_t { MF_CHOOSING_LEVEL = 1, MF_SERVICE = 2 };

struct Telemetry {   // 68 octets
  uint32_t skrMs = 0;          // horloge SKR (millis)
  uint16_t ackSeq = 0;         // derniere commande ESP32 executee (0 tant qu'aucune commande n'existe, etape 6)
  int32_t pos[4] = {};         // pas : 0 = J1 (X), 1 = balle Y (longueur), 2 = balle Z (largeur), 3 = J2 (E0)
  int32_t ballVy = 0, ballVz = 0;  // vitesse balle, pas/s
  uint8_t state = ST_BOOT, buttons = 0;
  uint16_t flags = 0, wallBounces = 0, rally = 0;
  uint8_t warm = 0, hot = 0;   // drivers en pre-alerte / en surchauffe (bit 0 = J1 ... bit 3 = J2)
  uint8_t game = 0, menu = 0, score1 = 0, score2 = 0;
  uint16_t loopMaxUs = 0;      // plus long tour de boucle SKR depuis le dernier releve VIVANT (plafonne a 65 ms)
  // Etape 4 (IA sur l'ESP32) :
  int32_t cmdVy = 0, cmdVz = 0;  // vitesses de CONSIGNE de la balle, pas/s (la prediction de l'IA utilise leur rapport)
  uint8_t aiMask = 0;            // bit 0 = J1 pilote par l'IA, bit 1 = J2
  uint8_t aiLevel = 2;           // 1 Easy, 2 Medium, 3 Hard (menu)
  uint8_t aiFilm = 0;            // 1 = firmware FILM IA contre IA (erreur +/-55 mm, pleine vitesse, sans delai)
  uint8_t aiGate = 0;            // 1 = l'IA peut bouger maintenant (meme condition que l'ancien updateAI de la SKR)
  // Etape 5a (regles en ombre sur l'ESP32) : etat de reference de la SKR
  uint8_t selGame = 0, players = 1, menuService = 0, sets1 = 0, sets2 = 0, setIndex = 1, server = 1, betweenSets = 0;
  uint16_t secondsLeft = 0;      // chrono HOCKEY
};
struct BallEvent {   // 24 octets
  uint32_t skrMs = 0; uint8_t kind = 0, side = 0;
  int32_t ballY = 0, ballZ = 0, padJ1 = 0, padJ2 = 0; uint16_t rally = 0;
};
struct InputEvent { uint32_t skrMs = 0; uint8_t button = 0, kind = 0; uint16_t heldMs = 0; };   // 8 octets
struct FaultEvent { uint32_t skrMs = 0; uint8_t axis = 255; char text[16] = {}; };              // 21 octets
struct Hello {       // 106 octets
  uint8_t protocol = VERSION; uint32_t skrMs = 0;
  int32_t lower[4] = {}, upper[4] = {};
  uint16_t paddleMm = 0, stripLeds = 0, tableWidthMm = 0, tableHeightMm = 0;
  char build[12] = {};
  // Etape 4 : geometrie de l'IA, en pas (calculee par la SKR avec les memes fonctions qu'avant)
  int32_t planeLeft = 0, planeRight = 0;   // lignes de frappe J1 / J2 sur l'axe Y de la balle
  int32_t wallLow = 0, wallHigh = 0;       // bords utiles de l'axe Z de la balle (rebonds)
  int32_t zOffset[2] = {}, paddleMin = 0, paddleMax[2] = {};   // [0] = J1, [1] = J2
  uint32_t zStepsPerMmX1000 = 0, paddleSpeed = 0;              // pas Z par mm x1000, vitesse maxi raquette (pas/s)
  // Etape 5a : reglages de regles compiles dans la SKR (Studio)
  uint8_t matchTarget = 11, setsToWin = 2; uint16_t hockeySeconds = 180; uint8_t filmGame = 0;   // filmGame : 0 = jeu normal, 1..3 = FILM jeu 0..2
};

class Writer {
  uint8_t *p; uint8_t n = 0;
public:
  explicit Writer(uint8_t *out) : p(out) {}
  void u8(uint8_t v) { p[n++] = v; }
  void u16(uint16_t v) { u8(uint8_t(v)); u8(uint8_t(v >> 8)); }
  void u32(uint32_t v) { u16(uint16_t(v)); u16(uint16_t(v >> 16)); }
  void i32(int32_t v) { u32(uint32_t(v)); }
  void bytes(const void *d, uint8_t len) { memcpy(p + n, d, len); n = uint8_t(n + len); }
  uint8_t size() const { return n; }
};
class Reader {
  const uint8_t *p; uint8_t len, n = 0;
public:
  Reader(const uint8_t *in, uint8_t l) : p(in), len(l) {}
  bool ok(uint8_t need) const { return uint16_t(n) + need <= len; }
  uint8_t u8() { return p[n++]; }
  uint16_t u16() { const uint16_t v = uint16_t(p[n] | (uint16_t(p[n + 1]) << 8)); n = uint8_t(n + 2); return v; }
  uint32_t u32() { const uint32_t lo = u16(); return lo | (uint32_t(u16()) << 16); }
  int32_t i32() { return int32_t(u32()); }
  void bytes(void *d, uint8_t l) { memcpy(d, p + n, l); n = uint8_t(n + l); }
};

// Diagnostic ESP32 -> SKR toutes les 2 s (etape 2) : visible dans la ligne VIVANT de la SKR, une seule carte en USB.
struct EspDiag {     // 20 octets
  uint8_t loadC0 = 0, loadC1 = 0;          // charge des coeurs, %
  uint16_t telemHz = 0, loopMaxMs = 0, linkTaskMaxUs = 0;
  uint32_t frames = 0, crcErrors = 0, dropped = 0;
};
constexpr uint8_t ESP_DIAG_SIZE = 20;
inline uint8_t pack(const EspDiag &d, uint8_t *o) {
  Writer w(o); w.u8(d.loadC0); w.u8(d.loadC1); w.u16(d.telemHz); w.u16(d.loopMaxMs); w.u16(d.linkTaskMaxUs);
  w.u32(d.frames); w.u32(d.crcErrors); w.u32(d.dropped); return w.size();
}
inline bool unpack(const uint8_t *p, uint8_t len, EspDiag &d) {
  if (len != ESP_DIAG_SIZE) return false;
  Reader r(p, len); d.loadC0 = r.u8(); d.loadC1 = r.u8(); d.telemHz = r.u16(); d.loopMaxMs = r.u16(); d.linkTaskMaxUs = r.u16();
  d.frames = r.u32(); d.crcErrors = r.u32(); d.dropped = r.u32(); return true;
}
// Etape 4 : consigne de raquette IA, ESP32 -> SKR (type AI_PADDLE)
enum AiFlag : uint8_t { AI_HOLD = 1 };   // garder la cible actuelle (temps de reaction de l'IA)
struct AiPaddle { uint8_t player = 0, flags = 0; int32_t goal = 0; uint32_t speed = 0; };   // 10 octets
constexpr uint8_t AI_PADDLE_SIZE = 10;
inline uint8_t pack(const AiPaddle &a, uint8_t *o) { Writer w(o); w.u8(a.player); w.u8(a.flags); w.i32(a.goal); w.u32(a.speed); return w.size(); }
inline bool unpack(const uint8_t *d, uint8_t len, AiPaddle &a) {
  if (len != AI_PADDLE_SIZE) return false;
  Reader r(d, len); a.player = r.u8(); a.flags = r.u8(); a.goal = r.i32(); a.speed = r.u32(); return true;
}
constexpr uint8_t TELEMETRY_SIZE = 68, BALL_EVENT_SIZE = 24, INPUT_EVENT_SIZE = 8, FAULT_EVENT_SIZE = 21, HELLO_SIZE = 106;
constexpr uint8_t ESP_TEXT_MAX = 100;
struct StateRequest { uint8_t request = 0, action = 0, selected = 0, active = 0, stage = 0, players = 1, level = 2, flags = 0; };   // 8 octets
constexpr uint8_t STATE_REQUEST_SIZE = 8;
struct Rules {   // 24 octets (request = REQ_RULES)
  uint8_t request = REQ_RULES, result = RR_SYNC, player = 0;   // player : joueur qui marque (RR_POINT/SET/MATCH) ou qui sert (RR_SERVE)
  uint16_t points[2] = {}; uint8_t sets[2] = {}, setIndex = 1, server = 1, flags = 0, winner = 0;
  uint32_t activeMs = 0, worldStart = 0;   // horloge de partie (chrono HOCKEY, failles STRANGE)
  int16_t serveAngleMrad = 32767;          // RR_SERVE : angle de depart en milliradians (32767 = angle de la SKR)
  uint8_t speedPct = 100;                  // RR_SERVE : vitesse de la balle au service, % de la vitesse validee
};
constexpr int16_t SERVE_ANGLE_NONE = 32767;
constexpr uint8_t RULES_SIZE = 24;
// Etape 5d : effet LED de frappe / rebond, ESP32 -> SKR (type LED). La SKR place l'effet sur son ruban (ledAt).
struct LedHit { uint8_t kind = 0, side = 0; uint16_t permille = 500; };   // kind 1 frappe J1, 2 frappe J2, 3 mur/poteau ; side 0 bout J1, 1 mur A, 2 bout J2, 3 mur B
constexpr uint8_t LED_HIT_SIZE = 4;
// Etape 6 : loi de renvoi preparee par l'ESP32 avant l'arrivee de la balle (type ARM_IMPACT).
// cos / sin de l'angle de renvoi x10000 pour un ecart balle-raquette de -1 a +1 par pas de 1/8 (17 points,
// interpolation lineaire sur la SKR), angle = ecart x 1,04 rad ; zone morte : angle 0,22 rad avec le signe de la
// vitesse Z entrante. exitY : fond de course vise par la sortie si la raquette rate (la SKR garde sa marge).
constexpr uint8_t ARM_POINTS = 17;
// speedPct : vitesse du renvoi en % de la vitesse validee (paliers selon l'echange, choisis par l'ESP32).
struct ArmImpact { uint8_t side = 0; int16_t cosQ[ARM_POINTS] = {}, sinQ[ARM_POINTS] = {}; int16_t dzCos = 0, dzSin = 0; int32_t exitY = 0; uint8_t speedPct = 100; };   // 78 octets
constexpr uint8_t ARM_IMPACT_SIZE = 78;
inline uint8_t pack(const ArmImpact &a, uint8_t *o) {
  Writer w(o); w.u8(a.side); for (uint8_t i = 0; i < ARM_POINTS; ++i) w.u16(uint16_t(a.cosQ[i])); for (uint8_t i = 0; i < ARM_POINTS; ++i) w.u16(uint16_t(a.sinQ[i]));
  w.u16(uint16_t(a.dzCos)); w.u16(uint16_t(a.dzSin)); w.i32(a.exitY); w.u8(a.speedPct); return w.size();
}
inline bool unpack(const uint8_t *d, uint8_t len, ArmImpact &a) {
  if (len != ARM_IMPACT_SIZE) return false;
  Reader r(d, len); a.side = r.u8(); for (uint8_t i = 0; i < ARM_POINTS; ++i) a.cosQ[i] = int16_t(r.u16()); for (uint8_t i = 0; i < ARM_POINTS; ++i) a.sinQ[i] = int16_t(r.u16());
  a.dzCos = int16_t(r.u16()); a.dzSin = int16_t(r.u16()); a.exitY = r.i32(); a.speedPct = r.u8(); return true;
}
inline uint8_t pack(const LedHit &l, uint8_t *o) { Writer w(o); w.u8(l.kind); w.u8(l.side); w.u16(l.permille); return w.size(); }
inline bool unpack(const uint8_t *d, uint8_t len, LedHit &l) { if (len != LED_HIT_SIZE) return false; Reader r(d, len); l.kind = r.u8(); l.side = r.u8(); l.permille = r.u16(); return true; }
inline uint8_t pack(const Rules &s, uint8_t *o) {
  Writer w(o); w.u8(s.request); w.u8(s.result); w.u8(s.player); w.u16(s.points[0]); w.u16(s.points[1]); w.u8(s.sets[0]); w.u8(s.sets[1]);
  w.u8(s.setIndex); w.u8(s.server); w.u8(s.flags); w.u8(s.winner); w.u32(s.activeMs); w.u32(s.worldStart);
  w.u16(uint16_t(s.serveAngleMrad)); w.u8(s.speedPct); return w.size();
}
inline bool unpack(const uint8_t *d, uint8_t len, Rules &s) {
  if (len != RULES_SIZE || d[0] != REQ_RULES) return false;
  Reader r(d, len); s.request = r.u8(); s.result = r.u8(); s.player = r.u8(); s.points[0] = r.u16(); s.points[1] = r.u16(); s.sets[0] = r.u8(); s.sets[1] = r.u8();
  s.setIndex = r.u8(); s.server = r.u8(); s.flags = r.u8(); s.winner = r.u8(); s.activeMs = r.u32(); s.worldStart = r.u32();
  s.serveAngleMrad = int16_t(r.u16()); s.speedPct = r.u8(); return true;
}
inline uint8_t pack(const StateRequest &s, uint8_t *o) {
  Writer w(o); w.u8(s.request); w.u8(s.action); w.u8(s.selected); w.u8(s.active); w.u8(s.stage); w.u8(s.players); w.u8(s.level); w.u8(s.flags); return w.size();
}
inline bool unpack(const uint8_t *d, uint8_t len, StateRequest &s) {
  if (len != STATE_REQUEST_SIZE) return false;
  Reader r(d, len); s.request = r.u8(); s.action = r.u8(); s.selected = r.u8(); s.active = r.u8(); s.stage = r.u8(); s.players = r.u8(); s.level = r.u8(); s.flags = r.u8(); return true;
}   // ESP_TEXT : une ligne de texte de l'ESP32, ecrite par la SKR dans son journal USB

inline uint8_t pack(const Telemetry &t, uint8_t *o) {
  Writer w(o); w.u32(t.skrMs); w.u16(t.ackSeq); for (int i = 0; i < 4; ++i) w.i32(t.pos[i]);
  w.i32(t.ballVy); w.i32(t.ballVz); w.u8(t.state); w.u8(t.buttons); w.u16(t.flags); w.u16(t.wallBounces); w.u16(t.rally);
  w.u8(t.warm); w.u8(t.hot); w.u8(t.game); w.u8(t.menu); w.u8(t.score1); w.u8(t.score2); w.u16(t.loopMaxUs);
  w.i32(t.cmdVy); w.i32(t.cmdVz); w.u8(t.aiMask); w.u8(t.aiLevel); w.u8(t.aiFilm); w.u8(t.aiGate);
  w.u8(t.selGame); w.u8(t.players); w.u8(t.menuService); w.u8(t.sets1); w.u8(t.sets2); w.u8(t.setIndex); w.u8(t.server); w.u8(t.betweenSets); w.u16(t.secondsLeft);
  return w.size();
}
inline bool unpack(const uint8_t *d, uint8_t len, Telemetry &t) {
  if (len != TELEMETRY_SIZE) return false;
  Reader r(d, len); t.skrMs = r.u32(); t.ackSeq = r.u16(); for (int i = 0; i < 4; ++i) t.pos[i] = r.i32();
  t.ballVy = r.i32(); t.ballVz = r.i32(); t.state = r.u8(); t.buttons = r.u8(); t.flags = r.u16(); t.wallBounces = r.u16(); t.rally = r.u16();
  t.warm = r.u8(); t.hot = r.u8(); t.game = r.u8(); t.menu = r.u8(); t.score1 = r.u8(); t.score2 = r.u8(); t.loopMaxUs = r.u16();
  t.cmdVy = r.i32(); t.cmdVz = r.i32(); t.aiMask = r.u8(); t.aiLevel = r.u8(); t.aiFilm = r.u8(); t.aiGate = r.u8();
  t.selGame = r.u8(); t.players = r.u8(); t.menuService = r.u8(); t.sets1 = r.u8(); t.sets2 = r.u8(); t.setIndex = r.u8(); t.server = r.u8(); t.betweenSets = r.u8(); t.secondsLeft = r.u16();
  return true;
}
inline uint8_t pack(const BallEvent &e, uint8_t *o) {
  Writer w(o); w.u32(e.skrMs); w.u8(e.kind); w.u8(e.side); w.i32(e.ballY); w.i32(e.ballZ); w.i32(e.padJ1); w.i32(e.padJ2); w.u16(e.rally);
  return w.size();
}
inline bool unpack(const uint8_t *d, uint8_t len, BallEvent &e) {
  if (len != BALL_EVENT_SIZE) return false;
  Reader r(d, len); e.skrMs = r.u32(); e.kind = r.u8(); e.side = r.u8(); e.ballY = r.i32(); e.ballZ = r.i32(); e.padJ1 = r.i32(); e.padJ2 = r.i32(); e.rally = r.u16();
  return true;
}
inline uint8_t pack(const InputEvent &e, uint8_t *o) { Writer w(o); w.u32(e.skrMs); w.u8(e.button); w.u8(e.kind); w.u16(e.heldMs); return w.size(); }
inline bool unpack(const uint8_t *d, uint8_t len, InputEvent &e) {
  if (len != INPUT_EVENT_SIZE) return false;
  Reader r(d, len); e.skrMs = r.u32(); e.button = r.u8(); e.kind = r.u8(); e.heldMs = r.u16(); return true;
}
inline uint8_t pack(const FaultEvent &e, uint8_t *o) { Writer w(o); w.u32(e.skrMs); w.u8(e.axis); w.bytes(e.text, 16); return w.size(); }
inline bool unpack(const uint8_t *d, uint8_t len, FaultEvent &e) {
  if (len != FAULT_EVENT_SIZE) return false;
  Reader r(d, len); e.skrMs = r.u32(); e.axis = r.u8(); r.bytes(e.text, 16); e.text[15] = 0; return true;
}
inline uint8_t pack(const Hello &h, uint8_t *o) {
  Writer w(o); w.u8(h.protocol); w.u32(h.skrMs); for (int i = 0; i < 4; ++i) w.i32(h.lower[i]); for (int i = 0; i < 4; ++i) w.i32(h.upper[i]);
  w.u16(h.paddleMm); w.u16(h.stripLeds); w.u16(h.tableWidthMm); w.u16(h.tableHeightMm); w.bytes(h.build, 12);
  w.i32(h.planeLeft); w.i32(h.planeRight); w.i32(h.wallLow); w.i32(h.wallHigh); w.i32(h.zOffset[0]); w.i32(h.zOffset[1]);
  w.i32(h.paddleMin); w.i32(h.paddleMax[0]); w.i32(h.paddleMax[1]); w.u32(h.zStepsPerMmX1000); w.u32(h.paddleSpeed);
  w.u8(h.matchTarget); w.u8(h.setsToWin); w.u16(h.hockeySeconds); w.u8(h.filmGame); return w.size();
}
inline bool unpack(const uint8_t *d, uint8_t len, Hello &h) {
  if (len != HELLO_SIZE) return false;
  Reader r(d, len); h.protocol = r.u8(); h.skrMs = r.u32(); for (int i = 0; i < 4; ++i) h.lower[i] = r.i32(); for (int i = 0; i < 4; ++i) h.upper[i] = r.i32();
  h.paddleMm = r.u16(); h.stripLeds = r.u16(); h.tableWidthMm = r.u16(); h.tableHeightMm = r.u16(); r.bytes(h.build, 12); h.build[11] = 0;
  h.planeLeft = r.i32(); h.planeRight = r.i32(); h.wallLow = r.i32(); h.wallHigh = r.i32(); h.zOffset[0] = r.i32(); h.zOffset[1] = r.i32();
  h.paddleMin = r.i32(); h.paddleMax[0] = r.i32(); h.paddleMax[1] = r.i32(); h.zStepsPerMmX1000 = r.u32(); h.paddleSpeed = r.u32();
  h.matchTarget = r.u8(); h.setsToWin = r.u8(); h.hockeySeconds = r.u16(); h.filmGame = r.u8(); return true;
}
}  // namespace smash_wire
