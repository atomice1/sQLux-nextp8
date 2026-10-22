cmake_minimum_required(VERSION 3.10)

option(SUPPORT_SHADERS "Set to true to enable shader support" OFF)
option(GPL2_CODE "Set to enable GPL2 code inclusion" OFF)
option(LTO "Use LTO in compile" OFF)
option(PROFILER "Set to enable built-in profiler support" OFF)

project(sqlux C CXX)

message(STATUS "Using toolchain file: ${CMAKE_TOOLCHAIN_FILE}.")

if (NOT DEFINED NEXTP8_BSP)
message(FATAL_ERROR "Set NEXTP8_BSP to the path to the nextp8 BSP")
endif()

set(CMAKE_C_FLAGS
  "${CMAKE_C_FLAGS} -DLINUX -DUSE_IOSZ -DDO_GRAB \
	-DNEWSERIAL -DSH_MEM -DXSCREEN \
    -DEVM_SCR -D_GNU_SOURCE -DMOUSE -DQVFS -Wno-incompatible-pointer-types")

set(CMAKE_C_FLAGS
  "${CMAKE_C_FLAGS} -DNEXTP8 -I${NEXTP8_BSP}/include")

# Add profiler support if enabled
if(PROFILER)
  set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -DPROFILER")
  set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -DPROFILER")
  message(STATUS "Profiler support enabled")
endif()

#set(CMAKE_C_FLAGS
#  "${CMAKE_C_FLAGS} -DDEBUG -DTRACE")
set(CMAKE_C_FLAGS
  "${CMAKE_C_FLAGS} -g")

if(${CMAKE_SYSTEM_NAME} MATCHES "Darwin")
  set(CMAKE_C_FLAGS
    "${CMAKE_C_FLAGS} -Wno-implicit-function-declaration -DIPDEV -DSERIAL -DUX_WAIT -DNEWPTY"
  )
endif()

if(${CMAKE_SYSTEM_NAME} MATCHES "Linux")
  set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -DIPDEV -DSERIAL -DUX_WAIT -DNEWPTY")
endif()

if(${CMAKE_SYSTEM_NAME} MATCHES "Windows")
  set(CMAKE_C_FLAGS
    "${CMAKE_C_FLAGS} -DIPDEV -DNO_LOCK -DNO_FORK -D_POSIX -mwindows")
endif()

if(${CMAKE_BUILD_TYPE} MATCHES "Debug")
  if(${CMAKE_SYSTEM_NAME} MATCHES "Windows")
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Og -gstabs")
  else()
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Og -ggdb -fsanitize=address")
    set(CMAKE_EXE_LINKER_FLAGS
      "${CMAKE_EXE_LINKER_FLAGS} -Ogdb -ggdb -fsanitize=address")
  endif()
elseif(${CMAKE_SYSTEM_NAME} MATCHES "Emscripten")
  set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -O2")
else()
  set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Ofast")
endif()

set(CMAKE_CXX_FLAGS ${CMAKE_C_FLAGS})

find_package(Git)

find_package(verilator HINTS $ENV{VERILATOR_ROOT} /usr/share/verilator /usr)
if (NOT verilator_FOUND)
  message(FATAL_ERROR "Verilator not found. Install verilator or set VERILATOR_ROOT.")
endif()

add_custom_target(
  SubmarineGitVersion
  COMMAND
  ${CMAKE_COMMAND} -D GIT_EXECUTABLE=${GIT_EXECUTABLE} -D
  INPUT_FILE=${CMAKE_CURRENT_SOURCE_DIR}/version.c.in -D
  OUTPUT_FILE=${CMAKE_CURRENT_BINARY_DIR}/version.c -D
  CHANGELOG_FILE=${CMAKE_CURRENT_SOURCE_DIR}/CHANGELOG.md -P
  ${CMAKE_CURRENT_SOURCE_DIR}/generate_version.cmake)

