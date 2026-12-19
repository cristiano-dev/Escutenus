find_package(Qt6 6.10 REQUIRED COMPONENTS Test)
add_test(NAME base.manifesto COMMAND "${CMAKE_COMMAND}" -P "${PROJECT_SOURCE_DIR}/tests/manifesto.cmake")
add_executable(regras tests/unitarios/regras.cpp)
target_link_libraries(regras PRIVATE estacao Qt6::Test)
add_test(NAME estacao.regras COMMAND regras)

add_executable(teste_sdi tests/unitarios/sdi.cpp)
target_link_libraries(teste_sdi PRIVATE estacao Qt6::Test)
add_test(NAME audio.sdi COMMAND teste_sdi)

# Ensaio manual, nunca abre a placa durante o CTest.
if(ESC_DECKLINK_TLB OR ESC_DECKLINK_INCLUDE)
    add_executable(medir_sdi EXCLUDE_FROM_ALL tests/integracao/medir_sdi.cpp)
    target_link_libraries(medir_sdi PRIVATE estacao)
endif()

set(ESC_MONITOR_CC "" CACHE PATH "Raiz do simulador Monitor CC com npm ci concluído")
if(ESC_MONITOR_CC)
    find_program(NODE_EXECUTABLE node REQUIRED)
    add_executable(teste_monitor_cc tests/integracao/monitor_cc.cpp)
    target_link_libraries(teste_monitor_cc PRIVATE estacao)
    add_test(NAME saida.monitor_cc COMMAND "${NODE_EXECUTABLE}" --import tsx
        "${PROJECT_SOURCE_DIR}/tests/integracao/monitor_cc.mjs" $<TARGET_FILE:teste_monitor_cc>
        "${PROJECT_SOURCE_DIR}/data/testes")
    set_tests_properties(saida.monitor_cc PROPERTIES WORKING_DIRECTORY "${ESC_MONITOR_CC}" TIMEOUT 30)
endif()

add_executable(teste_janela tests/integracao/janela.cpp assets/recursos.qrc)
target_link_libraries(teste_janela PRIVATE interface_esc Qt6::Test)
add_executable(teste_vozes tests/integracao/vozes.cpp)
target_link_libraries(teste_vozes PRIVATE estacao)
add_executable(teste_fluxos tests/integracao/fluxos.cpp)
target_link_libraries(teste_fluxos PRIVATE estacao Qt6::Test)
add_dependencies(teste_janela escutenus-motor)
add_dependencies(teste_fluxos escutenus-motor)

