file(GLOB SOURCES CONFIGURE_DEPENDS "*.cpp")

add_library(translator_core STATIC ${SOURCES})
target_include_directories(translator_core PUBLIC ${PROJECT_SOURCE_DIR}/include)
target_compile_features(translator_core PUBLIC cxx_std_20)

target_link_libraries(translator_core PUBLIC my_libcpp)