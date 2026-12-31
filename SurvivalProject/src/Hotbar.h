#pragma once

#include "Block.h"
#include "ItemStack.h"

class Hotbar
{
public:
    static const int size = 9;

    ItemStack slots[size];

    int activeSlot = 0;

    void ScrollSlot(int delta);
    void SetSlot(int index);

    void Save() const;
    void Load();

    int SlotAt(float mouseX, float mouseY, float screenHeight) const;

    BlockType GetActiveBlock() const { return slots[activeSlot].type; }
};