if(${CMAKE_SYSTEM_NAME} MATCHES "Emscripten")
  set(USE_FLAGS "-pthread -s USE_SDL=2 -s USE_PTHREADS=1")
  set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -O2 ${USE_FLAGS}")
  set(CMAKE_EXE_LINKER_FLAGS
    "${CMAKE_EXE_LINKER_FLAGS} ${USE_FLAGS} -s MAXIMUM_MEMORY=1GB -s ALLOW_MEMORY_GROWTH=1 -s PTHREAD_POOL_SIZE=2 -lidbfs.js --preload-file ${CMAKE_SOURCE_DIR}/sqlux_wasm.ini@./sqlux.ini --preload-file ${CMAKE_SOURCE_DIR}/roms/MIN198.rom@./roms/MIN198.rom --preload-file ${CMAKE_SOURCE_DIR}/roms/TK232.rom@./roms/TK232.rom --preload-file default_win1.win"
  )
  execute_process(COMMAND qltools ${CMAKE_CURRENT_BINARY_DIR}/default_win1.win
    -fdd)
  file(GLOB mdv1_files "${CMAKE_SOURCE_DIR}/mdv1/*")
  execute_process(COMMAND qltools ${CMAKE_CURRENT_BINARY_DIR}/default_win1.win
    -w ${mdv1_files})
  configure_file(sqlux_wrapper_sample.html index.html COPYONLY)
else()
  find_package(SDL2 REQUIRED)
endif()

if(SUPPORT_SHADERS)
  if(${CMAKE_SYSTEM_NAME} MATCHES "Windows")
    set(SDL2_GPU_INCLUDE_DIRS
      "${CMAKE_CURRENT_BINARY_DIR}/SDL_gpu-MINGW/include")
    set(SDL2_GPU_LIB_DIRS "-L${CMAKE_CURRENT_BINARY_DIR}/SDL_gpu-MINGW/lib")
    set(SDL2_GPU_LIBRARIES "-lSDL2_gpu_s -lopengl32")
  elseif(${CMAKE_SYSTEM_NAME} MATCHES "Darwin")
    set(SDL2_GPU_INCLUDE_DIRS "${CMAKE_CURRENT_BINARY_DIR}/SDL_gpu/include")
    set(SDL2_GPU_LIB_DIRS "-L${CMAKE_CURRENT_BINARY_DIR}/SDL_gpu/lib")
    set(SDL2_GPU_LIBRARIES "-lSDL2_gpu -framework OpenGL")
  else()
    set(SDL2_GPU_INCLUDE_DIRS "${CMAKE_CURRENT_BINARY_DIR}/SDL_gpu/include")
    set(SDL2_GPU_LIB_DIRS "-L${CMAKE_CURRENT_BINARY_DIR}/SDL_gpu/lib")
    set(SDL2_GPU_LIBRARIES "-lSDL2_gpu -lGL -lm")
  endif()
else()
  set(SDL2_GPU_LIBRARIES "-lm")
  set(SDL2_GPU_INCLUDE_DIRS "")
  set(SDL2_GPU_LIB_DIRS "")
endif()

include_directories(
  ${CMAKE_CURRENT_LIST_DIR}
  include/
  sds/
  args/src/
  inih/
  GPL2/
  ${SDL2_INCLUDE_DIRS}
  ${SDL2_GPU_INCLUDE_DIRS})

# Profiler source files
set(PROFILER_SOURCES "")
if(PROFILER)
  set(PROFILER_SOURCES
    profiler/profiler_data.cpp
    profiler/profiler_grouped.cpp
    profiler/profiler_invariants.cpp
    profiler/profiler_callgrind.cpp
    profiler/profiler_cost_model.cpp
    profiler/profiler_consumer.cpp
    profiler/profiler_thread.cpp
    profiler/profiler_client.cpp
    profiler/profiler_api.cpp)
  # Set the executable name to sqlux-profiler when profiler is enabled
  set(SQLUX_EXECUTABLE_NAME sqlux-profiler)
else()
  set(SQLUX_EXECUTABLE_NAME sqlux)
endif()

# Link directories for custom-built libraries (SDL2, OpenSSL) on Windows
if(${CMAKE_SYSTEM_NAME} MATCHES "Windows")
  link_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/sdl2-mingw-build/build/lib
    ${CMAKE_CURRENT_SOURCE_DIR}/sdl2-mingw-build/build/lib64
    ${CMAKE_CURRENT_BINARY_DIR}/SDL_gpu-MINGW/lib
  )
endif()

