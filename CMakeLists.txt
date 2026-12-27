project(codal-stm32-STEAM32_WB55RG)

include("${CODAL_UTILS_LOCATION}")

# find sources and headers
RECURSIVE_FIND_DIR(TOP_LEVEL_INCLUDE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/inc" "*.h")

RECURSIVE_FIND_DIR(MODEL_INCLUDE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/model" "*.h")
RECURSIVE_FIND_FILE(MODEL_SOURCE_FILES "${CMAKE_CURRENT_SOURCE_DIR}/model" "*.c")
RECURSIVE_FIND_FILE(MODEL_SOURCE_FILES0 "${CMAKE_CURRENT_SOURCE_DIR}/model" "*.cpp")

# samples/main.cpp is not part of this library: it is the default application,
# which the codal build copies to its source folder when there is none.

string(TOLOWER "${CODAL_TARGET_PROCESSOR}" TARGET_PROCESSOR)

# add them
include_directories(${INCLUDE_DIRS} ${TOP_LEVEL_INCLUDE_DIRS} ${MODEL_INCLUDE_DIRS})

# create our target
add_library(codal-stm32-STEAM32_WB55RG ${MODEL_SOURCE_FILES} ${MODEL_SOURCE_FILES0})

target_link_libraries(
    codal-stm32-STEAM32_WB55RG
    codal-core
    codal-stm32
)

# expose it to parent cmake.
target_include_directories(codal-stm32-STEAM32_WB55RG PUBLIC ${TOP_LEVEL_INCLUDE_DIRS} ${MODEL_INCLUDE_DIRS})
