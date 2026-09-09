add_definitions(-DTRANSLATION_DOMAIN=\"plasmanetworkmanagement-kded\")

set(CMAKE_POSITION_INDEPENDENT_CODE ON)
add_library(plasmanm_kdedqml STATIC)

set_property(TARGET plasmanm_kdedqml PROPERTY POSITION_INDEPENDENT_CODE ON)

target_sources(plasmanm_kdedqml PRIVATE
    mobilewizard.cpp
    mobilewizard.h
    passwordprompt.cpp
    passwordprompt.h
    SimUnlockPrompt.cpp
    SimUnlockPrompt.h
    promptwindow.cpp
    promptwindow.h
)

qt_add_resources(plasmanm_kdedqml "plasmanm_kdedqml_qml"
    PREFIX "/plasma-nm/kdedqml"
    FILES
        qml/MobileWizard.qml
        qml/PasswordPrompt.qml
        qml/SimUnlockPrompt.qml
)

ecm_qt_declare_logging_category(plasmanm_kdedqml
    HEADER plasma_nm_kdedqml.h
    IDENTIFIER PLASMA_NM_KDEDQML_LOG
    CATEGORY_NAME org.kde.plasma.nm.kdedqml
    DESCRIPTION "Plasma NM (kded-qml)"
    EXPORT PLASMANM
)

target_include_directories(plasmanm_kdedqml PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_BINARY_DIR})

target_link_libraries(plasmanm_kdedqml
    PUBLIC
        Qt6::Core
        KF6::NetworkManagerQt
        KF6::ModemManagerQt
    PRIVATE
        Qt6::Qml
        Qt6::Quick
        KF6::I18n
        KF6::I18nQml
        KF6::Solid
        KF6::WindowSystem
        plasmanm_editorqml
        plasmanm_internal
)
