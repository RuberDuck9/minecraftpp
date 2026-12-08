#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <atomic>
#include <chrono>
#include <cmath>
#include <mutex>
#include <unordered_map>
#include <deque>
#include <algorithm>
#include <thread>

#include "world.h"

World::World(const Shader &N_CUSTOM_SHADER, const Camera &N_CAMERA) : CUSTOM_SHADER(N_CUSTOM_SHADER), CAMERA(N_CAMERA) {}

// THREAD 1 - queue all chunks within render distance of the player to be loaded if they are not already
void World::queueChunkLoading(void) {

  // loop forever as long as the world needs to be generated
  while (shouldGenerateWorld) {
    // grab the current player/camera position
    double camX = CAMERA.cameraPos.x;
    double camY = CAMERA.cameraPos.y;
    double camZ = CAMERA.cameraPos.z;

    // define a search radius around the current position
    int radius = RENDER_DISTANCE * CHUNK_SIZE;

    // use integer truncation to store the relative chunk coordinate for the position being searched
    int chunkX, chunkY, chunkZ;

    // loop through a 3d sphere around the current position
    for (double px = camX - radius; px <= camX + radius; px++) {
      for (double py = camY - radius; py <= camY + radius; py++) {
        for (double pz = camZ - radius; pz <= camZ + radius; pz++) {

          // check if the position being checked is within the search radius
          double dx = camX - px, dy = camY - py, dz = camZ - pz;
          double distance = dx * dx + dy * dy + dz * dz;
          distance = sqrt(distance);

          if (distance <= radius) {

            std::lock_guard<std::mutex> loadedGuard(loadedChunksMutex);

            // calculate normalized chunk coordinates and use them to generate a target chunk
            chunkX = static_cast<int>(px / CHUNK_SIZE);
            chunkY = static_cast<int>(py / CHUNK_SIZE);
            chunkZ = static_cast<int>(pz / CHUNK_SIZE);
            ChunkPos targetChunkPos = {chunkX, chunkY, chunkZ};

            // check if the target chunk exists yet
            std::unordered_map<ChunkPos, Chunk>::iterator targetChunk = loadedChunks.find(targetChunkPos);

            // runs if the target chunk does not yet exist
            if (targetChunk == loadedChunks.end()){

              // generate the target chunk and add it to the Chunks unordered_map
              loadedChunks.emplace(targetChunkPos, Chunk(targetChunkPos, CUSTOM_SHADER));

              // find where the new chunk was added to the map, and pass a pointer to that location to the load queue
              std::unordered_map<ChunkPos, Chunk>::iterator freshChunk = loadedChunks.find(targetChunkPos);

              terrainGenerationQueueMutex.lock();
              terrainGenerationQueue.push_back(&freshChunk->second);
              terrainGenerationQueueMutex.unlock();
            // if the chunk does exist, check if it it's loaded; if it is loaded then update its neighbors array and regenerate its mesh, otherwise just load it
            } else if (targetChunk->second.chunkIsLoaded() ) {
              // temporarily disabled because this nukes performance for some reason
              if (!chunkInPipeline(&targetChunk->second)) {
                if(terrainGenerationQueue.empty() && updateNeighbors(targetChunk->second) ) {
                  meshGenerationQueueMutex.lock();
                  meshGenerationQueue.push_back(&targetChunk->second);
                  meshGenerationQueueMutex.unlock();
                }
              }
            } else if (!targetChunk->second.chunkIsLoaded() ) {
              if (!chunkInPipeline(&targetChunk->second)) {
                meshGenerationQueueMutex.lock();
                meshGenerationQueue.push_back(&targetChunk->second);
                meshGenerationQueueMutex.unlock();
              }
            }
          }
        }
      }
    }
  }
}

// THREAD 2 - take an element from the terrain generation queue, generate it, and then send it to the mesh generation queue
void World::processTerrainGenerationQueue(void) {
  while(shouldGenerateWorld) {
    Chunk* chunk = nullptr;
    {
      std::lock_guard<std::mutex> terrainGenerationLock(terrainGenerationQueueMutex);
      if (!terrainGenerationQueue.empty()) {
        chunk = terrainGenerationQueue.front();
        terrainGenerationQueue.pop_front();
      }
    }
    if (chunk != nullptr) {
      chunk->generateChunkState();

      meshGenerationQueueMutex.lock();
      meshGenerationQueue.push_back(chunk);
      meshGenerationQueueMutex.unlock();
    }
  }
}

