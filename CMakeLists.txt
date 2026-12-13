cmake_minimum_required(VERSION 3.24)
project(Escutenus LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(CTest)
if(BUILD_TESTING)
    add_test(NAME base.manifesto
        COMMAND "${CMAKE_COMMAND}" -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/manifesto.cmake")
endif()

list(PREPEND CMAKE_PREFIX_PATH "${PROJECT_SOURCE_DIR}/.tools/qt/usr")
find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets Multimedia Network Svg Test)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
if(MSVC)
    add_compile_options(/utf-8 /permissive-)
endif()
set(SDK "${PROJECT_SOURCE_DIR}/.tools/sdk" CACHE PATH "Fonte do NeMo-Speech.cpp")
set(NEMO "${PROJECT_SOURCE_DIR}/build/nemo" CACHE PATH "Bibliotecas do motor")
if(NOT EXISTS "${SDK}/VERSION")
    message(FATAL_ERROR "Execute python3 scripts/preparar.py")
endif()
file(READ "${SDK}/VERSION" version)
if(NOT version MATCHES "VERSION: 0[.]3[.]1")
    message(FATAL_ERROR "Versão incorreta do motor")
endif()
file(READ config/motor.lock.json manifest)
configure_file(cmake/manifesto.h.in manifesto.h @ONLY)
set(asr "${SDK}/src/asr")
find_library(ASR_LIB nemo_speech_asr PATHS "${NEMO}/bin" "${NEMO}/src/asr" NO_DEFAULT_PATH REQUIRED)
add_library(nativo src/motor/nemo/adaptador.cpp)
target_include_directories(nativo PUBLIC src PRIVATE "${CMAKE_CURRENT_BINARY_DIR}" "${asr}"
    "${asr}/features" "${asr}/encoder" "${asr}/decoders" "${asr}/vad" "${asr}/diar"
    "${asr}/postproc" "${asr}/pnc" "${SDK}/src/common" "${SDK}/src/runtime/ggml"
    "${NEMO}/_deps/llama.cpp/ggml/include")
target_link_libraries(nativo PUBLIC Qt6::Core PRIVATE "${ASR_LIB}")
add_executable(escutenus-motor src/motor/processo.cpp)
target_link_libraries(escutenus-motor PRIVATE nativo)
if(WIN32)
    target_link_libraries(escutenus-motor PRIVATE psapi)
endif()

option(ESC_INFERENCIA "Executar a prova A com FFmpeg/Flite e os pesos oficiais" OFF)
if(BUILD_TESTING AND ESC_INFERENCIA)
    find_package(Python3 3.11 REQUIRED COMPONENTS Interpreter)
    string(TIMESTAMP execucao "%Y%m%d-%H%M%S")
    set(dados "${PROJECT_SOURCE_DIR}/data/testes/ctest-${execucao}")
    add_test(NAME audio.sintese COMMAND Python3::Interpreter
        "${PROJECT_SOURCE_DIR}/tests/integracao/gerar.py" "${dados}/fontes")
    add_test(NAME motor.compartilhado COMMAND Python3::Interpreter
        "${PROJECT_SOURCE_DIR}/tests/integracao/cenario_a.py"
        $<TARGET_FILE:escutenus-motor> "${dados}/fontes" "${dados}/a")
    set_tests_properties(audio.sintese PROPERTIES FIXTURES_SETUP sintetico)
    set_tests_properties(motor.compartilhado PROPERTIES FIXTURES_REQUIRED sintetico
        WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}" TIMEOUT 900 LABELS inferencia)
endif()

add_library(estacao src/app/estacao.cpp src/audio/audio.cpp src/audio/captura.cpp
    src/legendas/cea.cpp src/saida/evertz.cpp)
target_include_directories(estacao PUBLIC src "${CMAKE_CURRENT_BINARY_DIR}")
target_link_libraries(estacao PUBLIC Qt6::Core Qt6::Network Qt6::Multimedia)

if(BUILD_TESTING)
    add_executable(regras tests/unitarios/regras.cpp)
    target_link_libraries(regras PRIVATE estacao Qt6::Test)
    add_test(NAME estacao.regras COMMAND regras)
endif()

add_library(interface_esc src/ui/componentes.cpp src/ui/painel.cpp)
target_link_libraries(interface_esc PUBLIC estacao Qt6::Widgets Qt6::Svg)
file(STRINGS "${NEMO}/CMakeCache.txt" gpu REGEX "^GGML_(CUDA|VULKAN):BOOL=ON")
if(gpu)
    target_compile_definitions(interface_esc PRIVATE ESC_GPU=1)
endif()
target_sources(interface_esc PRIVATE src/ui/janela.cpp)
add_executable(Escutenus WIN32 src/app/main.cpp assets/recursos.qrc)
target_link_libraries(Escutenus PRIVATE interface_esc)
add_dependencies(Escutenus escutenus-motor)
if(EXISTS "${PROJECT_SOURCE_DIR}/.tools/qt/usr/lib/x86_64-linux-gnu/qt6/plugins")
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/qt.conf"
        "[Paths]\nPlugins=${PROJECT_SOURCE_DIR}/.tools/qt/usr/lib/x86_64-linux-gnu/qt6/plugins\n")
endif()
if(BUILD_TESTING)
    add_executable(teste_janela tests/integracao/janela.cpp assets/recursos.qrc)
    target_link_libraries(teste_janela PRIVATE interface_esc Qt6::Test)
    if(ESC_INFERENCIA)
        add_test(NAME janela.operacao COMMAND teste_janela)
        set_tests_properties(janela.operacao PROPERTIES FIXTURES_REQUIRED sintetico TIMEOUT 180
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen;ESC_MODELOS=${PROJECT_SOURCE_DIR}/models;ESC_FONTES=${dados}/fontes;ESC_RESULTADO=${dados}")
    endif()
endif()
