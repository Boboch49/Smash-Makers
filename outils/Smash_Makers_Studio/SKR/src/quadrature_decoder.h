#pragma once
#include <stdint.h>

// Décodeur d'encodeur en quadrature (x4) avec table de transitions de Gray.
//  - appelé à CHAQUE changement de A ou de B ;
//  - retourne +1 / -1 toutes les 4 transitions valides dans le même sens (= une période A/B : 600 crans par tour pour un LPD3806 600 P/R), sinon 0 ;
//  - un parasite sur UNE seule ligne fait aller puis revenir l'état : +1 puis -1 -> total nul ;
//  - une transition impossible (A et B qui changent en même temps) est ignorée (surtout pas devinée : la deviner
//    fait dériver la raquette toute seule, molette immobile, quand un parasite touche les deux lignes) ;
//  - un cran isolé dans le sens inverse du mouvement (interruption en retard qui voit 3 transitions d'un coup,
//    ou parasite) n'est pas transmis : il n'est validé que si un deuxième cran confirme le changement de sens.
//    Un vrai changement de sens coûte un cran (1/600 de tour) ; la raquette ne repart plus en arrière toute seule.
//    Simulation : crans à l'envers 13 -> 1 (bruit fort), 5 -> 0 (lectures en retard), aucune dérive à l'arrêt.
namespace makers {
struct QuadDecoder {
  uint8_t state = 0;       // (A << 1) | B précédents
  int8_t acc = 0;          // transitions valides cumulées
  int8_t lastOutput = 0;   // sens du dernier cran transmis
  int8_t pending = 0;      // cran inverse en attente de confirmation
  void reset(bool a, bool b) { state = (uint8_t)((a ? 2 : 0) | (b ? 1 : 0)); acc = 0; lastOutput = pending = 0; }
  int8_t update(bool a, bool b) {
    // indice = ancien état * 4 + nouvel état ; sens avant : 00 -> 01 -> 11 -> 10 -> 00 (A monte quand B = 1 : +1)
    static const int8_t T[16] = { 0, +1, -1, 0,
                                  -1, 0, 0, +1,
                                  +1, 0, 0, -1,
                                   0, -1, +1, 0 };
    const uint8_t next = (uint8_t)((a ? 2 : 0) | (b ? 1 : 0));
    acc += T[(state << 2) | next];
    state = next;
    int8_t out = 0;
    if (acc >= 4)  { acc -= 4; out = +1; }
    else if (acc <= -4) { acc += 4; out = -1; }
    if (!out) return 0;
    if (lastOutput == 0 || out == lastOutput) { pending = 0; lastOutput = out; return out; }
    if (pending == out) { pending = 0; lastOutput = out; return out; }   // deuxième cran inverse : vrai changement de sens
    pending = out;                                                     // premier cran inverse : mis de côté
    return 0;
  }
  // Décodage x2 : appelé seulement sur les fronts de A (deux fois moins d'interruptions). Même résolution
  // en sortie (1 cran = 1 période A/B = 2 fronts de A), même filtre du cran inverse isolé.
  // Sens avant (même que la table x4) : A monte avec B = 1, A descend avec B = 0 -> A == B après le front.
  int8_t updateA(bool a, bool b) {
    const bool lastA = (state & 2) != 0;
    state = (uint8_t)((a ? 2 : 0) | (b ? 1 : 0));
    if (a == lastA) return 0;                                          // pas de vrai changement de A (rebond lu en retard)
    acc += (a == b) ? 1 : -1;
    int8_t out = 0;
    if (acc >= 2)  { acc -= 2; out = +1; }
    else if (acc <= -2) { acc += 2; out = -1; }
    if (!out) return 0;
    if (lastOutput == 0 || out == lastOutput) { pending = 0; lastOutput = out; return out; }
    if (pending == out) { pending = 0; lastOutput = out; return out; }
    pending = out;
    return 0;
  }
};
}  // namespace makers
