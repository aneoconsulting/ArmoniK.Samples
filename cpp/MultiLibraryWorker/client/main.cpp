#include "ResultHandler.h"
#include <armonik/common/logger/formatter.h>
#include <armonik/common/logger/logger.h>
#include <armonik/common/logger/writer.h>
#include <armonik/sdk/client/SessionService.h>
#include <armonik/sdk/common/BlobDefinition.h>
#include <armonik/sdk/common/Configuration.h>
#include <armonik/sdk/common/DynamicLibrary.h>
#include <armonik/sdk/common/Properties.h>
#include <armonik/sdk/common/TaskDefinition.h>
#include <armonik/sdk/common/TaskOptions.h>

namespace {
// Task options that make the DynamicWorker load `library_path` and call `symbol` in it.
// The path is the library's path inside the worker image: there is no library blob to upload.
ArmoniK::Sdk::Common::TaskOptions LibraryCall(const ArmoniK::Sdk::Common::TaskOptions &base,
                                              const std::string &library_path, const std::string &symbol) {
  ArmoniK::Sdk::Common::DynamicLibrary lib;
  lib.library_path = library_path;
  lib.symbol = symbol;
  auto options = base;
  options.SetDynamicLibrary(lib); // writes LibraryPath, Symbol and ConventionVersion
  return options;
}
} // namespace

int main() {
  armonik::api::common::logger::Logger logger{armonik::api::common::logger::writer_console(),
                                              armonik::api::common::logger::formatter_plain(true)};

  logger.info("Starting multi-library worker ArmoniK Client...");

  ArmoniK::Sdk::Common::Configuration config;
  config.add_json_configuration("./appsettings.json").add_env_configuration();

  const std::string arithmetic = config.get("ArithmeticLibraryPath");
  const std::string powers = config.get("PowersLibraryPath");

  // Every task goes to the same partition, so to the same worker image.
  ArmoniK::Sdk::Common::TaskOptions base("", "", "", "", config.get("PartitionId"));
  base.max_retries = 1;

  const auto opts_square = LibraryCall(base, powers, "square");
  const auto opts_add = LibraryCall(base, arithmetic, "add");
  const auto opts_sqrt = LibraryCall(base, powers, "sqrt");

  ArmoniK::Sdk::Common::Properties properties{config, base};
  ArmoniK::Sdk::Client::SessionService service(properties, logger);
  logger.info("Session ID: " + service.getSession());

  auto handler = std::make_shared<ResultHandler>(logger);

  using ArmoniK::Sdk::Common::BlobDefinition;
  using ArmoniK::Sdk::Common::TaskDefinition;

  // Compute sqrt(3^2 + 4^2) = 5, alternating between the two libraries.

  // Step 1, powers library: 3^2 and 4^2
  auto square_tasks =
      service.Submit({TaskDefinition({{"x", BlobDefinition::FromData("3")}}),
                      TaskDefinition({{"x", BlobDefinition::FromData("4")}})},
                     handler, opts_square);
  logger.info("Square tasks submitted: " + square_tasks[0] + ", " + square_tasks[1]);
  service.WaitResults();

  // Step 2, arithmetic library: the sum of the two squares, given by their result blob IDs
  auto add_tasks = service.Submit(
      {TaskDefinition({{"num1", BlobDefinition::FromBlobId(handler->GetResultId(square_tasks[0]))},
                       {"num2", BlobDefinition::FromBlobId(handler->GetResultId(square_tasks[1]))}})},
      handler, opts_add);
  logger.info("Add task submitted: " + add_tasks[0]);
  service.WaitResults();

  // Step 3, powers library again: the square root of the sum
  auto sqrt_tasks = service.Submit(
      {TaskDefinition({{"x", BlobDefinition::FromBlobId(handler->GetResultId(add_tasks[0]))}})}, handler,
      opts_sqrt);
  logger.info("Sqrt task submitted: " + sqrt_tasks[0]);
  service.WaitResults();

  logger.info("Task processing complete.");
  service.CloseSession();
  return 0;
}
