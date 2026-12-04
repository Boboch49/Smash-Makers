#pragma once
#include <stdint.h>

// Décodeur d'encodeur en quadrature (x4) avec table de transitions de Gray.
//  - appelé à CHAQUE changement de A ou de B ;
//  - retourne +1 / -1 toutes les 4 transitions valides dans le même sens (= une période A/B, comme avant : 600 crans par tour pour un LPD3806 600 P/R), sinon 0 ;
//  - un parasite sur UNE seule ligne fait aller puis revenir l'état : +1 puis -1 -> total nul (l'ancien code comptait +1 ou -1 à chaque front montant de A) ;
//  - une transition impossible (A et B qui changent en même temps) est ignorée.
namespace makers {
struct QuadDecoder {
  uint8_t state = 0;       // (A << 1) | B précédents
  int8_t acc = 0;          // transitions valides cumulées
  void reset(bool a, bool b) { state = (uint8_t)((a ? 2 : 0) | (b ? 1 : 0)); acc = 0; }
  int8_t update(bool a, bool b) {
    // indice = ancien état * 4 + nouvel état ; sens avant : 00 -> 01 -> 11 -> 10 -> 00 (A monte quand B = 1 : +1, comme l'ancien code)
    static const int8_t T[16] = { 0, +1, -1, 0,
                                  -1, 0, 0, +1,
                                  +1, 0, 0, -1,
                                   0, -1, +1, 0 };
    const uint8_t next = (uint8_t)((a ? 2 : 0) | (b ? 1 : 0));
    acc += T[(state << 2) | next];
    state = next;
    if (acc >= 4)  { acc -= 4; return +1; }
    if (acc <= -4) { acc += 4; return -1; }
    return 0;
  }
};
}  // namespace makers
