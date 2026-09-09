#include "Camera.h"


void Camera::processScrollView(float yOffset)
{
   fov -= yOffset;

   if (fov < 1.0f)
   {
      fov = 1;
   }

   if (fov > 45.0f)
   {
      fov = 45;
   }
}

void Camera::processKeyboard(int direction, float deltaTime)
{
   float velocity = moveSpeed * deltaTime;


   if (direction == 0) // front
      position += front * velocity;
   if (direction == 1)  // back
      position -= front * velocity;

   if (direction == 2)// left
   {
      glm::vec3 right = glm::cross(front, up);
      position -= glm::normalize(right) * velocity;
   }
   if (direction == 3) // right
   {
      glm::vec3 right = glm::cross(front, up);
      position += glm::normalize(right) * velocity;
   }
}

void Camera::processMouseMovement(float xOffset, float yOffset)
{
   xOffset *= mouseSensitivity;
   yOffset *= mouseSensitivity;

   yaw += xOffset;
   pitch += yOffset;

   if (pitch >= 89.0f)
      pitch = 89.0f;

   if (pitch < -89.0f)
      pitch = -89.0f;


   glm::vec3 direction;

   direction.x = glm::cos(glm::radians(yaw)) * glm::cos(glm::radians(pitch));
   direction.y = glm::sin(glm::radians(pitch));
   direction.z = glm::sin(glm::radians(yaw)) * glm::cos(glm::radians(pitch));

   front = glm::normalize(direction);

}
