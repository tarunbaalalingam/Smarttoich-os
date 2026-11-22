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
)

install(TARGETS smarttouch-desktop
    RUNTIME DESTINATION bin
)
