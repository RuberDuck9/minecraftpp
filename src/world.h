#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <atomic>
#include <cstddef>
#include <functional>
#include <mutex>
#include <unordered_map>
#include <deque>

#include "chunk.h"
#include "camera.h"

template<>
struct std::hash<ChunkPos> {

  std::size_t operator()(const ChunkPos &CHUNK_POS) const {
    using std::hash;
    return ((hash<int64_t>()(CHUNK_POS.x)
          ^ (hash<int64_t>()(CHUNK_POS.y) << 1)) >> 1)
          ^ (hash<int64_t>()(CHUNK_POS.z) << 1);
  }

};

class World {
public:
  // constructor
  World(const Shader &N_CUSTOM_SHADER, const Camera &N_CAMERA);

  // THREAD 1 - queue all chunks within render distance of the player to be loaded if they are not already
  void queueChunkLoading(void);

  // THREAD 2 - take an element from the terrain generation queue, generate it, and then send it to the mesh generation queue
  void processTerrainGenerationQueue(void);

  // THREAD 3 - take an element from the mesh generation queue, generate it, and then send it to the gpu buffer queue
  void processMeshGenerationQueue(void);

  // THREAD 4 - send chunks outside of render distance to the unload queue
  void unloadChunk();

  // THREAD 0 (main) - take an element from the buffer queue and buffer its data to the gpu
  void processBufferQueue(void);

  // THREAD 0 (main) - unload all chunks outside of render distance
  void processUnloadQueue(void);

  // THREAD 0 (main) - loop through the unordered map and render it all
  void renderWorld(void);

  // return true if the target chunk is already in the rendering pipeline
  bool chunkInPipeline(const Chunk* CHUNK);

  // return a neighboring chunk in a specified direction if it exists
  Chunk* searchNeighbor(const Chunk& CHUNK, Direction direction);

  // update the neighrs array for a chunk with all of its neighboring chunks
  bool updateNeighbors(Chunk& chunk);

  void closeWorld(void);

private:

  // store references to the camera and shader objects
  const Shader &CUSTOM_SHADER;
  const Camera &CAMERA;

  // define how wide of an area around the player should be rendered
  const int RENDER_DISTANCE = 8;

  // atomic variable to control the stoppage of each independant thread
  std::atomic<bool> shouldGenerateWorld = true;

  // unordered map to store the data for every generated chunk
  std::unordered_map<ChunkPos, Chunk> loadedChunks; 
  std::unordered_map<ChunkPos, Chunk> generatedChunks; 

  // deque and mutex variables for each part of the pipeline
  // the deque stores the objects moving through the pipeline
  // the mutexes are used to make sure that no part of the pipeline is double accessed 
  std::mutex loadedChunksMutex;
  std::mutex generatedChunksMutex;

  std::deque<Chunk*> terrainGenerationQueue;
  std::mutex terrainGenerationQueueMutex;

  std::deque<Chunk*> meshGenerationQueue;
  std::mutex meshGenerationQueueMutex;

  std::deque<Chunk*> bufferQueue;
  std::mutex bufferQueueMutex;

  std::deque<Chunk*> unloadQueue;
  std::mutex unloadQueueMutex;
};
