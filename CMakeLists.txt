cmake_minimum_required(VERSION 3.28)
set(CMAKE_CXX_STANDARD 20)

project(Birb LANGUAGES CXX)

file(GLOB BIRB_SOURCES CONFIGURE_DEPENDS src/*.cpp)
file(GLOB BIRB_HEADERS CONFIGURE_DEPENDS src/*.hpp)

add_library(BirbLib)
target_sources(BirbLib
	PRIVATE
		${BIRB_SOURCES}
	PUBLIC
		FILE_SET HEADERS
		BASE_DIRS
			src
		FILES
			${BIRB_HEADERS}
)

target_compile_features(BirbLib PUBLIC cxx_std_20)

add_executable(BirbCLI)

target_sources(BirbCLI
	PRIVATE
		cli/main.cpp
)

target_link_libraries(BirbCLI
	PRIVATE
		BirbLib
)

target_compile_options(BirbLib PRIVATE -Wall -Wextra -Wpedantic)
target_compile_options(BirbCLI PRIVATE -Wall -Wextra -Wpedantic)