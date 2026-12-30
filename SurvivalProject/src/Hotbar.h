#pragma once

#include "Block.h"
#include "ItemStack.h"

class Hotbar
{
public:
    static const int SLOTS = 9;

    ItemStack slots[SLOTS];

    int activeSlot = 0;

    Hotbar();

    void ScrollSlot(int delta);
    void SetSlot(int index);

    void Save() const;
    void Load();

    BlockType GetActiveBlock() const { return slots[activeSlot].type; }

    float scaleFactor = 1.5f;
};