option(ESC_INFERENCIA "Provas com FFmpeg/Flite e os pesos oficiais" OFF)
if(ESC_INFERENCIA)
    find_package(Python3 3.11 REQUIRED COMPONENTS Interpreter)
    string(TIMESTAMP execucao "%Y%m%d-%H%M%S")
    set(dados "${PROJECT_SOURCE_DIR}/data/testes/ctest-${execucao}")
    set(ambiente "ESC_MODELOS=${PROJECT_SOURCE_DIR}/models;ESC_FONTES=${dados}/fontes;ESC_RESULTADO=${dados}")
    add_test(NAME audio.sintese COMMAND Python3::Interpreter
        "${PROJECT_SOURCE_DIR}/tests/integracao/gerar.py" "${dados}/fontes")
    add_test(NAME motor.compartilhado COMMAND Python3::Interpreter
        "${PROJECT_SOURCE_DIR}/tests/integracao/cenario_a.py"
        $<TARGET_FILE:escutenus-motor> "${dados}/fontes" "${dados}/a")
    add_test(NAME janela.operacao COMMAND teste_janela operacao)
    set(ESC_TESTE_GPU "" CACHE STRING "Testar a troca de CPU para CUDA ou Vulkan na janela")
    if(ESC_TESTE_GPU)
        add_test(NAME janela.dispositivo COMMAND teste_janela dispositivo)
        set_tests_properties(janela.dispositivo PROPERTIES TIMEOUT 120 LABELS inferencia RESOURCE_LOCK motor
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen;ESC_SEM_AUDIO_FISICO=1;ESC_TESTE_GPU=${ESC_TESTE_GPU};${ambiente}")
        if(WIN32)
            set_property(TEST janela.dispositivo APPEND PROPERTY ENVIRONMENT "QT_QPA_FONTDIR=$ENV{WINDIR}/Fonts")
        endif()
    endif()
    add_test(NAME legendas.vozes COMMAND teste_vozes "${dados}")
    add_test(NAME motor.canais_recuperacao COMMAND teste_fluxos)
    set_tests_properties(audio.sintese PROPERTIES FIXTURES_SETUP sintetico)
    set_tests_properties(motor.compartilhado PROPERTIES FIXTURES_REQUIRED sintetico FIXTURES_SETUP transcricoes
        WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}" TIMEOUT 900)
    set_tests_properties(janela.operacao PROPERTIES FIXTURES_REQUIRED sintetico TIMEOUT 200
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;${ambiente}")
    set_tests_properties(legendas.vozes PROPERTIES FIXTURES_REQUIRED transcricoes)
    set_tests_properties(motor.canais_recuperacao PROPERTIES FIXTURES_REQUIRED transcricoes
        TIMEOUT 320 ENVIRONMENT "${ambiente}")
    set_tests_properties(motor.compartilhado janela.operacao motor.canais_recuperacao PROPERTIES
        LABELS inferencia RESOURCE_LOCK motor)
endif()

add_executable(teste_parametros tests/integracao/parametros.cpp assets/recursos.qrc)
target_link_libraries(teste_parametros PRIVATE interface_esc Qt6::Test)
add_test(NAME interface.parametros COMMAND teste_parametros)
set_tests_properties(interface.parametros PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
if(ESC_INFERENCIA)
    add_executable(teste_ajustes tests/integracao/ajustes.cpp)
    target_link_libraries(teste_ajustes PRIVATE nativo)
    add_test(NAME motor.parametros COMMAND teste_ajustes "${PROJECT_SOURCE_DIR}/models")
    set_tests_properties(motor.parametros PROPERTIES LABELS inferencia RESOURCE_LOCK motor TIMEOUT 120)
endif()
if(ESC_INFERENCIA)
    add_test(NAME motor.integridade COMMAND Python3::Interpreter
        "${PROJECT_SOURCE_DIR}/tests/integracao/integridade.py" $<TARGET_FILE:escutenus-motor>
        "${PROJECT_SOURCE_DIR}/config/motor.lock.json")
endif()

# Substitui somente a implementação física de Captura, mantendo a estação e seu IPC.
add_executable(teste_captura tests/integracao/captura.cpp src/app/estacao.cpp
    src/audio/audio.cpp src/legendas/cea.cpp src/saida/evertz.cpp)
target_include_directories(teste_captura PRIVATE src)
target_link_libraries(teste_captura PRIVATE Qt6::Network Qt6::Multimedia Qt6::Test)
add_test(NAME audio.compartilhamento COMMAND teste_captura)
set_tests_properties(audio.compartilhamento PROPERTIES TIMEOUT 25)

add_executable(teste_entradas tests/integracao/entradas.cpp assets/recursos.qrc)
target_link_libraries(teste_entradas PRIVATE interface_esc Qt6::Test)
add_test(NAME interface.entradas COMMAND teste_entradas)
set_tests_properties(interface.entradas PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;ESC_SEM_AUDIO_FISICO=1")

option(ESC_TESTE_PIPEWIRE "Executar teste de monitores com um servidor PipeWire privado" OFF)
if(ESC_PULSE AND ESC_TESTE_PIPEWIRE)
    find_package(Python3 3.11 REQUIRED COMPONENTS Interpreter)
    add_executable(teste_pulse tests/integracao/pulse.cpp)
    target_link_libraries(teste_pulse PRIVATE estacao Qt6::Test)
    add_dependencies(teste_pulse Escutenus)
    add_test(NAME audio.monitor COMMAND Python3::Interpreter
        "${PROJECT_SOURCE_DIR}/tests/integracao/pipewire.py" $<TARGET_FILE:Escutenus> $<TARGET_FILE:teste_pulse>)
    set_tests_properties(audio.monitor PROPERTIES TIMEOUT 40)
endif()
