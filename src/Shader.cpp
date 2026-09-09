#include "Shader.h"
#include <string>

Shader ::Shader(const char* vertexSource, const char* fragmentSource)
{
   LoadShader(vertexSource, fragmentSource);
}

Shader::~Shader()
{
   GLCall(glDeleteProgram(rendererID));
}

void Shader::LoadShader(const char* vertexSource, const char* fragmentSource)
{

   // 1. retrieve the vertex/fragment source code from filePath
   std::string vertexCode;
   std::string fragmentCode;
   std::ifstream vShaderFile;
   std::ifstream fShaderFile;
   // ensure ifstream objects can throw exceptions:
   vShaderFile.exceptions(std::ifstream::failbit | std::ifstream::badbit);
   fShaderFile.exceptions(std::ifstream::failbit | std::ifstream::badbit);
   try
   {
      // open files
      vShaderFile.open(vertexSource);
      fShaderFile.open(fragmentSource);
      std::stringstream vShaderStream, fShaderStream;
      // read file's buffer contents into streams
      vShaderStream << vShaderFile.rdbuf();
      fShaderStream << fShaderFile.rdbuf();
      // close file handlers
      vShaderFile.close();
      fShaderFile.close();
      // convert stream into string
      vertexCode = vShaderStream.str();
      fragmentCode = fShaderStream.str();
   }
   catch (std::ifstream::failure& e)
   {
      LOG_ERROR("Failed to read shader file(s) '{}' and '{}': {}",
         vertexSource, fragmentSource, e.what());
      return;
   }

   const char* vShaderCode = vertexCode.c_str();
   const char* fShaderCode = fragmentCode.c_str();


   GLuint vertexShaderID, fragmentShaderID;

   //create and compiles the vertex shader
   vertexShaderID = glCreateShader(GL_VERTEX_SHADER);
   GLCall(glShaderSource(vertexShaderID, 1, &vShaderCode, NULL))
      GLCall(glCompileShader(vertexShaderID));
   if (!checkShaderSuccess(vertexShaderID, GL_COMPILE_STATUS))
      return;

   //create and compile the fragment shader
   fragmentShaderID = glCreateShader(GL_FRAGMENT_SHADER);
   GLCall(glShaderSource(fragmentShaderID, 1, &fShaderCode, NULL))
      GLCall(glCompileShader(fragmentShaderID));
   if (!checkShaderSuccess(fragmentShaderID, GL_COMPILE_STATUS))
      return;

   // Creates program
   rendererID = glCreateProgram();
   GLCall(glAttachShader(rendererID, vertexShaderID));
   GLCall(glAttachShader(rendererID, fragmentShaderID));
   GLCall(glLinkProgram(rendererID));

   if (!checkShaderSuccess(rendererID, GL_LINK_STATUS))
      return;

   GLCall(glDeleteShader(vertexShaderID));
   GLCall(glDeleteShader(fragmentShaderID));


}

void Shader::Bind()
{
   GLCall(glUseProgram(rendererID));
}

void Shader::Unbind()
{
   GLCall(glUseProgram(0));
}

GLint Shader::uniformLocation(const std::string& name) const
{
   const auto cached = uniformCache.find(name);
   if (cached != uniformCache.end())
      return cached->second;

   const GLint location = glGetUniformLocation(rendererID, name.c_str());
   if (location < 0)
      LOG_WARNING("Uniform '{}' not found (unused uniforms are stripped by the compiler)", name);

   uniformCache.emplace(name, location);
   return location;
}

void Shader::setBool(const std::string& name, bool value) const
{
   GLCall(glUniform1i(uniformLocation(name), static_cast<int>(value)));
}

void Shader::setInt(const std::string& name, int value) const
{
   GLCall(glUniform1i(uniformLocation(name), value));
}

void Shader::setFloat(const std::string& name, float value) const
{
   GLCall(glUniform1f(uniformLocation(name), value));
}

void Shader::setVec2(const std::string& name, const glm::vec2& value) const
{
   GLCall(glUniform2fv(uniformLocation(name), 1, glm::value_ptr(value)));
}

void Shader::setVec3(const std::string& name, const glm::vec3& value) const
{
   GLCall(glUniform3fv(uniformLocation(name), 1, glm::value_ptr(value)));
}

void Shader::setMat4(const std::string& name, const glm::mat4& value) const
{
   GLCall(glUniformMatrix4fv(uniformLocation(name), 1, GL_FALSE, glm::value_ptr(value)));
}

bool Shader::checkShaderSuccess(GLuint shaderId, GLenum status)
{
   GLint success;
   GLint length;

   const bool isCompile = status == GL_COMPILE_STATUS;

   if (isCompile)
   {
      GLCall(glGetShaderiv(shaderId, status, &success));
   }
   else
   {
      GLCall(glGetProgramiv(shaderId, status, &success));
   }

   if (success == GL_FALSE)
   {
      if (isCompile)
      {
         GLCall(glGetShaderiv(shaderId, GL_INFO_LOG_LENGTH, &length));

         std::vector<char> message(length);
         GLCall(glGetShaderInfoLog(shaderId, length, &length, message.data()));

         std::cerr << "Shader compilation failed:\n"
            << message.data() << std::endl;

         GLCall(glDeleteShader(shaderId));
      }
      else
      {
         GLCall(glGetProgramiv(shaderId, GL_INFO_LOG_LENGTH, &length));

         std::vector<char> message(length);
         GLCall(glGetProgramInfoLog(shaderId, length, &length, message.data()));

         std::cerr << "Shader linking failed:\n"
            << message.data() << std::endl;

         GLCall(glDeleteProgram(shaderId));
      }

      return false;
   }

   return true;
}


