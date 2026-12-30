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
        f.write((char*)&slots[i].type, sizeof(BlockType));
        f.write((char*)&slots[i].count, sizeof(int));
    }
}

void Hotbar::Load()
{
    std::ifstream f("saves/hotbar.bin", std::ios::binary);
    if (!f) return;
    for (int i = 0; i < SLOTS; i++)
    {
        f.read((char*)&slots[i].type, sizeof(BlockType));
        f.read((char*)&slots[i].count, sizeof(int));
    }
}