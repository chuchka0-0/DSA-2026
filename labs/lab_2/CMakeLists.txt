project(lab_2 LANGUAGES CXX)

add_executable(${PROJECT_NAME})

target_sources(${PROJECT_NAME} PRIVATE src/main.cpp)

add_library(linked_list STATIC)
target_sources(linked_list PUBLIC FILE_SET CXX_MODULES FILES src/linked_list.cppm)
target_link_libraries(lab_2 PRIVATE linked_list)
