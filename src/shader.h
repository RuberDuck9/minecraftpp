#ifndef SHADER_H
#define SHADER_H

#include <string>

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

class Shader {
public:
  // constuctor to open, compile, and link the vertex and fragment shaders
  Shader(const char *VERTEX_PATH, const char *FRAGMENT_PATH);

  // set shader to be used by OpenGL
  void use();

  // set a boolean uniform
  void setBool(const std::string &NAME, const bool &VALUE) const;
  // set an integer uniform
  void setInt(const std::string &NAME, const int &VALUE) const;
  // set a float uniform
  void setFloat(const std::string &NAME, const float &VALUE) const;
  // set a 4x4 matrix uniform
  void setMat4(const std::string &NAME, const glm::mat4 &VALUE) const;

private:
  // store unique shader ID
  unsigned int ID;
};

#endif