// THREAD 3 - take an element from the mesh generation queue, generate it, and then send it to the gpu buffer queue
void World::processMeshGenerationQueue(void) {
  while(shouldGenerateWorld) {
    Chunk* chunk = nullptr;
    {
      std::lock_guard<std::mutex> meshGenerationLock(meshGenerationQueueMutex);
      if (!meshGenerationQueue.empty()) {
        chunk = meshGenerationQueue.front();
        meshGenerationQueue.pop_front();
      }
    }
    if (chunk != nullptr) {
      {
        std::lock_guard<std::mutex> loadedChunksLock(loadedChunksMutex);
        chunk->generateChunkMesh();
      }

      bufferQueueMutex.lock();
      bufferQueue.push_back(chunk);
      bufferQueueMutex.unlock();
    }
  }
}

// THREAD 4 - send chunks outside of render distance to the unload queue
void World::unloadChunk() {
  while (shouldGenerateWorld) {
    // grab the current player/camera position
    double camX = CAMERA.cameraPos.x;
    double camY = CAMERA.cameraPos.y;
    double camZ = CAMERA.cameraPos.z;

    // define a search radius around the current position
    int radius = RENDER_DISTANCE * 16;

    // iterate through every loaded chunk
    loadedChunksMutex.lock();
    for (std::unordered_map<ChunkPos, Chunk>::iterator targetChunk = loadedChunks.begin(); targetChunk != loadedChunks.end(); targetChunk++) { 

      // verify that the chunk being checked is still loaded (don't add stuff to the queue twice)
      if (targetChunk->second.chunkIsLoaded()){

        // calculate the distance of the chunk away from the player
        double dx = camX - static_cast<double>(targetChunk->first.x * 16), dy = camY - static_cast<double>(targetChunk->first.y * 16), dz = camZ - static_cast<double>(targetChunk->first.z * 16);
        double distance = dx * dx + dy * dy + dz * dz;
        distance = std::sqrt(distance);

        // shrink the distance a little so there's a small buffer between loading and unloading (so border chunks don't flicker in and out)
        distance -= 17;

        // check if the chunk is outside of render distance, if so unload it
        if (distance > radius) {

          // make sure the chunk isn't already somewhere in the pipeline before trying to unload it
          if (!chunkInPipeline(&targetChunk->second)) {
            unloadQueueMutex.lock();
            unloadQueue.push_back(&targetChunk->second);
            unloadQueueMutex.unlock();
          }
        }
      }
    }
    loadedChunksMutex.unlock();

    // wait for a little bit to pause constantly spamming the loadedChunks mutex (so chunks can generate)
    std::this_thread::sleep_for(std::chrono::milliseconds(1500));
  }
}

// THREAD 0 (main) - take an element from the buffer queue and buffer its data to the gpu
void World::processBufferQueue(void) {
  double startTime = glfwGetTime();
  double currentTime;

  // buffer chunks until 5 milliseconds passes (i don't check if the queue is empty because sometimes it is empty for a only a split
  // second and that causes a whole buffering job to be effectively canceled
  while (true) {
    Chunk* chunk = nullptr;
    {
      std::lock_guard<std::mutex> bufferQueueLock(bufferQueueMutex);
      if (!bufferQueue.empty()) {
        chunk = bufferQueue.front();
        bufferQueue.pop_front();
      }
    }
    if (chunk != nullptr) {
      // ensure that a mesh has been generated for the chunk before sending it to the gpu
      if (chunk->meshIsReady()) {
        chunk->bufferChunkData();
      }
    }

    // check how much time has passed and break if it has been over 5 milliseconds
    currentTime = glfwGetTime();
    if (currentTime - startTime > 0.005) {
      break;
    }

  }
}

// THREAD 0 (main) - unload all chunks outside of render distance
void World::processUnloadQueue(void) {
  while (!unloadQueue.empty()) {
      Chunk* chunk = unloadQueue.front();
      chunk->unloadChunk();

      {
        std::lock_guard<std::mutex> loadedChunksLock(loadedChunksMutex);

        for (unsigned int i = NORTH; i <= BOTTOM; i++) {
          Chunk* n = searchNeighbor(*chunk, static_cast<Direction>(i));
          if (n != nullptr) {
            n->setNeighbor(nullptr, static_cast<Direction>(i ^ 1u));
          }
        } 

        std::unordered_map<ChunkPos, Chunk>::iterator targetChunk = loadedChunks.find(chunk->getChunkPos());

        if (targetChunk != loadedChunks.end()) {
          loadedChunks.erase(targetChunk);
        }

      }

      std::lock_guard<std::mutex> unloadQueueLock(unloadQueueMutex);
      unloadQueue.pop_front();
  }
}

// THREAD 0 (main) - loop through the unordered map and render it all
void World::renderWorld(void) {
  std::lock_guard<std::mutex> loadedChunksLock(loadedChunksMutex); 

  for (std::unordered_map<ChunkPos, Chunk>::const_iterator it = loadedChunks.begin(); it != loadedChunks.end(); it++) { 
    if (it->second.chunkIsLoaded()) {
    // if the chunk mesh isn't ready, wait for a moment until the other thread finishes generating it
    // i'm actually not quite sure why this works since the chunk won't be buffered if it isn't already, but it works so i'm not touching it
    while (!it->second.meshIsReady()) {}

    // get the second element of the unordered map (so the chunk itself, not the hash)
    it->second.renderChunkMesh();
    }
  }
}

