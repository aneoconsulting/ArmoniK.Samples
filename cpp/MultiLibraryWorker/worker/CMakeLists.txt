cmake_minimum_required(VERSION 3.22)
project(ArmoniK.Samples.Cpp.MultiLibraryWorker)

set(CMAKE_CXX_STANDARD 17)

if(NOT TARGET ArmoniK.SDK.Worker)
    find_package(ArmoniK.SDK.Worker CONFIG REQUIRED)
endif()

# One shared library per service. Each one carries its own copy of the SDK worker part,
# which defines the armonik_* entry points the DynamicWorker looks up with dlsym.
function(add_worker_library NAME DIR)
    add_library(${NAME} SHARED ${DIR}/ServiceDispatch.cpp)
    target_link_libraries(${NAME}
        PRIVATE "-Wl,--whole-archive" ArmoniK.SDK.Worker "-Wl,--no-whole-archive")
    target_include_directories(${NAME} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/${DIR}")
    install(TARGETS ${NAME} LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR})
endfunction()

add_worker_library(ArmoniK.Samples.Cpp.MultiLibraryWorker.Arithmetic arithmetic)
add_worker_library(ArmoniK.Samples.Cpp.MultiLibraryWorker.Powers powers)
