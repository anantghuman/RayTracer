#pragma once

#include "../scene/Scene.h"

#include <memory>
#include <stdexcept>
#include <string>

namespace rt {

class ParserException : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

class JsonParser {
public:
    static std::unique_ptr<Scene> parseFile(const std::string& path);
    static std::unique_ptr<Scene> parseString(const std::string& contents,
                                              const std::string& sceneDir);
};

}
