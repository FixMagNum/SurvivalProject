#pragma once

#include "ItemStack.h"

class Inventory;

class Hotbar;

class ItemDragger
{
public:
    void OnMousePress(float mouseX, float mouseY, float screenW, float screenH, Inventory& inventory, Hotbar& hotbar);
    void OnMouseRelease(float mouseX, float mouseY, float screenW, float screenH, Inventory& inventory, Hotbar& hotbar);

    const ItemStack& Dragged() const { return dragged;}
private:
    ItemStack dragged;
    ItemStack* source = nullptr;
};