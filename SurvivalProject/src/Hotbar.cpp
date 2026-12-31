#include "Hotbar.h"
#include "utils/SlotLayout.h"

#include <filesystem>
#include <fstream>

void Hotbar::ScrollSlot(int delta)
{
    activeSlot = (activeSlot + delta + size) % size;
}

void Hotbar::SetSlot(int index)
{
    if (index >= 0 && index < size)
        activeSlot = index;
}

void Hotbar::Save() const
{
    std::filesystem::create_directories("saves");
    std::ofstream f("saves/hotbar.bin", std::ios::binary);
    if (!f) return;
    for (int i = 0; i < size; i++)
    {
        f.write((char*)&slots[i].type, sizeof(BlockType));
        f.write((char*)&slots[i].count, sizeof(int));
    }
}

void Hotbar::Load()
{
    std::ifstream f("saves/hotbar.bin", std::ios::binary);
    if (!f) return;
    for (int i = 0; i < size; i++)
    {
        f.read((char*)&slots[i].type, sizeof(BlockType));
        f.read((char*)&slots[i].count, sizeof(int));
    }
}

int Hotbar::SlotAt(float mouseX, float mouseY, float screenHeight) const
{
    return FindSlotAt(mouseX, mouseY, Hotbar::size, 1, StartX(GridWidth(Hotbar::size)), HotbarStartY(screenHeight));
}