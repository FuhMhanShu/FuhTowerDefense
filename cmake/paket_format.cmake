# Liest cpack je Format. Beim Auspacken soll ein Ordner entstehen, kein Haufen Dateien.
# Das Installationsprogramm legt seinen Ordner selbst an, dort wäre es einer zu viel.
if(CPACK_GENERATOR STREQUAL "NSIS")
    set(CPACK_COMPONENT_INCLUDE_TOPLEVEL_DIRECTORY OFF)
else()
    set(CPACK_COMPONENT_INCLUDE_TOPLEVEL_DIRECTORY ON)
endif()
