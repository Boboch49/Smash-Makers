// Glyphes originaux du titre arcade, une ligne par octet, bit de gauche en poids fort.
#pragma once
static const char ARCADE_CHARS[] = "MAKERSH";   // lettres du titre SMASH MAKERS
static const uint8_t ARCADE_WIDTH[] = {5,4,4,4,5,4,5};
static const uint8_t ARCADE_ROWS[][7] = {
  {27,31,31,27,27,27,27}, // M
  {6,15,9,15,15,9,9}, // A
  {9,11,14,12,14,11,9}, // K
  {15,15,12,14,12,15,15}, // E
  {30,31,27,30,28,26,27}, // R
  {7,15,12,6,3,15,14}, // S
  {27,27,27,31,27,27,27}, // H
};
