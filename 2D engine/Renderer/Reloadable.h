#pragma once
#include <string>
#include <vector>

class Reloadable {
   public:
    virtual ~Reloadable() = default;
    virtual bool Reload() = 0;
    virtual std::vector<std::string> GetPath() const = 0;
};
