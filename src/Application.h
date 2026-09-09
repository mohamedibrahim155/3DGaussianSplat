#pragma once
#include "OpenGLCommon.h"

#include "Camera.h"
#include "GaussianSplat.h"

class Shader;

struct PointVertex
{
   glm::vec3 position;
   glm::vec3 colour;
};

struct DepthIndex
{ 
   float depth; 
   std::uint32_t index;
};

namespace gs {

   class Application
   {
   public:
      void init();
      void initialiseWindow();
      void run();
      void shutdown();

      void onScroll(double yOffset);
      void onMouseButton(int button, int action);
      void onCursorPosition(double x, double y);

   private:
      void loadScene(const std::string& path);
      void computeSceneBounds();
      void createBuffers();
      void processInput(float deltaTime);
      void sortSplats(const glm::mat4& viewModel);
      GLFWwindow* m_window = nullptr;

      GLuint VBO = 0;
      GLuint VAO = 0;

      GLuint quadVBO = 0;
      GLuint gaussianVBO = 0;

      std::vector<glm::vec3> centroids;
      std::vector<PointVertex> points;
      std::vector<GPUGaussians> gaussians;
      std::vector<DepthIndex> depths;
      std::vector<GPUGaussians> sorted;
   

      Shader* defaultShader = nullptr;
      Camera* camera = nullptr;
      SceneOrbit orbit;

      glm::vec3 sceneCentre{ 0.0f };
      float sceneRadius = 1.0f;

      bool dragging = false;
      bool firstMouse = true;
      double lastMouseX = 0.0;
      double lastMouseY = 0.0;
   };

} // namespace gs
