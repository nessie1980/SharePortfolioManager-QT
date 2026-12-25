# tests/dividenden-reparatur/CMakeLists.txt
#
# Tests der einmaligen Reparatur-Anwendung tools/dividenden-reparatur
# (21.12.2026, siehe ARCHITECTURE.md, offener Punkt "Reparatur aus den
# Belegen"). Die ersten beiden Ziele sind datenbankfrei, das dritte prüft
# Lesen und Schreiben gegen eine Datei-Datenbank mit dem Schema der
# Hauptanwendung. Die Quellen der Anwendung werden wie beim XML-Importer
# direkt mitkompiliert.
# Werden mit der Reparatur-Anwendung zusammen wieder entfernt.

find_package(Qt6 REQUIRED COMPONENTS Test Sql)

set(REPAIR_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../../tools/dividenden-reparatur)

# ── Belegfelder lesen und einstufen ────────────────────────────────────────────
qt_add_executable(tst_repairclassifier tst_repairclassifier.cpp
    ${REPAIR_DIR}/ReceiptFieldExtractor.cpp
    ${REPAIR_DIR}/RepairClassifier.cpp
    ../../app/config/DocumentsConfig.cpp
    ../../app/utils/DocumentClassifier.cpp
)

target_include_directories(tst_repairclassifier
    PRIVATE ${REPAIR_DIR}
            ${CMAKE_CURRENT_SOURCE_DIR}/../../app
            ${CMAKE_CURRENT_SOURCE_DIR}/../../libs/parser/src
)

target_link_libraries(tst_repairclassifier
    PRIVATE Qt6::Test Parser
)

set_target_properties(tst_repairclassifier PROPERTIES AUTOMOC ON)

add_test(NAME tst_repairclassifier COMMAND tst_repairclassifier)

# ── Mengen-Regel ───────────────────────────────────────────────────────────────
qt_add_executable(tst_volumerepairplanner tst_volumerepairplanner.cpp
    ${REPAIR_DIR}/VolumeRepairPlanner.cpp
    ../../app/models/ShareSplitObject.cpp
    ../../app/utils/ShareSplitAdjuster.cpp
)

target_include_directories(tst_volumerepairplanner
    PRIVATE ${REPAIR_DIR}
            ${CMAKE_CURRENT_SOURCE_DIR}/../../app
)

target_link_libraries(tst_volumerepairplanner
    PRIVATE Qt6::Test
)

set_target_properties(tst_volumerepairplanner PROPERTIES AUTOMOC ON)

add_test(NAME tst_volumerepairplanner COMMAND tst_volumerepairplanner)

# ── Lesen und Schreiben ────────────────────────────────────────────────────────
qt_add_executable(tst_repairdatabase tst_repairdatabase.cpp
    ${REPAIR_DIR}/RepairDatabase.cpp
    ../../app/models/ShareSplitObject.cpp
)

target_include_directories(tst_repairdatabase
    PRIVATE ${REPAIR_DIR}
            ${CMAKE_CURRENT_SOURCE_DIR}/../../app
)

target_link_libraries(tst_repairdatabase
    PRIVATE Qt6::Test Qt6::Sql Database
)

set_target_properties(tst_repairdatabase PROPERTIES AUTOMOC ON)

add_test(NAME tst_repairdatabase COMMAND tst_repairdatabase)
