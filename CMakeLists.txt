cmake_minimum_required(VERSION 3.10)
project(DDSDemo)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find Fast DDS
find_package(fastrtps REQUIRED)
find_package(fastcdr REQUIRED)

# Find fastddsgen (IDL compiler)
find_program(FASTDDSGEN fastddsgen)
if(NOT FASTDDSGEN)
    message(FATAL_ERROR "fastddsgen not found. Please install Fast DDS development tools.")
endif()

# Set IDL output directories
set(IDL_OUTPUT_DIR "${CMAKE_BINARY_DIR}/generated")
set(CPP_GEN_DIR "${IDL_OUTPUT_DIR}/cpp")
set(PYTHON_GEN_DIR "${IDL_OUTPUT_DIR}/python")

# Create output directories
file(MAKE_DIRECTORY ${CPP_GEN_DIR})
file(MAKE_DIRECTORY ${PYTHON_GEN_DIR})

# IDL files
set(IDL_FILES
    ${CMAKE_SOURCE_DIR}/idl/HelloWorld.idl
    ${CMAKE_SOURCE_DIR}/idl/CalculatorService.idl
    ${CMAKE_SOURCE_DIR}/idl/RobotAction.idl
)

# Generate C++ code from IDL files
foreach(IDL_FILE ${IDL_FILES})
    get_filename_component(IDL_NAME ${IDL_FILE} NAME_WE)
    
    add_custom_command(
        OUTPUT
            ${CPP_GEN_DIR}/${IDL_NAME}.h
            ${CPP_GEN_DIR}/${IDL_NAME}.cxx
        COMMAND ${FASTDDSGEN} -d ${CPP_GEN_DIR} -replace ${IDL_FILE}
        DEPENDS ${IDL_FILE}
        COMMENT "Generating C++ code from ${IDL_FILE}"
    )
    
    list(APPEND GENERATED_CPP_FILES
        ${CPP_GEN_DIR}/${IDL_NAME}.h
        ${CPP_GEN_DIR}/${IDL_NAME}.cxx
    )
endforeach()

# Generate Python code from IDL files
foreach(IDL_FILE ${IDL_FILES})
    get_filename_component(IDL_NAME ${IDL_FILE} NAME_WE)
    
    add_custom_command(
        OUTPUT ${PYTHON_GEN_DIR}/${IDL_NAME}.py
        COMMAND ${FASTDDSGEN} -d ${PYTHON_GEN_DIR} -replace -typeros2 ${IDL_FILE}
        DEPENDS ${IDL_FILE}
        COMMENT "Generating Python code from ${IDL_FILE}"
    )
    
    list(APPEND GENERATED_PYTHON_FILES ${PYTHON_GEN_DIR}/${IDL_NAME}.py)
endforeach()

# Create a custom target for IDL generation
add_custom_target(generate_idl ALL
    DEPENDS ${GENERATED_CPP_FILES} ${GENERATED_PYTHON_FILES}
)

# Include generated C++ headers
include_directories(${CPP_GEN_DIR})

# Topic Publisher executable
add_executable(topic_publisher
    cpp/publisher/TopicPublisher.cpp
    ${GENERATED_CPP_FILES}
)
target_link_libraries(topic_publisher
    fastrtps
    fastcdr
)
add_dependencies(topic_publisher generate_idl)

# Service Server executable
add_executable(service_server
    cpp/publisher/ServiceServer.cpp
    ${GENERATED_CPP_FILES}
)
target_link_libraries(service_server
    fastrtps
    fastcdr
)
add_dependencies(service_server generate_idl)

# Action Server executable
add_executable(action_server
    cpp/publisher/ActionServer.cpp
    ${GENERATED_CPP_FILES}
)
target_link_libraries(action_server
    fastrtps
    fastcdr
)
add_dependencies(action_server generate_idl)

# Copy generated Python files to python directory for easy access
add_custom_command(TARGET generate_idl POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${PYTHON_GEN_DIR}
        ${CMAKE_SOURCE_DIR}/python/generated
    COMMENT "Copying generated Python files to python/generated"
)

# Print Python path information
message(STATUS "Generated Python files will be in: ${CMAKE_SOURCE_DIR}/python/generated")
message(STATUS "Make sure to add this directory to PYTHONPATH when running Python scripts")
