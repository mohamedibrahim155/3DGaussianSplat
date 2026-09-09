#pragma once
#include "OpenGLCommon.h"

class Shader
{
public:
   Shader(const char* vertexSource, const char* fragmentSource);
   ~Shader();

   void LoadShader(const char* vertexSource, const char* fragmentSource);

   void Bind();
   void Unbind();

   inline GLuint getRenderID() {return  rendererID; }
   inline bool isValid() const { return rendererID != 0; }

   void setBool(const std::string& name, bool value) const;
   void setInt(const std::string& name,  int value) const;
   void setFloat(const std::string& name, float value) const;
   void setVec2(const std::string& name, const glm::vec2& value) const;
   void setVec3(const std::string& name, const glm::vec3& value) const;
   void setMat4(const std::string& name, const glm::mat4& value) const;
private:

   bool checkShaderSuccess(GLuint id, GLenum status);

   GLint uniformLocation(const std::string& name) const;

   GLuint rendererID = 0;

   mutable std::unordered_map<std::string, GLint> uniformCache;
};