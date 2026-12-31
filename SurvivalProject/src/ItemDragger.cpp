#include "Block.h"
#include "Hotbar.h"
#include "Inventory.h"
#include "ItemDragger.h"
#include "ItemStack.h"
#include "utils/ScreenCoords.h"

#include <algorithm>

void ItemDragger::OnMousePress(float mouseX, float mouseY, float screenW, float screenH, Inventory& inventory, Hotbar& hotbar)
{
    if (dragged.type != AIR) return;

    float mx = MouseToCenteredPixelX(mouseX, screenW);
    float my = MouseToCenteredPixelY(mouseY, screenH);

    int invSlot = inventory.SlotAt(mx, my);
    if (invSlot >= 0 && inventory.slots[invSlot].type != AIR)
    {
        source = &inventory.slots[invSlot];
        dragged = *source;
        *source = ItemStack{};
        return;
    }

    int hSlot = hotbar.SlotAt(mx, my, screenH);
    if (hSlot >= 0 && hotbar.slots[hSlot].type != AIR)
    {
        source = &hotbar.slots[hSlot];
        dragged = *source;
        *source = ItemStack{};
    }
}

void ItemDragger::OnMouseRelease(float mouseX, float mouseY, float screenW, float screenH, Inventory& inventory, Hotbar& hotbar)
{
    if (!source) return;

    float mx = MouseToCenteredPixelX(mouseX, screenW);
    float my = MouseToCenteredPixelY(mouseY, screenH);

    ItemStack* target = nullptr;

    int invSlot = inventory.SlotAt(mx, my);
    if (invSlot >= 0)
    {
        target = &inventory.slots[invSlot];
    }
    else
    {
        int hbarSlot = hotbar.SlotAt(mx, my, screenH);
        if (hbarSlot >= 0)
        {
            target = &hotbar.slots[hbarSlot];
        }
    }

    if (!target || target == source)
    {
        *source = dragged;
    }
    else if (target->type == dragged.type && target->count < ItemStack::maxCount)
    {
        int canAdd = ItemStack::maxCount - target->count;
        int add = std::min(canAdd, dragged.count);
        target->count += add;
        dragged.count -= add;

        if (dragged.count > 0)
        {
            *source = dragged;
        }
    }
    else
    {
        *source = *target;
        *target = dragged;
    }

    dragged = ItemStack{};
    source = nullptr;
}