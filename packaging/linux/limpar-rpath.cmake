# Os executáveis instalados pelo CMake conservam $ORIGIN/../lib.
# Remover caminhos de desenvolvimento somente das bibliotecas e dos plugins.
file(GLOB_RECURSE binarios LIST_DIRECTORIES false
     "${PACOTE}/lib/*" "${PACOTE}/plugins/*.so")
foreach(binario IN LISTS binarios)
    file(RPATH_REMOVE FILE "${binario}")
endforeach()
