#pragma once

#include <cstdint>	

enum BlockType
{
	AIR = 0,
	GRASS,
	DIRT,
	STONE,
	OAK_PLANKS,
	GLASS,
	WATER,
	OAK_LOG,
	OAK_LEAVES,
	SAND,
	SNOW,
	BEDROCK,
	COBBLESTONE,
	POOP,
	BASALT,
	TALL_GRASS,
	RED_FLOWER,
};

enum class RenderGroup : uint8_t
{
	Opaque = 0,
	Leaves = 1, // alpha clip
	Water  = 2, // translucent
	Glass  = 3, // translucent
	Count
};

inline RenderGroup GetRenderGroup(BlockType b)
{
	switch (b)
	{
	case OAK_LEAVES: return RenderGroup::Leaves;
	case TALL_GRASS: return RenderGroup::Leaves;
	case RED_FLOWER: return RenderGroup::Leaves;
	case WATER:      return RenderGroup::Water;
	case GLASS:      return RenderGroup::Glass;
	default:         return RenderGroup::Opaque;
	}
}

inline bool IsRenderable(BlockType b)
{
	return b != AIR;
}

struct BlockData
{
	int top;
	int bottom;
	int side;
};

inline int GetTopTile(BlockType type)
{
	constexpr int ATLAS = 16;

	auto tile = [](int x, int y) { return y * ATLAS + x; };

	switch (type)
	{
	case GRASS:       return tile(0, 15);
	case DIRT:        return tile(2, 15);
	case STONE:       return tile(1, 15);
	case OAK_PLANKS:  return tile(4, 15);
	case GLASS:       return tile(3, 11);
	case WATER:       return tile(12, 3);
	case OAK_LOG:     return tile(5, 14);
	case OAK_LEAVES:  return tile(4, 12);
	case SAND:        return tile(2, 14);
	case SNOW:        return tile(2, 11);
	case BEDROCK:     return tile(1, 6);
	case COBBLESTONE: return tile(0, 14);
	case POOP:        return tile(9, 0);
	case BASALT:      return tile(6, 15);
	case TALL_GRASS:  return tile(5, 10);
	case RED_FLOWER:  return tile(12, 15);
	default:          return -1;
	}
}