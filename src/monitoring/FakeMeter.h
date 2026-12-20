#pragma once

#include <optional>
#include <string>
#include <utility>

#include "IMeter.h"

// A meter whose value you set by hand. Used by the tests and the demo.
class FakeMeter : public IMeter {
public:
    explicit FakeMeter(std::string name) : name_(std::move(name)) {}
    std::string name() const override { return name_; }
    std::optional<double> read() override { return value; }

    std::optional<double> value;   // set it from outside; std::nullopt = a broken meter

private:
    std::string name_;
};
