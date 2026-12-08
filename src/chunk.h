#include <cstdint>
#include <stdint.h>
#include <vector>

#include "shader.h"
#include "block_types.h"

#include <FastNoiseLite.h>

// define chunk dimensions
const inline uint8_t CHUNK_SIZE = 16;

// NOTE **************
// for world coordinates:
// north = +z
// south = -z
// east = +x
// west = -x
// top/above = +y
// bottom/below = -y

enum Direction { 
  NORTH = 0, 
  SOUTH = 1, 
  EAST = 2, 
  WEST = 3, 
  TOP, ABOVE = 4, 
  BOTTOM, BELOW = 5
};

// define structs to store chunk, face, vertex, and texture data
struct ChunkPos {
  int64_t x, y, z;

  bool operator==(const ChunkPos& OTHER_POS) const {
    return (x == OTHER_POS.x 
         && y == OTHER_POS.y 
         && z == OTHER_POS.z);
  }
};

struct FacePos {
  uint8_t x, y, z;
};

struct Vertex {
  uint8_t x, y, z;
  uint8_t u, v;
};

struct UV {
  uint8_t u, v;
};

// array to assist with sorting out each individual vertex for each voxel face
const inline FacePos FACE_CORNERS[6][4] = {
    {{0, 0, 1}, {1, 0, 1}, {1, 1, 1}, {0, 1, 1}}, // north
    {{1, 0, 0}, {0, 0, 0}, {0, 1, 0}, {1, 1, 0}}, // south
    {{1, 0, 1}, {1, 0, 0}, {1, 1, 0}, {1, 1, 1}}, // east
    {{0, 0, 0}, {0, 0, 1}, {0, 1, 1}, {0, 1, 0}}, // west
    {{0, 1, 1}, {1, 1, 1}, {1, 1, 0}, {0, 1, 0}}, // top
    {{0, 0, 0}, {1, 0, 0}, {1, 0, 1}, {0, 0, 1}}, // bottom
};

class Chunk {

public:

  // constructor
  Chunk(const ChunkPos &N_CHUNK_POS, const Shader &N_CUSTOM_SHADER);

  // comparison operator implementation (i'm only checking the position here because in theory two chunks should never occupy the same coordinates)
  bool operator==(const Chunk& OTHER_CHUNK) {
    return (this->CHUNK_POS.x == OTHER_CHUNK.CHUNK_POS.x) &&
           (this->CHUNK_POS.y == OTHER_CHUNK.CHUNK_POS.y) &&
           (this->CHUNK_POS.z == OTHER_CHUNK.CHUNK_POS.z);
  }

  // assign a block ID to each position within the chunk
  void generateChunkState(void);

  // generate the actual chunk mesh
  void generateChunkMesh(void);

  // send the chunk mesh to the gpu
  void bufferChunkData(void);

  // render the loaded chunk gpu data
  void renderChunkMesh(void) const;

  // clear the chunk from gpu memory and mark it to not be rendered
  void unloadChunk(void);

  // update the neighbors array
  void setNeighbor(Chunk* neighbor, Direction direction);

  // assign a pointer to a neighboring chunk in the neighbors array
  const Chunk* getNeighbor(Direction direction) const;

  // function to return the position of the chunk
  ChunkPos getChunkPos(void) const;

  // return if the chunk's terrain has been generated
  bool terrainIsGenerated(void) const;

  // return if the chunk is initialized
  bool meshIsReady(void) const;

  // return if the chunk is loaded (or should be anyway)
  bool chunkIsLoaded(void) const;

private:
  // store the chunk coordinate (in increments of 16 compared to world coordinates)
  const ChunkPos CHUNK_POS;

  // array to store the unique block at each position within the chunk
  blockType chunkState[CHUNK_SIZE][CHUNK_SIZE][CHUNK_SIZE];

  // object to store noise settings and vector to store generated values
  FastNoiseLite noise;

  // vectors used to store the vertices and indices for the chunk mesh
  std::vector<Vertex> vertices;
  std::vector<unsigned int> indices;

  // variable to pass to gl draw elements call so that even if indices get erased the correct count is still kept
  size_t bufferedIndexCount;

  // store a reference the shader in use (for uploading the model matrix to normalize coordinates during rendering)
  const Shader &CUSTOM_SHADER;

  // model matrix to store the chunk's position normalization
  glm::mat4 model;

  // vertex objects to store the chunk data on the gpu
  GLuint VAO, VBO, EBO;

  // store if the chunk's gl objects have been set up yet
  bool chunkInitialized;

  // store if the chunk's terrain has been generated yet
  bool terrainGenerated;

  // store whether or not the chunk is ready to be loaded
  bool meshReady;

  // store if the chunk is loaded
  bool chunkLoaded;

  // array to store pointers to all the neighboring chunks
  Chunk* neighbors[6];

  // return true if a face neighbors air in a given direction
  bool faceExposed(const FacePos &FACEPOS, Direction direction) const;

  // function to return the texture atlas coordinates for each block face
  UV getUV(const uint8_t &FACE, const blockType &BLOCK) const;

  // generate an individual chunk face and add it's data to the vertex and index vectors
  void generateFace(const FacePos &FACE_POS, const uint8_t &FACE, const blockType &BLOCK);
};
