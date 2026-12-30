# Multistream for OBS Studio

Plugin for [OBS Studio](https://github.com/obsproject/obs-studio) to stream to multiple services and record to multiple files at once, from the main canvas and from the [Vertical](https://github.com/Voidscape-Development/Vertical) canvas.

Forked from [obs-aitum-multistream](https://github.com/Aitum/obs-aitum-multistream) by Aitum and Exeldro, licensed under GPL-2.0.

# Support

Please report problems on the [issue tracker](https://github.com/Voidscape-Development/Multistream/issues).

# Build
- In-tree build
    - Build OBS Studio: https://obsproject.com/wiki/Install-Instructions
    - Check out this repository to UI/frontend-plugins/multistream
    - Add `add_subdirectory(multistream)` to UI/frontend-plugins/CMakeLists.txt
    - Rebuild OBS Studio
- Stand-alone build
    - Verify that you have development files for OBS
    - Check out this repository and run `cmake -S . -B build -DBUILD_OUT_OF_TREE=On && cmake --build build`

# Translations
Please read [Translations](TRANSLATIONS.md)
