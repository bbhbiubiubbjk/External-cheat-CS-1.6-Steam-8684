#pragma once
#include <cstdint>

// ===== OFFSETS (hw.dll) =====
namespace offsets {
    constexpr uint32_t VIEW_MATRIX      = 0xEC9780;
    constexpr uint32_t ENTITY_LIST_PTR  = 0x7F6304;
    constexpr uint32_t LOCAL_INDEX      = 0x7C;
    constexpr uint32_t VIEW_ANGLES      = 0x108AEC4;

    constexpr uint32_t ENTITY_SIZE      = 0x324;
    constexpr uint32_t ENTITY_OBJECT_DATA = 0x4;
    constexpr uint32_t ENTITY_POSITION  = 0x8;
    constexpr uint32_t ENTITY_HEALTH    = 0x160;
    constexpr uint32_t ENTITY_TEAM      = 0x1C8;

    constexpr int MAX_ENTITIES          = 64;
}
