find_package(Qt6 REQUIRED COMPONENTS Test Sql)

# ── BuyRepository tests ───────────────────────────────────────────────────────
qt_add_executable(tst_buyrepository tst_buyrepository.cpp
    ../../app/models/BuyObject.cpp
    ../../app/models/BrokerageObject.cpp
    ../../app/repositories/BuyRepository.cpp
    ../../app/repositories/BrokerageRepository.cpp
)

target_include_directories(tst_buyrepository
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../app
)

target_link_libraries(tst_buyrepository
    PRIVATE Qt6::Test Qt6::Sql Database
)

set_target_properties(tst_buyrepository PROPERTIES AUTOMOC ON)

add_test(NAME tst_buyrepository COMMAND tst_buyrepository)

# ── SaleRepository tests ──────────────────────────────────────────────────────
qt_add_executable(tst_salerepository tst_salerepository.cpp
    ../../app/models/BuyObject.cpp
    ../../app/models/SaleObject.cpp
    ../../app/models/BrokerageObject.cpp
    ../../app/repositories/BuyRepository.cpp
    ../../app/repositories/SaleRepository.cpp
    ../../app/repositories/BrokerageRepository.cpp
)

target_include_directories(tst_salerepository
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../app
)

target_link_libraries(tst_salerepository
    PRIVATE Qt6::Test Qt6::Sql Database
)

set_target_properties(tst_salerepository PROPERTIES AUTOMOC ON)

add_test(NAME tst_salerepository COMMAND tst_salerepository)

# ── DividendRepository tests ──────────────────────────────────────────────────
qt_add_executable(tst_dividendrepository tst_dividendrepository.cpp
    ../../app/models/DividendObject.cpp
    ../../app/repositories/DividendRepository.cpp
)

target_include_directories(tst_dividendrepository
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../app
)

target_link_libraries(tst_dividendrepository
    PRIVATE Qt6::Test Qt6::Sql Database
)

set_target_properties(tst_dividendrepository PROPERTIES AUTOMOC ON)

add_test(NAME tst_dividendrepository COMMAND tst_dividendrepository)

# ── ShareRepository tests ─────────────────────────────────────────────────────
qt_add_executable(tst_sharerepository tst_sharerepository.cpp
    ../../app/models/ShareObject.cpp
    ../../app/repositories/ShareRepository.cpp
)

target_include_directories(tst_sharerepository
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../app
)

target_link_libraries(tst_sharerepository
    PRIVATE Qt6::Test Qt6::Sql Database
)

set_target_properties(tst_sharerepository PROPERTIES AUTOMOC ON)

add_test(NAME tst_sharerepository COMMAND tst_sharerepository)

# ── BrokerageRepository tests ─────────────────────────────────────────────────
qt_add_executable(tst_brokeragerepository tst_brokeragerepository.cpp
    ../../app/models/BrokerageObject.cpp
    ../../app/repositories/BrokerageRepository.cpp
)

target_include_directories(tst_brokeragerepository
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../app
)

target_link_libraries(tst_brokeragerepository
    PRIVATE Qt6::Test Qt6::Sql Database
)

set_target_properties(tst_brokeragerepository PROPERTIES AUTOMOC ON)

add_test(NAME tst_brokeragerepository COMMAND tst_brokeragerepository)

# ── DailyValuesRepository tests ───────────────────────────────────────────────
qt_add_executable(tst_dailyvaluesrepository tst_dailyvaluesrepository.cpp
    ../../app/models/DailyValuesObject.cpp
    ../../app/repositories/DailyValuesRepository.cpp
)

target_include_directories(tst_dailyvaluesrepository
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../app
)

target_link_libraries(tst_dailyvaluesrepository
    PRIVATE Qt6::Test Qt6::Sql Database
)

set_target_properties(tst_dailyvaluesrepository PROPERTIES AUTOMOC ON)

add_test(NAME tst_dailyvaluesrepository COMMAND tst_dailyvaluesrepository)

# ── ShareSplitRepository tests ────────────────────────────────────────────────
# Grundlage für die Aktiensplit-Behandlung, Phase 1 (siehe ARCHITECTURE.md,
# "Offene Punkte", "Aktiensplits werden nicht behandelt"). Gleiches Muster
# wie tst_dailyvaluesrepository/tst_brokeragerepository — eigene GUID je
# Zeile statt zusammengesetztem Schlüssel, daher kein Unterschied im
# CMake-Zuschnitt.
qt_add_executable(tst_sharesplitrepository tst_sharesplitrepository.cpp
    ../../app/models/ShareSplitObject.cpp
    ../../app/repositories/ShareSplitRepository.cpp
)

target_include_directories(tst_sharesplitrepository
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../app
)

target_link_libraries(tst_sharesplitrepository
    PRIVATE Qt6::Test Qt6::Sql Database
)

set_target_properties(tst_sharesplitrepository PROPERTIES AUTOMOC ON)

add_test(NAME tst_sharesplitrepository COMMAND tst_sharesplitrepository)

# ── ShareTickerRepository tests ───────────────────────────────────────────────
# Ticker-Liste je ISIN und Suchstand (v1.36.1, Database 1.6.0), siehe
# ARCHITECTURE.md, "Ticker-Liste je ISIN (EODHD)". ShareTicker.h ist
# header-only, deshalb keine Modell-.cpp im Ziel.
qt_add_executable(tst_sharetickerrepository tst_sharetickerrepository.cpp
    ../../app/repositories/ShareTickerRepository.cpp
)

target_include_directories(tst_sharetickerrepository
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../app
)

target_link_libraries(tst_sharetickerrepository
    PRIVATE Qt6::Test Qt6::Sql Database
)

set_target_properties(tst_sharetickerrepository PROPERTIES AUTOMOC ON)

add_test(NAME tst_sharetickerrepository COMMAND tst_sharetickerrepository)

# ── FxRateRepository tests ────────────────────────────────────────────────────
# Devisenkurse für Tageswerte in Fremdwährung (v1.41.3, Database 1.7.0), siehe
# ARCHITECTURE.md, "Tageswerte in Fremdwährung". Keine Modell-.cpp: FxRate
# ist ein Werttyp im Header des Repositorys.
qt_add_executable(tst_fxraterepository tst_fxraterepository.cpp
    ../../app/repositories/FxRateRepository.cpp
)

target_include_directories(tst_fxraterepository
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../app
)

target_link_libraries(tst_fxraterepository
    PRIVATE Qt6::Test Qt6::Sql Database
)

set_target_properties(tst_fxraterepository PROPERTIES AUTOMOC ON)

add_test(NAME tst_fxraterepository COMMAND tst_fxraterepository)
