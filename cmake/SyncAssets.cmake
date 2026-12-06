# Enumera en cada compilación para incluir recursos nuevos sin reconfigurar.
file(GLOB_RECURSE asset_files LIST_DIRECTORIES false
    RELATIVE "${ASSETS_SOURCE}" "${ASSETS_SOURCE}/*")

foreach(asset IN LISTS asset_files)
    get_filename_component(destination_directory
        "${ASSETS_DESTINATION}/${asset}" DIRECTORY)
    file(MAKE_DIRECTORY "${destination_directory}")
    # Disponible desde CMake 3.21; no reescribe ni cambia la fecha si es idéntico.
    file(COPY_FILE "${ASSETS_SOURCE}/${asset}"
        "${ASSETS_DESTINATION}/${asset}" ONLY_IF_DIFFERENT)
endforeach()
