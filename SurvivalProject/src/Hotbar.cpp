#include "Hotbar.h"

#include <filesystem>
#include <fstream>

Hotbar::Hotbar() {}

void Hotbar::ScrollSlot(int delta)
{
    activeSlot = (activeSlot + delta + SLOTS) % SLOTS;
}

void Hotbar::SetSlot(int index)
{
    if (index >= 0 && index < SLOTS)
        activeSlot = index;
}

void Hotbar::Save() const
{
    std::filesystem::create_directories("saves");
    std::ofstream f("saves/hotbar.bin", std::ios::binary);
    if (!f) return;
    for (int i = 0; i < SLOTS; i++)
    {
        f.write((char*)&slots[i], sizeof(BlockType));
        f.write((char*)&counts[i], sizeof(int));
    }
}

void Hotbar::Load()
{
    std::ifstream f("saves/hotbar.bin", std::ios::binary);
    if (!f) return;
    for (int i = 0; i < SLOTS; i++)
    {
        f.read((char*)&slots[i], sizeof(BlockType));
        f.read((char*)&counts[i], sizeof(int));
    }
}