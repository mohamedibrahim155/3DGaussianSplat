#include "Application.h"
#include "Shader.h"
#include "GaussianSplatLoader.hpp"

#define SHADER_PATH "Shaders/"
#define ASSETS_PATH "Assets/"

namespace gs {

   namespace {

      void framebufferSize(GLFWwindow*, int width, int height)
      {
         glViewport(0, 0, width, height);
      }
      enum class CameraMovement
      {
         Forward  = 0,
         Backward = 1,
         Left     = 2,
         Right    = 3
      };

      const char* glString(GLenum name)
      {
         const GLubyte* value = glGetString(name);
         return value ? reinterpret_cast<const char*>(value) : "<unknown>";
      }

   } // namespace

   void Application::init()
   {
      initialiseWindow();

      LOG_INFO("Vendor:   {}", glString(GL_VENDOR));
      LOG_INFO("Renderer: {}", glString(GL_RENDERER));
      LOG_INFO("Version:  {}", glString(GL_VERSION));

      loadScene(std::string(ASSETS_PATH) + "scene.ply");
      computeSceneBounds();

      orbit.centre = sceneCentre;

      camera = new Camera(sceneCentre + glm::vec3(0.0f, 0.0f, sceneRadius * 2.5f));
      camera->moveSpeed = sceneRadius * 0.1f;

      defaultShader = new Shader(SHADER_PATH "default.vert", SHADER_PATH "default.frag");

      // Splats are translucent, so draw order replaces depth testing.
      glDisable(GL_DEPTH_TEST);
      glEnable(GL_BLEND);
      glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
      glEnable(GL_PROGRAM_POINT_SIZE); // lets the vertex shader set gl_PointSize

      createBuffers();
   }

   void Application::loadScene(const std::string& path)
   {
      Scene scene = loadPly(path);
      LOG_INFO("Loaded {} splats from {}", scene.splats.size(), path);

      if (scene.splats.empty())
         throw std::runtime_error("Scene contains no splats: " + path);

      centroids.reserve(scene.splats.size());
      for (GaussianSplat& splat : scene.splats)
      {
         splat.centroid.y = -splat.centroid.y;
         splat.rotation[1] = -splat.rotation[1];   // x
         splat.rotation[3] = -splat.rotation[3];   // z
         centroids.push_back(splat.centroid);
      }
      points.reserve(scene.splats.size());

      for (GaussianSplat& splat : scene.splats)
      {
         PointVertex v;
         v.position = splat.centroid;
         v.colour = glm::clamp(
            glm::vec3(0.5f) + kSHC0 * glm::vec3(splat.sphericalHarmonics[0],
               splat.sphericalHarmonics[1],
               splat.sphericalHarmonics[2]),
            0.0f, 1.0f);
         points.push_back(v);
      }

      gaussians.reserve(scene.splats.size());
      for (const GaussianSplat& splat : scene.splats)
      {
         GPUGaussians g;
         g.centroid = splat.centroid;
         g.opacity = splat.opacity;   
         g.scale = splat.scale;    
         g.rotation = splat.rotation;  
         g.color = glm::clamp( glm::vec3(0.5f) + kSHC0 * glm::vec3(splat.sphericalHarmonics[0],  splat.sphericalHarmonics[1], splat.sphericalHarmonics[2]), 0.0f, 1.0f);
         gaussians.push_back(g);
      }
                  
   }

