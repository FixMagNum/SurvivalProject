#include "Block.h"
#include "Inventory.h"
#include "utils/SlotLayout.h"

#include <filesystem>
#include <fstream>

int Inventory::SlotAt(float mouseX, float mouseY) const
{
    return FindSlotAt(mouseX, mouseY, Inventory::cols, Inventory::rows, StartX(GridWidth(Inventory::cols)), StartY(GridHeight(Inventory::rows)));
}

void Inventory::Save()
{
    std::filesystem::create_directories("saves");
    std::ofstream f("saves/inventory.bin", std::ios::binary);
    if (!f) return;
    for (int i = 0; i < size; i++)
    {
        f.write((char*)&slots[i].type, sizeof(BlockType));
        f.write((char*)&slots[i].count, sizeof(int));
    }
}

void Inventory::Load()
{
    std::ifstream f("saves/inventory.bin", std::ios::binary);
    if (!f) return;
    for (int i = 0; i < size; i++)
    {
        f.read((char*)&slots[i].type, sizeof(BlockType));
        f.read((char*)&slots[i].count, sizeof(int));
    }
}