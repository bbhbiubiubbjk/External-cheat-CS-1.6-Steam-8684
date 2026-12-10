#include "game_context.h"

namespace core {
    static GameContext g_context;
    GameContext& Context() { return g_context; }
}
