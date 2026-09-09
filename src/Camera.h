#pragma once
#include "OpenGLCommon.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>



class Camera
{
public:

   glm::vec3 position;
   glm::vec3 front;
   glm::vec3 up;



   float yaw;
   float pitch;
   float fov;


   float moveSpeed;
   float mouseSensitivity;

   Camera(glm::vec3 position = glm::vec3(0.0f, 0.0f, 3.0f))
      : position(position), front(glm::vec3(0.0f, 0.0f, -1.0f)), up(glm::vec3(0.0f, 1.0f, 0.0f)),
      yaw(-90.0f), pitch(0.0f), fov(45.0f), moveSpeed(2.5f), mouseSensitivity(0.1f) {}


   glm::mat4 getViewMatrix() { return glm::lookAt(position, position + front, up); }



   void processScrollView(float yOffset);
   void processKeyboard(int direction, float deltaTime);
   void processMouseMovement(float xOffset, float yOffset);

};

struct SceneOrbit
{
   glm::vec3 centre{ 0.0f };
   glm::mat4 rotation{ 1.0f };
   float sensitivity = 0.006f;
   void drag(float xOffset, float yOffset, const Camera& camera)
   {
      const glm::mat4 yaw =
         glm::rotate(glm::mat4(1.0f), xOffset * sensitivity, glm::vec3(0.0f, 1.0f, 0.0f));
      const glm::vec3 right = glm::normalize(glm::cross(camera.front, camera.up));
      const glm::mat4 pitch = glm::rotate(glm::mat4(1.0f), yOffset * sensitivity, right);
      rotation = yaw * pitch * rotation;
   }
   glm::mat4 modelMatrix() const
   {
      return glm::translate(glm::mat4(1.0f), centre)
         * rotation
         * glm::translate(glm::mat4(1.0f), -centre);
   }
};

