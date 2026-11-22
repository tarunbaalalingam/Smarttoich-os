# SmartTouch Media Centre

Stage 10 adds a local playlist for up to 100 selected files, single-item playback, basic transport controls, seeking, volume, and image viewing. Qt Multimedia handles audio and video; images use Qt Quick Image. Media is opened from local file URLs and is not uploaded.

The desktop links Qt Multimedia and imports its QML types. On embedded Linux Qt Multimedia uses GStreamer by default; GStreamer is supplied by the Linux distribution rather than bundled with Qt. Audio playback also needs PulseAudio or PipeWire. Available codecs and hardware acceleration depend on the installed Raspberry Pi OS plugins and drivers, so the feature reports playback errors instead of claiming every format is supported. Qt documents the [MediaPlayer QML type](https://doc.qt.io/qt-6/qml-qtmultimedia-mediaplayer.html), [embedded Linux GStreamer backend](https://doc.qt.io/qt-6/qtmultimedia-gstreamer.html), and [Linux audio requirements](https://doc.qt.io/qt-6/qtmultimedia-linux.html).
