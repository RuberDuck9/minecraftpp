#ifndef CAMERA_H
#define CAMERA_H

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

enum CameraMovement { FORWARD, BACKWARD, LEFT, RIGHT, UP, DOWN };

const double YAW = -90.0;
const double PITCH = 0.0;
const double SPEED = 10.0;
const double SENSITIVITY = 0.1;
const double FOV = 100.0;

class Camera {
public:
  // store camera position
  glm::dvec3 cameraPos;
  glm::dvec3 cameraChunkPos = glm::vec3(0.0f, 0.0f, 0.0f);
  glm::dvec3 cameraFront;
  glm::dvec3 worldUp;
  glm::dvec3 cameraUp;
  glm::dvec3 cameraRight;

  // store camera angle
  double yaw;
  double pitch;

  // paramters to configure how fast the camera moves, pans, and the fov of the persective matrix
  double movementSpeed;
  double mouseSensitivity;
  double fov;

  // constructor
  Camera(glm::vec3 nCameraPos = glm::dvec3(0.0f, 0.0f, 0.0f), glm::dvec3 nWorldUp = glm::dvec3(0.0f, 1.0f, 0.0f), double nYaw = YAW, double nPitch = PITCH) : cameraFront(glm::dvec3(0.0f, 0.0f, -1.0f)), movementSpeed(SPEED), mouseSensitivity(SENSITIVITY), fov(FOV) {
    this->cameraPos = nCameraPos;
    this->worldUp = nWorldUp;
    this->yaw = nYaw;
    this->pitch = nPitch;
    updateCameraVectors();
  }

  // get the view matrix for the camera based off its position
  glm::mat4 getViewMatrix();

  // update camera position based on keyboard inputs
  void processKeyboard(CameraMovement direction, double deltaTime);

  // update camera angles variables based on mouse input and call function to recalculate camera position matrices
  void processMouse(double xoffset, double yoffset);

private:
  // recalculate camera position matrices based on angle variables
  void updateCameraVectors();
};

#endif
