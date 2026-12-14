package com.teamhippodrome.plethron;

import org.libsdl.app.SDLActivity;

// The game is libmain.so (the repository's CMakeLists.txt); SDL itself is libSDL3.so.
public class PlethronActivity extends SDLActivity {
    @Override
    public void setOrientationBis(int w, int h, boolean resizable, String hint) {
        // SDL requests FULL_USER for a resizable window without an orientation hint.
        // Keep the manifest's sensorLandscape so the launcher and game can rotate to either landscape side.
    }

    @Override
    protected String[] getLibraries() {
        return new String[] { "SDL3", "main" };
    }

    // main.cpp defines a plain main() (it does not include SDL_main.h, which would rename it to SDL_main)
    @Override
    protected String getMainFunction() {
        return "main";
    }
}
