#pragma once

#include "Block.h"

class Hotbar
{
public:
    static const int SLOTS = 9;

    BlockType slots[SLOTS] = {
        AIR, AIR, AIR, AIR, AIR, AIR, AIR, AIR, AIR
    };

    int activeSlot = 0;

    int counts[SLOTS] = { 0,0,0,0,0,0,0,0,0 };

    Hotbar();

    void ScrollSlot(int delta);
    void SetSlot(int index);

    void Save() const;
    void Load();

    BlockType GetActiveBlock() const { return slots[activeSlot]; }
};