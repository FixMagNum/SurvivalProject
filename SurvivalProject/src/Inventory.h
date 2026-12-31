#pragma once

#include "ItemStack.h"

class Inventory
{
public:
    static const int cols = 9;
    static const int rows = 3;
    static const int size = cols * rows;

    ItemStack slots[size];

    bool isOpen = false;

    void Save();
    void Load();

    int SlotAt(float mouseX, float mouseY) const;
};