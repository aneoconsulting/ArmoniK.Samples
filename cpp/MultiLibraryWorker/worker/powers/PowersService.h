#pragma once

#include <armonik/sdk/worker/ServiceBase.h>
#include <cmath>
#include <map>
#include <stdexcept>
#include <string>

// Second library of the image: square and square root of one number
class PowersService : public ArmoniK::Sdk::Worker::ServiceBase {
public:
  std::string call(void *, const std::string &name, const std::map<std::string, std::string> &inputs) override {
    const double x = std::stod(inputs.at("x"));

    if (name == "square") {
      return std::to_string(x * x);
    }
    if (name == "sqrt") {
      if (x < 0) {
        throw std::domain_error("sqrt of a negative number: " + inputs.at("x"));
      }
      return std::to_string(std::sqrt(x));
    }
    throw std::invalid_argument("Unknown method in the powers library: " + name);
  }

  void *enter_session(const char *session_id) override { return new std::string(session_id); }
  void leave_session(void *session_ctx) override { delete static_cast<std::string *>(session_ctx); }
};
