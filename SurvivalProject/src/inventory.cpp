#include "Hotbar.h"
#include "Inventory.h"
#include "utils/ScreenCoords.h"

#include <filesystem>
#include <fstream>

Inventory::Inventory() {}

int Inventory::GetSlotAt(float mouseX, float mouseY, float screenW, float screenH) const
{
    constexpr float SLOT_SIZE = 50.0f;
    constexpr float PADDING = 4.0f;

    float totalW = COLS * SLOT_SIZE + (COLS - 1) * PADDING;
    float totalH = ROWS * SLOT_SIZE + (ROWS - 1) * PADDING;

    float startX = (-totalW / 2.0f);
    float startY = (-totalH / 2.0f);

    mouseX = MouseToCenteredPixelX(mouseX, screenW);
    mouseY = MouseToCenteredPixelY(mouseY, screenH);

    for (int row = 0; row < ROWS; row++)
        for (int col = 0; col < COLS; col++)
        {
            float x = startX + col * (SLOT_SIZE + PADDING);
            float y = startY + row * (SLOT_SIZE + PADDING);
            if (mouseX >= x && mouseX <= x + SLOT_SIZE &&
                mouseY >= y && mouseY <= y + SLOT_SIZE)
                return row * COLS + col;
        }
    return -1;
}

static int GetHotbarSlotAt(float mouseX, float mouseY, float screenW, float screenH)
{
    constexpr float SLOT_SIZE = 50.0f;
    constexpr float PADDING = 4.0f;

    float totalW = Hotbar::SLOTS * SLOT_SIZE + (Hotbar::SLOTS - 1) * PADDING;
    
    float startX = (-totalW / 2.0f);
    float startY = (-screenH / 2.0f) + 16.0f;
    
    mouseX = MouseToCenteredPixelX(mouseX, screenW);
    mouseY = MouseToCenteredPixelY(mouseY, screenH);

    for (int i = 0; i < Hotbar::SLOTS; i++)
    {
        float x = startX + i * (SLOT_SIZE + PADDING);
        if (mouseX >= x && mouseX <= x + SLOT_SIZE &&
            mouseY >= startY && mouseY <= startY + SLOT_SIZE)
            return i;
    }
    return -1;
}

void Inventory::OnMousePress(float mouseX, float mouseY, float screenW, float screenH, Hotbar& hotbar)
{
    int slot = GetSlotAt(mouseX, mouseY, screenW, screenH);
    if (slot >= 0 && slots[slot].type != AIR)
    {
        dragSlot = slot;
        dragItem = slots[slot];
        dragFromInventory = true;
        dragFromHotbarSlot = -1;
        slots[slot] = { AIR, 0 };
        return;
    }

    int hSlot = GetHotbarSlotAt(mouseX, mouseY, screenW, screenH);
    if (hSlot >= 0 && hotbar.slots[hSlot] != AIR)
    {
        dragSlot = hSlot;
        dragItem = { hotbar.slots[hSlot], hotbar.counts[hSlot] }; // реальный count!
        dragFromInventory = false;
        dragFromHotbarSlot = hSlot;
        hotbar.slots[hSlot] = AIR;
        hotbar.counts[hSlot] = 0; // сбрасываем count
    }
}

void Inventory::OnMouseRelease(float mouseX, float mouseY, float screenW, float screenH, Hotbar& hotbar)
{
    if (dragSlot < 0) return;

    int invSlot = GetSlotAt(mouseX, mouseY, screenW, screenH);
    int hbarSlot = GetHotbarSlotAt(mouseX, mouseY, screenW, screenH);

    if (invSlot >= 0 && !(dragFromInventory && invSlot == dragSlot))
    {
        ItemStack& target = slots[invSlot];

        // Если тот же тип — складываем стаки
        if (target.type == dragItem.type && target.count < 64)
        {
            int canAdd = 64 - target.count;
            int add = std::min(canAdd, dragItem.count);
            target.count += add;
            dragItem.count -= add;

            // Если перетащили всё — возвращать нечего
            if (dragItem.count <= 0)
            {
                dragSlot = -1;
                dragItem = { AIR, 0 };
                return;
            }
            // Иначе остаток возвращаем откуда взяли
            if (dragFromInventory) slots[dragSlot] = dragItem;
            else { hotbar.slots[dragFromHotbarSlot] = dragItem.type; hotbar.counts[dragFromHotbarSlot] = dragItem.count; }
        }
        else
        {
            // Разные типы — меняем местами
            ItemStack temp = target;
            target = dragItem;
            if (temp.type != AIR)
            {
                if (dragFromInventory) slots[dragSlot] = temp;
                else { hotbar.slots[dragFromHotbarSlot] = temp.type; hotbar.counts[dragFromHotbarSlot] = temp.count; } // добавляем temp.count!
            }
        }
    }
    else if (hbarSlot >= 0 && !(!dragFromInventory && hbarSlot == dragSlot))
    {
        BlockType targetType = hotbar.slots[hbarSlot];
        int       targetCount = hotbar.counts[hbarSlot];

        // Если тот же тип — складываем
        if (targetType == dragItem.type && targetCount < 64)
        {
            int canAdd = 64 - targetCount;
            int add = std::min(canAdd, dragItem.count);
            hotbar.counts[hbarSlot] += add;
            dragItem.count -= add;

            if (dragItem.count <= 0)
            {
                dragSlot = -1;
                dragItem = { AIR, 0 };
                return;
            }
            if (dragFromInventory) slots[dragSlot] = dragItem;
            else { hotbar.slots[dragFromHotbarSlot] = dragItem.type; hotbar.counts[dragFromHotbarSlot] = dragItem.count; }
        }
        else
        {
            // Разные типы — меняем местами
            hotbar.slots[hbarSlot] = dragItem.type;
            hotbar.counts[hbarSlot] = dragItem.count;
            if (targetType != AIR)
            {
                if (dragFromInventory) slots[dragSlot] = { targetType, targetCount };
                else { hotbar.slots[dragFromHotbarSlot] = targetType; hotbar.counts[dragFromHotbarSlot] = targetCount; }
            }
        }
    }
    else
    {
        // Возвращаем на место
        if (dragFromInventory) slots[dragSlot] = dragItem;
        else { hotbar.slots[dragFromHotbarSlot] = dragItem.type; hotbar.counts[dragFromHotbarSlot] = dragItem.count; } // добавляем counts!
    }

    dragSlot = -1;
    dragItem = { AIR, 0 };
}

void Inventory::Save()
{
    std::filesystem::create_directories("saves");
    std::ofstream f("saves/inventory.bin", std::ios::binary);
    if (!f) return;
    for (int i = 0; i < SIZE; i++)
    {
        f.write((char*)&slots[i].type, sizeof(BlockType));
        f.write((char*)&slots[i].count, sizeof(int));
    }
}

void Inventory::Load()
{
    std::ifstream f("saves/inventory.bin", std::ios::binary);
    if (!f) return;
    for (int i = 0; i < SIZE; i++)
    {
        f.read((char*)&slots[i].type, sizeof(BlockType));
        f.read((char*)&slots[i].count, sizeof(int));
    }
}