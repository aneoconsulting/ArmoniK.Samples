#pragma once

#include <armonik/sdk/worker/ServiceBase.h>
#include <map>
#include <stdexcept>
#include <string>

// First library of the image: addition and multiplication of two numbers
class ArithmeticService : public ArmoniK::Sdk::Worker::ServiceBase {
public:
  std::string call(void *, const std::string &name, const std::map<std::string, std::string> &inputs) override {
    const double num1 = std::stod(inputs.at("num1"));
    const double num2 = std::stod(inputs.at("num2"));

    if (name == "add") {
      return std::to_string(num1 + num2);
    }
    if (name == "multiply") {
      return std::to_string(num1 * num2);
    }
    throw std::invalid_argument("Unknown method in the arithmetic library: " + name);
  }

  void *enter_session(const char *session_id) override { return new std::string(session_id); }
  void leave_session(void *session_ctx) override { delete static_cast<std::string *>(session_ctx); }
};
