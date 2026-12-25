# tools/dividenden-reparatur/CMakeLists.txt
#
# Einmalige Reparatur aus den Belegen (21.12.2026, siehe ARCHITECTURE.md,
# offener Punkt "Reparatur aus den Belegen"): Ex-Tag und Depotnummer der
# Dividenden nachtragen, Stückzahlen gegen die Belege prüfen.
#
# Eigenständiges Programm mit eigener Version außerhalb der vier
# Versionsnummern des Projekts, kein Teil der Auslieferung. Nutzt dieselben
# Quellen wie die Hauptanwendung (Belegerkennung, Split-Umrechnung,
# Plausibilitätsprüfung), direkt mitkompiliert wie beim XML-Importer.
# Wird nach der Reparatur wieder entfernt.

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Sql Network)

project(DividendenReparatur VERSION 1.0.0 LANGUAGES CXX)

qt_add_executable(spm-dividenden-reparatur
    main.cpp
    ReceiptFieldExtractor.h
    ReceiptFieldExtractor.cpp
    RepairClassifier.h
    RepairClassifier.cpp
    VolumeRepairPlanner.h
    VolumeRepairPlanner.cpp
    RepairDatabase.h
    RepairDatabase.cpp
    ReceiptRunner.h
    ReceiptRunner.cpp
    RepairSession.h
    RepairSession.cpp
    RepairWindow.h
    RepairWindow.cpp

    # ── Quellen der Hauptanwendung wiederverwendet ─────────────────────────
    ${CMAKE_CURRENT_SOURCE_DIR}/../../app/config/DocumentsConfig.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../app/utils/DocumentClassifier.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../app/utils/PdfTextExtractor.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../app/utils/ShareSplitAdjuster.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../app/utils/DividendVolumeChecker.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../app/models/BuyObject.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../app/models/SaleObject.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../app/models/ShareSplitObject.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../app/core/SingleInstanceGuard.cpp
)

target_include_directories(spm-dividenden-reparatur
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/../../app
        ${CMAKE_CURRENT_SOURCE_DIR}/../../libs/parser/src
)

target_compile_definitions(spm-dividenden-reparatur
    PRIVATE SPM_REPAIR_VERSION_STRING="${PROJECT_VERSION}"
)

target_link_libraries(spm-dividenden-reparatur
    PRIVATE
        Qt6::Core
        Qt6::Gui
        Qt6::Widgets
        Qt6::Sql
        Qt6::Network
        Parser
)

set_target_properties(spm-dividenden-reparatur PROPERTIES
    AUTOMOC ON
    WIN32_EXECUTABLE ON
)
