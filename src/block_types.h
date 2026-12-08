// definitions for each block type, including their IDs and their texture map coordinates

#ifndef BLOCK_TYPES_H
#define BLOCK_TYPES_H

#include <stdint.h>

struct blockType {
  uint8_t blockID;
  uint8_t tu, tv;
  uint8_t su, sv;
  uint8_t bu, bv;

  bool operator==(const blockType& OTHERBLOCK) const {
    return blockID == OTHERBLOCK.blockID;
  }
};

const blockType AIR = { 
  0, 
  0, 160, 
  0, 160, 
  0, 160
};

const blockType GRASS = { 
  1, 
  0, 0, 
  48, 0, 
  32, 0
};

const blockType DIRT = { 
  2, 
  32, 0, 
  32, 0, 
  32, 0
};

const blockType STONE = { 
  3, 
  16, 0, 
  16, 0, 
  16, 0
};

const blockType WATER = {
  4,
  240, 192,
  240, 192,
  240, 192
};

const blockType OAK_PLANKS = { 
  5, 
  64, 0, 
  64, 0, 
  64, 0
};

const blockType BEDROCK = { 
  6, 
  16, 16, 
  16, 16, 
  16, 16
};

#endif