add_executable(
  ${SQLUX_EXECUTABLE_NAME}
  Init.c
  QDisk.c
  QL_basext.c
  QL_boot.c
  QL_cconv.c
  QL_config.c
  QL_driver.c
  QL_files.c
  QL_hardware.c
  QL_poll.c
  QL_screen.c
  QL_serial.c
  QL_sound.c
  QLip.c
  QLserio.c
  QLtraps.c
  QVFS.c
  src/SDL2screen.c
  src/GPUshaders.c
  Xscreen.c
  dummies.c
  esp8266_model.c
  esp8266_at_commands.c
  general.c
  funcval_testbench.c
  i2c_rtc.c
  iexl_general.c
  instructions_ao.c
  instructions_pz.c
  memaccess.c
  p8audio_verilated.cpp
  pty.c
  qmtrap.c
  sdspi.cpp
  sdspisim.cpp
  trace.c
  uart.cpp
  unixstuff.c
  util.c
  uxfile.c
  xc68.c
  xcodes.c
  xqlmouse.c
  sqlux_bdi.c
  mmodes.c
  ${CMAKE_CURRENT_BINARY_DIR}/version.c
  src/emulator_init.c
  src/sqlux_windows.c
  src/sqlux_hexdump.c
  src/SDL2main.c
  src/emulator_options.c
  sds/sds.c
  args/src/args.c
  inih/ini.c
  ${PROFILER_SOURCES})
set_source_files_properties(${CMAKE_CURRENT_BINARY_DIR}/version.c
  PROPERTIES GENERATED TRUE)
set_source_files_properties(p8audio_verilated.cpp
    PROPERTIES COMPILE_FLAGS "-DSDL -DENABLE_AUDIO -DSDL_OpenAudio=SDL_OpenAudio_shim")
set_source_files_properties(QL_sound.c
    PROPERTIES COMPILE_FLAGS "-DSDL_OpenAudioDevice=SDL_OpenAudioDevice_shim")

# Add dependencies on generated files and custom targets
add_dependencies(${SQLUX_EXECUTABLE_NAME} SubmarineGitVersion)

# Add keyboard verilated to source files
target_sources(${SQLUX_EXECUTABLE_NAME} PRIVATE keyboard_verilated.cpp)

# Verilate the p8audio SV sources into C++ and link into the executable.
# Use REALPATH to normalize away '..' so Verilator doesn't get confused when
# combining the -y search dir with the absolute source file path.
if(NOT DEFINED NEXTP8_CORE)
  get_filename_component(NEXTP8_CORE
      ${CMAKE_CURRENT_SOURCE_DIR}/../nextp8-core REALPATH)
endif()
get_filename_component(P8AUDIO_SV_DIR ${NEXTP8_CORE}/nextp8.srcs/sources_1 REALPATH)
verilate(${SQLUX_EXECUTABLE_NAME}
    PREFIX Vp8audio
    TOP_MODULE p8audio
    SOURCES ${P8AUDIO_SV_DIR}/p8audio.sv ${P8AUDIO_SV_DIR}/fp_ops.sv
    INCLUDE_DIRS ${P8AUDIO_SV_DIR}
    VERILATOR_ARGS --sv --no-timing -Wno-WIDTH -Wno-IMPLICITSTATIC -Wno-CASEINCOMPLETE)

# Verilate the keyboard modules
# keyboard_top.sv is in sQLux-nextp8 and instantiates mkeyboard and kbd_event
get_filename_component(KEYBOARD_TOP_DIR ${CMAKE_CURRENT_SOURCE_DIR} REALPATH)
get_filename_component(KEYBOARD_SV_DIR ${NEXTP8_CORE}/nextp8.srcs/sources_1 REALPATH)

# Verilate keyboard_top.sv which includes mkeyboard and kbd_event internally
verilate(${SQLUX_EXECUTABLE_NAME}
    PREFIX Vkbd_top
    TOP_MODULE keyboard_top
    SOURCES ${KEYBOARD_TOP_DIR}/keyboard_top.sv
            ${KEYBOARD_SV_DIR}/mkeyboard.v
            ${KEYBOARD_SV_DIR}/kbd_event.sv
    INCLUDE_DIRS ${KEYBOARD_TOP_DIR} ${KEYBOARD_SV_DIR}
    VERILATOR_ARGS --cc --no-timing -Wno-WIDTH -Wno-CASEINCOMPLETE)

if(${CMAKE_SYSTEM_NAME} MATCHES "Windows")
  target_sources(${SQLUX_EXECUTABLE_NAME} PRIVATE sQLuxLogo.rc esp8266_platform_win.c)
