find_package(OpenMP REQUIRED COMPONENTS CXX)

add_executable(lab_3)
target_sources(lab_3 PRIVATE src/main.cpp)
target_compile_features(lab_3 PRIVATE cxx_std_26)
target_link_libraries(lab_3 PRIVATE linked_list OpenMP::OpenMP_CXX)
target_compile_options(lab_3 PRIVATE $<$<CXX_COMPILER_ID:GNU,Clang>:-Wconversion>)