// return true if the target chunk is already in the rendering pipeline
bool World::chunkInPipeline(const Chunk* CHUNK) {

  terrainGenerationQueueMutex.lock();
  std::deque<Chunk*>::const_iterator targetChunkTerrainQueuePosition = std::find(terrainGenerationQueue.begin(), terrainGenerationQueue.end(), CHUNK);
  bool inTerrainGenerationQueue = !(targetChunkTerrainQueuePosition == terrainGenerationQueue.end());
  terrainGenerationQueueMutex.unlock();
  if (inTerrainGenerationQueue) {
    return true;
  }

  meshGenerationQueueMutex.lock();
  std::deque<Chunk*>::const_iterator targetChunkMeshQueuePosition = std::find(meshGenerationQueue.begin(), meshGenerationQueue.end(), CHUNK);
  bool inMeshGenerationQueue = !(targetChunkMeshQueuePosition == meshGenerationQueue.end());
  meshGenerationQueueMutex.unlock();
  if (inMeshGenerationQueue) {
    return true;
  }

  bufferQueueMutex.lock();
  std::deque<Chunk*>::const_iterator targetChunkBufferQueuePosition = std::find(bufferQueue.begin(), bufferQueue.end(), CHUNK);
  bool inBufferQueue = !(targetChunkBufferQueuePosition == bufferQueue.end());
  bufferQueueMutex.unlock();
  if (inBufferQueue) {
    return true;
  }

  unloadQueueMutex.lock();
  std::deque<Chunk*>::const_iterator targetChunkUnloadQueuePosition = std::find(unloadQueue.begin(), unloadQueue.end(), CHUNK);
  bool inUnloadQueue = !(targetChunkUnloadQueuePosition == unloadQueue.end());
  unloadQueueMutex.unlock();
  if (inUnloadQueue) {
    return true;
  }

  // if every search turned up false, it should be safe to assume the chunk isn't in the pipeline
  return false;
}

// return a neighboring chunk in a specified direction if it exists
Chunk* World::searchNeighbor(const Chunk& CHUNK, Direction direction) {
  ChunkPos currentChunkPos = CHUNK.getChunkPos();
  ChunkPos targetChunkPos;

  // generate a position for where to search based on the current chunk position and the search direction
  switch (direction) {
    case NORTH:
      targetChunkPos = {currentChunkPos.x, currentChunkPos.y, currentChunkPos.z + 1};
      break;
    case SOUTH:
      targetChunkPos = {currentChunkPos.x, currentChunkPos.y, currentChunkPos.z - 1};
      break;
    case EAST:
      targetChunkPos = {currentChunkPos.x + 1, currentChunkPos.y, currentChunkPos.z};
      break;
    case WEST:
      targetChunkPos = {currentChunkPos.x - 1, currentChunkPos.y, currentChunkPos.z};
      break;
    case ABOVE:
      targetChunkPos = {currentChunkPos.x, currentChunkPos.y + 1, currentChunkPos.z};
      break;
    case BELOW:
      targetChunkPos = {currentChunkPos.x, currentChunkPos.y - 1, currentChunkPos.z};
      break;
    // if an invald enum is passed, return a nullptr since this is indefined behavior (and should never happen)
    default:
      return nullptr;
  }

  // check if the target chunk exists within the chunk map
  std::unordered_map<ChunkPos, Chunk>::iterator targetChunk = loadedChunks.find(targetChunkPos);

  // if it does, return a pointer to it
  if (targetChunk != loadedChunks.end() && targetChunk->second.terrainIsGenerated()){
    return &targetChunk->second;
  // if not found, return a nullptr
  } else {
    return nullptr;
  }

}

// update the neighrs array for a chunk with all of its neighboring chunks
bool World::updateNeighbors(Chunk& chunk) {
  bool chunkNeighorsChanged = false;

  // get the neighboring chunk, then check if it has already been set
  // if it has, then don't bother updating, if it hasn't, update and make note of the fact that you updated
  for (unsigned int i = NORTH; i <= BOTTOM; i++) {
    Chunk* newNeighbor = searchNeighbor(chunk, static_cast<Direction>(i)); 
    const Chunk* CURRENT_NEIGHBOR = chunk.getNeighbor(static_cast<Direction>(i));
    if (newNeighbor != CURRENT_NEIGHBOR) {
      chunk.setNeighbor( newNeighbor, static_cast<Direction>(i) ); 
      chunkNeighorsChanged = true;
    }
  }

  return chunkNeighorsChanged;
}

void World::closeWorld(void) {
  shouldGenerateWorld = false;
}
