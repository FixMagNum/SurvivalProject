#pragma once

#include "Chunk.h"

#include <vector>
#include <unordered_map>
#include <memory>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <functional>

struct ChunkKey
{
    int x, y, z;

    bool operator==(const ChunkKey& o) const { return x == o.x && y == o.y && z == o.z; }
};

struct ChunkKeyHash 
{
    size_t operator()(const ChunkKey& k) const
    {
        size_t h = std::hash<int>()(k.x);
        h ^= std::hash<int>()(k.y) << 16;
        h ^= std::hash<int>()(k.z) << 32;
        return h;
    }
};

struct RaycastResult
{
    bool hit = false;

    // Hitted block coordinates
    int worldX = 0, worldY = 0, worldZ = 0;
    
    // Face normal (direction to place a block)
    int normalX = 0, normalY = 0, normalZ = 0;
};

// Ghost block: local coordinates + type of block for the target chunk.
struct PendingBlock
{
    int lx, ly, lz;
    
    BlockType type;
};

// Simple thread pool: N worker threads pull tasks from a queue.
class ThreadPool
{
public:
    ThreadPool(int numThreads);
    ~ThreadPool();

    size_t QueueSize()
    {
        std::lock_guard<std::mutex> lock(mutex);
        return tasks.size();
    }

    void Enqueue(std::function<void()> task);

    void Stop();

    bool IsStopping() const { return stopping; }

private:
    std::vector<std::thread> workers;

    std::queue<std::function<void()>> tasks;
    
    std::mutex mutex;
    
    std::condition_variable cv;
    
    bool stopping = false;
};

class World
{
public:
    World();
    ~World();

    // Horizontal chunk load and unload radius
    static const int LOAD_RADIUS = 12;
    static const int UNLOAD_RADIUS = 12;
    
    // Vertical chunk load radius
    static const int LOAD_RADIUS_Y = 4;

    void Update(int playerChunkX, int playerChunkY, int playerChunkZ, glm::vec3 cameraFront);

    void UnloadDistantChunks(int playerChunkX, int playerChunkY, int playerChunkZ);
    int  UploadPendingChunks(int maxPerFrame = 4);

    void SetBlock(int worldX, int worldY, int worldZ, BlockType type);
    void RebuildChunkAt(int worldX, int worldY, int worldZ);

    void SaveChunk(Chunk* chunk);
    void LoadChunkDelta(Chunk* chunk);

    RaycastResult Raycast(glm::vec3 origin, glm::vec3 direction, float maxDistance);

    BlockType GetBlock(int worldX, int worldY, int worldZ);

    // Mutex is required since worker threads modify chunkMap.
    std::mutex chunkMapMutex;

    std::unordered_map<ChunkKey, std::unique_ptr<Chunk>, ChunkKeyHash> chunkMap;

private:
    ThreadPool threadPool;

    // Out-of-bounds structure blocks per target chunk, applied right after its Generate().
    std::mutex ghostBlocksMutex;

    std::unordered_map<ChunkKey, std::vector<PendingBlock>, ChunkKeyHash> ghostBlocks;

    // Queues chunk generation and mesh building on a worker thread.
    void ScheduleChunk(int cx, int cy, int cz);

    // Links neighbor pointers for the chunk (must be called under chunkMapMutex).
    void LinkNeighbors(Chunk* chunk);
};