   void Application::computeSceneBounds()
   {
      glm::vec3 sum(0.0f);
      for (const glm::vec3& c : centroids)
         sum += c;

      sceneCentre = sum / static_cast<float>(centroids.size());

      std::vector<float> distances;
      distances.reserve(centroids.size());
      for (const glm::vec3& c : centroids)
         distances.push_back(glm::length(c - sceneCentre));

      const std::size_t k = static_cast<std::size_t>((distances.size() - 1) * 0.95f);
      std::nth_element(distances.begin(), distances.begin() + k, distances.end());
      sceneRadius = std::max(distances[k] * 1.5f, 1.0f);

      LOG_INFO("Scene centre ({:.2f}, {:.2f}, {:.2f}), radius {:.2f}",
         sceneCentre.x, sceneCentre.y, sceneCentre.z, sceneRadius);
   }

 
   void Application::createBuffers()
   {
      GLCall(glGenVertexArrays(1, &VAO));
      GLCall(glBindVertexArray(VAO));


      constexpr glm::vec2 quadCorners[] =
      {
     {-1.0f, -1.0f}, { 1.0f, -1.0f},
     {-1.0f,  1.0f}, { 1.0f,  1.0f},
      };

      GLCall(glGenBuffers(1, &quadVBO));
      GLCall(glBindBuffer(GL_ARRAY_BUFFER, quadVBO));
      GLCall(glBufferData(GL_ARRAY_BUFFER,
         sizeof(quadCorners), quadCorners,
         GL_STATIC_DRAW));


      // points draw
      //GLCall(glBindVertexArray(VAO));
      //GLCall(glBindBuffer(GL_ARRAY_BUFFER, VBO));
      //GLCall(glBufferData(GL_ARRAY_BUFFER,
      //   static_cast<GLsizeiptr>(points.size() * sizeof(PointVertex)),
      //   points.data(),
      //   GL_STATIC_DRAW));


      GLCall(glEnableVertexAttribArray(0));
      GLCall(glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(glm::vec2), nullptr));

      /* glEnableVertexAttribArray(0);
       glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(PointVertex), reinterpret_cast<void*>(offsetof(PointVertex, position)));*/


      GLCall(glGenBuffers(1, &gaussianVBO));
      GLCall(glBindBuffer(GL_ARRAY_BUFFER, gaussianVBO));
      GLCall(glBufferData(GL_ARRAY_BUFFER,
         static_cast<GLsizeiptr>(gaussians.size() * sizeof(GPUGaussians)),
         gaussians.data(),
         GL_DYNAMIC_DRAW));

      constexpr GLsizei stride = sizeof(GPUGaussians);

