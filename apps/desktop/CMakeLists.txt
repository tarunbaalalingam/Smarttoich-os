qt_add_executable(smarttouch-desktop
    main.cpp
    BoardStore.cpp
    BoardStore.h
    LessonStore.cpp
    LessonStore.h
    MemoryStore.cpp
    MemoryStore.h
    ContinuityStore.cpp
    ContinuityStore.h
    CloudBridgeStore.cpp
    CloudBridgeStore.h
    PdfAnnotationStore.cpp
    PdfAnnotationStore.h
    TransferStore.cpp
    TransferStore.h
    SettingsStore.cpp
    SettingsStore.h
    FirstBootStore.cpp
    FirstBootStore.h
    AccessibilityStore.cpp
    AccessibilityStore.h
    SecurityStore.cpp
    SecurityStore.h
    OriginalityStore.cpp
    OriginalityStore.h
    BackupStore.cpp
    BackupStore.h
    ExplainStore.cpp
    ExplainStore.h
)

qt_add_resources(smarttouch-desktop smarttouch_desktop_resources
    PREFIX "/smarttouch"
    FILES
        qml/Main.qml
        modules.json
)

target_link_libraries(smarttouch-desktop
    PRIVATE
        Qt6::Core
        Qt6::Gui
        Qt6::Qml
        Qt6::Quick
        Qt6::QuickControls2
        Qt6::Network
        Qt6::Pdf
        Qt6::QuickDialogs2
        Qt6::Multimedia
        OpenSSL::Crypto
)

install(TARGETS smarttouch-desktop
    RUNTIME DESTINATION bin
)
