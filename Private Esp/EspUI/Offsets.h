#pragma once
#include <cstdint>

// Valorant offsets (publicly dumped layout - verify per patch)
// Source: user-provided set; keep in one block for easy update.
namespace offsets {
    // global
    inline constexpr uint64_t uworld_key = 0x9015538;
    inline constexpr uint64_t uworld_state = 0x9015500;
    inline constexpr uint64_t persistent_level = 0x38;        // world > persistent_level
    inline constexpr uint64_t game_instance = 0x1A8;          // world > game_instance

    // player
    inline constexpr uint64_t localplayers_array = 0x40;      // world > game_instance > localplayers_array
    inline constexpr uint64_t localplayer = 0x40;              // world > game_instance > localplayers_array[0]
    inline constexpr uint64_t player_controller = 0x38;        // world > game_instance > localplayers_array[0] > playercontroller
    inline constexpr uint64_t apawn = 0x460;                   // world > game_instance > localplayers_array[0] > playercontroller > apawn

    // vector
    inline constexpr uint64_t root_component = 0x230;          // world > game_instance > localplayers_array[0] > playercontroller > apawn > root_component
    inline constexpr uint64_t root_position = 0x164;           // world > game_instance > localplayers_array[0] > playercontroller > apawn > root_component > root_position

    // controllers
    inline constexpr uint64_t damage_handler = 0x9F8;          // world > game_instance > localplayers_array[0] > playercontroller > apawn > damage_handler
    inline constexpr uint64_t camera_controller = 0x440;       // world > game_instance > localplayers_array[0] > playercontroller > camera_controller

    // camera
    inline constexpr uint64_t camera_position = 0x1260;       // world > game_instance > localplayers_array[0] > playercontroller > camera_controller > camera_position
    inline constexpr uint64_t camera_rotation = 0x126C;       // world > game_instance > localplayers_array[0] > playercontroller > camera_controller > camera_rotation
    inline constexpr uint64_t camera_fov = 0x1278;            // world > game_instance > localplayers_array[0] > playercontroller > camera_controller > camera_fov
    inline constexpr uint64_t camera_manager = 0x478;         // world > game_instance > localplayers_array[0] > playercontroller > camera_manager

    // level > actors
    inline constexpr uint64_t actor_array = 0xA0;              // world > persistent_level > actor_array
    inline constexpr uint64_t actors_count = 0xB8;            // world > persistent_level > actors_count

    // level > actors info
    inline constexpr uint64_t actor_id = 0x18;                // world > persistent_level > actor_array[i] > actor_id
    inline constexpr uint64_t unique_id = 0x38;               // world > persistent_level > actor_array[i] > unique_id
    inline constexpr uint64_t team_component = 0x628;          // world > persistent_level > actor_array[i] > team_component
    inline constexpr uint64_t team_id = 0xF8;                 // world > persistent_level > actor_array[i] > team_id
    inline constexpr uint64_t health = 0x1B0;                  // world > persistent_level > actor_array[i] > damage_handler > health
    inline constexpr uint64_t dormant = 0x100;                 // world > persistent_level > actor_array[i] > dormant
    inline constexpr uint64_t player_state = 0x3F0;            // world > persistent_level > actor_array[i] > player_state

    // mesh
    inline constexpr uint64_t mesh = 0x430;                    // world > persistent_level > actor_array[i] > mesh
    inline constexpr uint64_t component_to_world = 0x250;      // world > persistent_level > actor_array[i] > mesh > component_to_world
    inline constexpr uint64_t bone_array = 0x5C0;              // world > persistent_level > actor_array[i] > mesh > bone_array
    inline constexpr uint64_t bone_count = 0x5C8;              // world > persistent_level > actor_array[i] > mesh > bone_count
    inline constexpr uint64_t last_submit_time = 0x380;        // world > persistent_level > actor_array[i] -> mesh -> last_submit_time
    inline constexpr uint64_t last_render_time = 0x384;        // world > persistent_level > actor_array[i] -> mesh -> last_render_time

    // chams / glow
    inline constexpr uint64_t outline_mode = 0x330;           // mesh > outline_mode
    inline constexpr uint64_t attach_children = 0x110;        // mesh > attach_children
    inline constexpr uint64_t attach_children_count = 0x118;   // mesh > attach_children_count

    // weapon / ammo
    inline constexpr uint64_t current_equipable = 0x248;      // local_pawn > current_equipable
    inline constexpr uint64_t ammo_info = 0xFB0;               // current_equipable > ammo_info
    inline constexpr uint64_t max_ammo = 0x140;               // ammo_info > max_ammo
    inline constexpr uint64_t current_ammo = 0x120;           // ammo_info > current_ammo

    // minimap
    inline constexpr uint64_t portrait_minimap_component = 0x1190; // player_controller > portrait_minimap_component
    inline constexpr uint64_t character_minimap_component = 0x1198; // player_controller > character_minimap_component
    inline constexpr uint64_t local_observer = 0x530;         // minimap_component > local_observer
    inline constexpr uint64_t is_visible = 0x501;             // minimap_component > is_visible
}