      GLCall(glEnableVertexAttribArray(1));
      GLCall(glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(offsetof(GPUGaussians, centroid))));
      GLCall(glVertexAttribDivisor(1, 1));

      GLCall(glEnableVertexAttribArray(2));
      GLCall(glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(offsetof(GPUGaussians, opacity))));
      GLCall(glVertexAttribDivisor(2, 1));

      GLCall(glEnableVertexAttribArray(3));
      GLCall(glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(offsetof(GPUGaussians, scale))));
      GLCall(glVertexAttribDivisor(3, 1));

      GLCall(glEnableVertexAttribArray(4));
      GLCall(glVertexAttribPointer(4, 4, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(offsetof(GPUGaussians, rotation))));
      GLCall(glVertexAttribDivisor(4, 1));

      GLCall(glEnableVertexAttribArray(5));
      GLCall(glVertexAttribPointer(5, 3, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(offsetof(GPUGaussians, color))));
      GLCall(glVertexAttribDivisor(5, 1));

      GLCall(glBindVertexArray(0));
      GLCall(glBindBuffer(GL_ARRAY_BUFFER, 0));

      /* glEnableVertexAttribArray(1);
       glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(PointVertex), reinterpret_cast<void*>(offsetof(PointVertex, colour)));*/

   }

   void Application::initialiseWindow()
   {
      if (!glfwInit()) {
         throw std::runtime_error("Failed to initialize GLFW");
      }

      glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
      glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
      glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

      m_window = glfwCreateWindow(1280, 720, "3D Gaussian Splat", nullptr, nullptr);
      if (!m_window) {
         glfwTerminate();
         throw std::runtime_error("Failed to create GLFW window");
      }

      glfwMakeContextCurrent(m_window);
      glfwSetFramebufferSizeCallback(m_window, framebufferSize);
      glfwSwapInterval(1);

      glewExperimental = GL_TRUE;
      if (glewInit() != GLEW_OK) {
         if (m_window) {
            glfwDestroyWindow(m_window);
            glfwTerminate();
         }
         throw std::runtime_error("Failed to initialize GLEW");
      }

      int framebufferWidth = 0;
      int framebufferHeight = 0;
      glfwGetFramebufferSize(m_window, &framebufferWidth, &framebufferHeight);
      glViewport(0, 0, framebufferWidth, framebufferHeight);

      glfwSetWindowUserPointer(m_window, this);

      glfwSetMouseButtonCallback(m_window, [](GLFWwindow* w, int button, int action, int)
         {
            static_cast<Application*>(glfwGetWindowUserPointer(w))->onMouseButton(button, action);
         });

      glfwSetCursorPosCallback(m_window, [](GLFWwindow* w, double x, double y)
         {
            static_cast<Application*>(glfwGetWindowUserPointer(w))->onCursorPosition(x, y);
         });

      glfwSetScrollCallback(m_window, [](GLFWwindow* w, double, double yOffset)
         {
            static_cast<Application*>(glfwGetWindowUserPointer(w))->onScroll(yOffset);
         });
   }

   void Application::run()
   {
      float lastFrame = static_cast<float>(glfwGetTime());

      while (!glfwWindowShouldClose(m_window))
      {
         const float now = static_cast<float>(glfwGetTime());
         const float deltaTime = now - lastFrame;
         lastFrame = now;

         processInput(deltaTime);

         int width = 0;
         int height = 0;
         glfwGetFramebufferSize(m_window, &width, &height);
         glViewport(0, 0, width, height);

         const float aspect = height > 0
            ? static_cast<float>(width) / static_cast<float>(height)
            : 1.0f;

        
         const glm::mat4 viewModel = camera->getViewMatrix() * orbit.modelMatrix();

         sortSplats(viewModel);

         const glm::mat4 projection = glm::perspective( glm::radians(camera->fov), aspect, sceneRadius * 0.01f, sceneRadius * 10.0f);

         glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
         glClear(GL_COLOR_BUFFER_BIT);

         defaultShader->Bind();
         defaultShader->setMat4("view", viewModel);
         defaultShader->setMat4("projection", projection);
         defaultShader->setVec2("viewportSize", glm::vec2(width, height));


         GLCall(glBindVertexArray(VAO));
         GLCall(glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, static_cast<GLsizei>(gaussians.size())));
         GLCall(glBindVertexArray(0));

         glfwSwapBuffers(m_window);
         glfwPollEvents();
      }
   }

   void Application::shutdown()
   {
      LOG_INFO("App shutdown");

      if (VBO) { glDeleteBuffers(1, &VBO); VBO = 0; }
      if (VAO) { glDeleteVertexArrays(1, &VAO); VAO = 0; }
      if (quadVBO) { glDeleteBuffers(1, &quadVBO); quadVBO = 0; }
      if (gaussianVBO) { glDeleteBuffers(1, &gaussianVBO); gaussianVBO = 0; }

      delete defaultShader;
      defaultShader = nullptr;

      delete camera;
      camera = nullptr;

      if (m_window) {
         glfwDestroyWindow(m_window);
         m_window = nullptr;
      }

      glfwTerminate();
   }

   void Application::processInput(float deltaTime)
   {
      if (glfwGetKey(m_window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
         glfwSetWindowShouldClose(m_window, true);

      if (glfwGetKey(m_window, GLFW_KEY_W) == GLFW_PRESS)
         camera->processKeyboard(static_cast<int>(CameraMovement::Forward), deltaTime);
      if (glfwGetKey(m_window, GLFW_KEY_S) == GLFW_PRESS)
         camera->processKeyboard(static_cast<int>(CameraMovement::Backward), deltaTime);
      if (glfwGetKey(m_window, GLFW_KEY_A) == GLFW_PRESS)
         camera->processKeyboard(static_cast<int>(CameraMovement::Left), deltaTime);
      if (glfwGetKey(m_window, GLFW_KEY_D) == GLFW_PRESS)
         camera->processKeyboard(static_cast<int>(CameraMovement::Right), deltaTime);

      const float verticalVelocity = camera->moveSpeed * deltaTime;
      if (glfwGetKey(m_window, GLFW_KEY_Q) == GLFW_PRESS)
         camera->position -= camera->up * verticalVelocity;
      if (glfwGetKey(m_window, GLFW_KEY_E) == GLFW_PRESS)
         camera->position += camera->up * verticalVelocity;

      const float lookSpeed = 90.0f * deltaTime;
      if (glfwGetKey(m_window, GLFW_KEY_LEFT) == GLFW_PRESS)
         camera->processMouseMovement(-lookSpeed, 0.0f);
      if (glfwGetKey(m_window, GLFW_KEY_RIGHT) == GLFW_PRESS)
         camera->processMouseMovement(lookSpeed, 0.0f);
      if (glfwGetKey(m_window, GLFW_KEY_UP) == GLFW_PRESS)
         camera->processMouseMovement(0.0f, lookSpeed);
      if (glfwGetKey(m_window, GLFW_KEY_DOWN) == GLFW_PRESS)
         camera->processMouseMovement(0.0f, -lookSpeed);
   }

   void Application::sortSplats(const glm::mat4& viewModel)
   {
      const glm::vec4 zRow(viewModel[0][2], viewModel[1][2], viewModel[2][2], viewModel[3][2]);
      
      depths.resize(gaussians.size());

      for (std::size_t i = 0; i < gaussians.size(); ++i)
      {
         const glm::vec3& c = gaussians[i].centroid;
         depths[i].depth = zRow.x * c.x + zRow.y * c.y + zRow.z * c.z + zRow.w;
         depths[i].index = static_cast<std::uint32_t>(i);
      }

      // Ascending: the most negative z is furthest from the camera
      std::sort(depths.begin(), depths.end(),
         [](const DepthIndex& a, const DepthIndex& b) { return a.depth < b.depth; });
      sorted.resize(gaussians.size());
     
      for (std::size_t i = 0; i < depths.size(); ++i)
      {
         sorted[i] = gaussians[depths[i].index];
      }

      const GLsizeiptr bytes = static_cast<GLsizeiptr>(sorted.size() * sizeof(GPUGaussians));

      GLCall(glBindBuffer(GL_ARRAY_BUFFER, gaussianVBO));
      GLCall(glBufferData(GL_ARRAY_BUFFER, bytes, nullptr, GL_DYNAMIC_DRAW));
      GLCall(glBufferSubData(GL_ARRAY_BUFFER, 0, bytes, sorted.data()));
      GLCall(glBindBuffer(GL_ARRAY_BUFFER, 0));
   }

   void Application::onMouseButton(int button, int action)
   {
      if (button != GLFW_MOUSE_BUTTON_LEFT)
         return;

      dragging = (action == GLFW_PRESS);
      firstMouse = true; // otherwise the scene snaps on the first frame of each new drag
   }

   void Application::onCursorPosition(double x, double y)
   {
      if (!dragging)
         return;

      if (firstMouse)
      {
         lastMouseX = x;
         lastMouseY = y;
         firstMouse = false;
         return;
      }

      const float dx = static_cast<float>(x - lastMouseX);
      const float dy = static_cast<float>(y - lastMouseY);
      lastMouseX = x;
      lastMouseY = y;

      orbit.drag(dx, dy, *camera);
   }

   void Application::onScroll(double yOffset)
   {
      camera->processScrollView(static_cast<float>(yOffset));
   }

} // namespace gs