endif()
if(${CMAKE_SYSTEM_NAME} MATCHES "Emscripten")
  target_sources(${SQLUX_EXECUTABLE_NAME} PRIVATE src/wasm_support.c)
endif()

if(GPL2_CODE)
  target_sources(${SQLUX_EXECUTABLE_NAME} PRIVATE GPL2/w5100.c GPL2/w5100_socket.c)
endif()

if(SUPPORT_SHADERS)
  message("Enabling shader support")
  target_compile_definitions(${SQLUX_EXECUTABLE_NAME} PUBLIC ENABLE_SHADERS)
  set(INSTALL_LIBRARY "FALSE")
  set(BUILD_DEMOS "FALSE")
  set(BUILD_SHARED "FALSE")
  set(BUILD_STATIC "TRUE")
  set(DISABLE_GLES_1 "TRUE")
  add_subdirectory(sdl-gpu)
  target_compile_options(SDL_gpu PRIVATE "-w")
  target_compile_options(SDL_gpu PRIVATE "-Wno-incompatible-pointer-types")
  add_dependencies(${SQLUX_EXECUTABLE_NAME} SDL_gpu)
endif()

if(SDL2_LIBRARIES)
  if(${CMAKE_SYSTEM_NAME} MATCHES "Windows")
    target_link_libraries(
      ${SQLUX_EXECUTABLE_NAME}
      PRIVATE
      -static
      -L/usr/local/${TOOLCHAIN_PREFIX}/lib
      ${SDL2_GPU_LIB_DIRS}
      -L.
      ${SDL2_GPU_LIBRARIES}
      -lSDL2main
      -lSDL2.dll
      -lssl
      -lcrypto
      -lncrypt
      -lmingw32
      -lcrypt32
      -lws2_32
      -lgdi32
      -ladvapi32
      -lwinmm
      -lsetupapi
      -limm32
      -lversion
      -lpthread
      -lwinpthread
      -static-libgcc
      -static-libstdc++
      -lssp
    )
  else()
    target_link_libraries(${SQLUX_EXECUTABLE_NAME} PRIVATE ${SDL2_GPU_LIB_DIRS} ${SDL2_LIBRARIES}
      ${SDL2_GPU_LIBRARIES})
  endif()
elseif(${CMAKE_SYSTEM_NAME} MATCHES "Emscripten")
  target_link_libraries(${SQLUX_EXECUTABLE_NAME} PRIVATE ${SDL2_LIBRARIES})
else()
  target_link_libraries(${SQLUX_EXECUTABLE_NAME} PRIVATE SDL2::SDL2 ${SDL2_GPU_LIBRARIES})
endif()

if(${CMAKE_SYSTEM_NAME} MATCHES "Windows")
  target_link_libraries(${SQLUX_EXECUTABLE_NAME} PRIVATE -lpthread)
endif()

# Link against socket libraries for ESP8266 model
if(${CMAKE_SYSTEM_NAME} MATCHES "Linux")
  target_link_libraries(${SQLUX_EXECUTABLE_NAME} PRIVATE -lm -lssl -lcrypto -lSDL2_image -ldl)
endif()

set_target_properties(${SQLUX_EXECUTABLE_NAME} PROPERTIES LINK_FLAGS_RELEASE -s)

if(LTO)
  set_property(TARGET ${SQLUX_EXECUTABLE_NAME} PROPERTY INTERPROCEDURAL_OPTIMIZATION TRUE)
endif()

# Ensure that a bare cmake will always exclude shaders
unset(SUPPORT_SHADERS CACHE)

install(TARGETS ${SQLUX_EXECUTABLE_NAME} DESTINATION ${CMAKE_INSTALL_PREFIX}/bin/)

# ESP8266 Test Tool
add_executable(esp8266_test
  esp8266_test.c
  esp8266_model.c
  esp8266_at_commands.c
  esp8266_platform_win.c)
if(${CMAKE_SYSTEM_NAME} MATCHES "Linux")
  target_link_libraries(esp8266_test -lssl -lcrypto)
elseif(${CMAKE_SYSTEM_NAME} MATCHES "Windows")
  target_link_libraries(esp8266_test -lssl -lcrypto -lncrypt -lcrypt32 -lws2_32 -lgdi32 -ladvapi32 -lwinmm -lpthread)
endif()
