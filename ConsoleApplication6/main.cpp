// =============================================================================
//  main.cpp  --  application entry point
// -----------------------------------------------------------------------------
//  The classic three-step game loop, unchanged in spirit from your original:
//    1. handleEvents() : drain OS/input events, mutate state via the logic API
//    2. update()       : advance time-based logic (here: end-of-track ->
//                        auto-advance). NOTE the rename from the old
//                        updateLogic() to the cleaner update().
//    3. render()       : draw the current state
//
//  The try/catch is a small robustness upgrade: if anything in setup throws
//  (e.g. an unexpected file error), we surface it instead of crashing silently.
// =============================================================================
#include "music_player_logic.h"
#include "music_player_gui.h"
#include <iostream>

int main() {
    try {
        MusicPlayerLogic logic;
        MusicPlayerGUI   gui(&logic);

        while (gui.isWindowOpen()) {
            gui.handleEvents(); // 1. input -> logic
            logic.update();     // 2. time-based logic (auto-advance)
            gui.render();       // 3. draw
        }
    }
    catch (const std::exception& ex) {
        std::cerr << "Fatal error: " << ex.what() << std::endl;
        return 1;
    }
    return 0;
}
