#pragma once

#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include <algorithm>
#include <cassert>
#include <cmath>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <stdexcept>
#include <fstream>
#include <sstream>
#include <map>
#include <unordered_map>
#include <vector>
#include <string>
#include <format>
#include <utility>

enum class LogLevel
{
   Info,
   Warning,
   Error
};
class Logger
{
public:
    template<typename... Args>
    static void Log( LogLevel level,const char* file,int line, std::format_string<Args...> format,Args&&... args)
    {
        std::string message =  std::format(format, std::forward<Args>(args)...);

        std::ostream& out = (level == LogLevel::Info)  ? std::cout : std::cerr;
        out  << "[" << LevelToString(level) << "] " << file << ":" << line  << " - " << message << '\n';
    }

private:
    static const char* LevelToString(LogLevel level)
    {
        switch (level)
        {
            case LogLevel::Info:
                return "INFO";

            case LogLevel::Warning:
                return "WARNING";

            case LogLevel::Error:
                return "ERROR";
        }

        return "UNKNOWN";
    }
};
#define LOG(level, ...) \
 Logger::Log(level, __FILE__, __LINE__, __VA_ARGS__)

#define LOG_INFO(...) \
    LOG(LogLevel::Info, __VA_ARGS__)

#define LOG_WARNING(...) \
    LOG(LogLevel::Warning, __VA_ARGS__)

#define LOG_ERROR(...) \
    LOG(LogLevel::Error, __VA_ARGS__)


#define ASSERT(x) if(!(x)) __debugbreak();
#define GLCall(x) GLClrError();\
x;\
ASSERT(GLLogCall(#x, __FILE__, __LINE__))

static inline void GLClrError()
{
   while (glGetError() != GL_NO_ERROR);
}

static inline bool GLLogCall(const char* function, const char* file, int line)
{
   while (GLenum error = glGetError())
   {
      LOG_ERROR("OpenGL ({}): {} {}:{} ", error, function, file, line);
      return false;
   }
   return true;
}



