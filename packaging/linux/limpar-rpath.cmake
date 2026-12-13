# O iniciador do pacote fornece o diretório local de bibliotecas.
file(GLOB_RECURSE binarios LIST_DIRECTORIES false
     "${PACOTE}/lib/*" "${PACOTE}/plugins/*.so")
list(APPEND binarios "${PACOTE}/bin/Escutenus" "${PACOTE}/bin/escutenus-motor")
foreach(binario IN LISTS binarios)
    file(RPATH_REMOVE FILE "${binario}")
endforeach()
