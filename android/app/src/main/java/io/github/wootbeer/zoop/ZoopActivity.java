package io.github.wootbeer.zoop;

import org.libsdl.app.SDLActivity;

/* SDL runs the game (libmain.so, which has SDL2 built in). */
public class ZoopActivity extends SDLActivity {
    @Override
    protected String[] getLibraries() {
        return new String[] { "main" };
    }
}
