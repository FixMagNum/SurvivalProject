#pragma once

#include "Hotbar.h"
#include "ItemStack.h"

class Inventory
{
public:
    static const int COLS = 9;
    static const int ROWS = 3;
    static const int SIZE = COLS * ROWS;

    ItemStack slots[SIZE];

    bool isOpen = false;

    Inventory();

    // Возвращает индекс слота под курсором или -1
    int GetSlotAt(float mouseX, float mouseY, float screenW, float screenH) const;

    // Перетаскивание
    int  dragSlot = -1;     // слот откуда тащим
    ItemStack dragItem;     // что тащим

    void OnMousePress(float mouseX, float mouseY, float screenW, float screenH, Hotbar& hotbar);
    void OnMouseRelease(float mouseX, float mouseY, float screenW, float screenH, Hotbar& hotbar);

    void Save();
    void Load();

    // Откуда тащим: true = инвентарь, false = хотбар
    bool dragFromInventory = true;
    int  dragFromHotbarSlot = -1;

    float scaleFactor = 1.5f;
};