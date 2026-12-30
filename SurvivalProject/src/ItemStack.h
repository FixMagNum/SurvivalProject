#pragma once

#include "Block.h"

struct ItemStack
{
    static constexpr int maxCount = 100;
    
    BlockType type = AIR;
    int count = 0;
};