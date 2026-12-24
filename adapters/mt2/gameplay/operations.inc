std::string(R"MT2gameplay([
  {
    "name": "actors.regions",
    "kind": "query",
    "parameters": [],
    "summary": "List the region IDs of the world with their lowest and highest level.",
    "returns": "MT2ActorRegion[]",
    "native_evidence": [
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/npc_census.h"
    ]
  },
  {
    "name": "actors.list",
    "kind": "query",
    "parameters": [
      {
        "name": "region",
        "type": "integer",
        "description": "Region ID from actors.regions. Leave it out for the whole world.",
        "optional": true
      }
    ],
    "summary": "List all NPCs, monsters and bosses in the overworld.",
    "returns": "MT2Actor[]",
    "native_evidence": [
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/npc_census.h",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/character_boss_retirement_read.h",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/monster_move_read.h"
    ]
  },
  {
    "name": "npcs.list",
    "kind": "query",
    "parameters": [
      {
        "name": "region",
        "type": "integer",
        "description": "Region ID from actors.regions. Leave it out for the whole world.",
        "optional": true
      }
    ],
    "summary": "List all NPCs in the overworld.",
    "returns": "MT2Actor[]",
    "native_evidence": [
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/npc_census.h",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/character_boss_retirement_read.h",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/monster_move_read.h"
    ]
  },
  {
    "name": "monsters.list",
    "kind": "query",
    "parameters": [
      {
        "name": "region",
        "type": "integer",
        "description": "Region ID from actors.regions. Leave it out for the whole world.",
        "optional": true
      }
    ],
    "summary": "List all monsters in the overworld.",
    "returns": "MT2Actor[]",
    "native_evidence": [
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/npc_census.h",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/character_boss_retirement_read.h",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/monster_move_read.h"
    ]
  },
  {
    "name": "actors.get",
    "kind": "query",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2ActorHandle",
        "description": "Handle of the actor, from actors.list."
      }
    ],
    "summary": "Read an actor's name, position, character type and level. NPCs also include their online mode and tint.",
    "returns": "MT2Actor",
    "native_evidence": [
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/npc_census.h",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/npc_property_runtime.inc"
    ]
  },
  {
    "name": "quests.list",
    "kind": "query",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2ActorHandle",
        "description": "Handle of the actor, from actors.list."
      }
    ],
    "summary": "List the quests of a quest giver with their goals, rewards and daily counters.",
    "returns": "MT2NpcQuest[]",
    "native_evidence": [
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/npc_quest_records.h"
    ]
  },
  {
    "name": "quests.get",
    "kind": "query",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2NpcQuestHandle",
        "description": "Handle of the quest, from quests.list."
      }
    ],
    "summary": "Read one quest again.",
    "returns": "MT2NpcQuest",
    "native_evidence": [
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/npc_quest_records.h"
    ]
  },
  {
    "name": "quests.create",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2ActorHandle",
        "description": "Handle of the actor, from actors.list."
      }
    ],
    "summary": "Add a generated quest to a quest giver. An NPC can have five quests, and the world needs at least one building as a destination.",
    "returns": "MT2Action",
    "native_evidence": [
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/npc_)MT2gameplay")
+ R"MT2gameplay(quest_list_runtime.inc",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/npc_quest_list_codes.h",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/npc_quest_list_read.h",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/npc_quest_visitor_reader.h"
    ],
    "native_result": "MT2QuestEditResult"
  },
  {
    "name": "quests.remove",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2NpcQuestHandle",
        "description": "Handle of the quest, from quests.list."
      }
    ],
    "summary": "Remove a quest from its NPC. The quests after it move up one slot.",
    "returns": "MT2Action",
    "native_evidence": [
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/npc_quest_list_runtime.inc",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/npc_quest_list_codes.h",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/npc_quest_list_read.h",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/npc_quest_visitor_reader.h"
    ],
    "native_result": "MT2QuestEditResult"
  },
  {
    "name": "quests.swap",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2NpcQuestHandle",
        "description": "Handle of the quest, from quests.list."
      },
      {
        "name": "slot",
        "type": "integer",
        "description": "Slot to swap with. The first slot is 0."
      }
    ],
    "summary": "Swap two quests in an NPC's list.",
    "returns": "MT2Action",
    "native_evidence": [
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/npc_quest_list_runtime.inc",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/npc_quest_list_codes.h",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/npc_quest_list_read.h",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/npc_quest_visitor_reader.h"
    ],
    "native_result": "MT2QuestEditResult"
  },
  {
    "name": "quests.set_name",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2NpcQuestHandle",
        "description": "Handle of the quest, from quests.list."
      },
      {
        "name": "name",
        "type": "string",
        "description": "New title, 4096 bytes at most."
      }
    ],
    "summary": "Change the title of a quest.",
    "returns": "MT2Action",
    "native_evidence": [
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/npc_quest_list_runtime.inc",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/npc_quest_list_codes.h",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/npc_quest_list_read.h",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/npc_quest_visitor_reader.h"
    ],
    "native_result": "MT2QuestEditResult"
  },
  {
    "name": "quests.set_kills",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2NpcQuestHandle",
        "description": "Handle of the quest, from quests.list."
      },
      {
        "name": "kills",
        "type": "integer",
        "description": "Number of monsters, 0 to 1000000."
      }
    ],
    "summary": "Change how many monsters a quest asks for.",
    "returns": "MT2Action",
    "native_evidence": [
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/npc_quest_list_runtime.inc",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/npc_quest_list_codes.h",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/npc_quest_list_read.h",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/npc_quest_visitor_reader.h"
    ],
    "native_result": "MT2QuestEditResult"
  },
  {
    "name": "quests.set_rewards",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2NpcQuestHandle",
        "description": "Handle of the quest, from quests.list."
      },
      {
        "name": "defaults",
        "type": "boolean",
        "description": "true uses the default rewards. Leave out xp and gold then.",
        "optional": true
      },
      {
        "name": "xp",
        "type": "integer",
        "description": "XP reward. Set it toget)MT2gameplay"
+ R"MT2gameplay(her with gold.",
        "optional": true
      },
      {
        "name": "gold",
        "type": "integer",
        "description": "Gold reward. Set it together with xp.",
        "optional": true
      }
    ],
    "summary": "Set the XP and gold a quest pays, or go back to the default rewards.",
    "returns": "MT2Action",
    "native_evidence": [
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/npc_quest_list_runtime.inc",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/npc_quest_list_codes.h",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/npc_quest_list_read.h",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/npc_quest_visitor_reader.h"
    ],
    "native_result": "MT2QuestEditResult"
  },
  {
    "name": "quests.set_destination",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2NpcQuestHandle",
        "description": "Handle of the quest, from quests.list."
      },
      {
        "name": "destination",
        "type": "MT2Handle",
        "description": "Handle of a building, monster zone, elite monster or NPC."
      },
      {
        "name": "kills",
        "type": "integer",
        "description": "Number of kills if the destination is a monster zone, 1 to 1000000.",
        "optional": true
      }
    ],
    "summary": "Send a quest to another building, monster zone, elite monster or NPC.",
    "returns": "MT2Action",
    "native_evidence": [
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/npc_quest_authoring_runtime.inc",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/npc_quest_authoring_read.h",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/monster_quest_retirement.h",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/object_identity/remove_runtime/copy/undo_witness.cpp"
    ],
    "native_result": "MT2QuestDestinationResult"
  },
  {
    "name": "actors.boss_phases",
    "kind": "query",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2CharacterHandle",
        "description": "Handle of the boss character, from characters.list."
      }
    ],
    "summary": "Read a boss character's phases with their health, effect, color and abilities.",
    "returns": "MT2BossPhase[]",
    "native_evidence": [
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/boss_phase_reader.h"
    ]
  },
  {
    "name": "actors.place_boss",
    "kind": "action",
    "parameters": [
      {
        "name": "character",
        "type": "MT2CharacterHandle",
        "description": "Handle of a boss character (kind 3), from characters.list."
      },
      {
        "name": "region",
        "type": "integer",
        "description": "ID of the region that contains the position, from actors.regions."
      },
      {
        "name": "pose",
        "type": "MT2ActorPose",
        "description": "Table with position, rotation (x, y, z, w) and scale."
      }
    ],
    "summary": "Buy a boss for 1000 cash and place it.",
    "returns": "MT2Action",
    "native_evidence": [
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/boss_placement_calls.h",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/boss_placement_execution.inc",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/boss_placement_state.h",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/boss_placement_reader.h"
    ],
    "native_result": "MT2Actor"
  },
  {
    "name": "monsters.place",
    "kind": "action",
    "parameters": [
      {
        "name": "character",
        "type": "MT2CharacterHandle",
        "description": "Handle from characters.list: a monster (kind 1) for rank 0 and 1, a dungeon boss (kind 4) for rank 2."
      },
      {
        "name": "region",
        "type": "integer",
        "description": "ID of the region that contains the position, from actors.regions."
      },
      {
        "name": "rank",
        "type": "integer",
        "description": "0 normal, 1 elite, 2 dungeon boss."
      },
      {
        "name": "level",
        "type": "integer",
        "descr)MT2gameplay"
+ R"MT2gameplay(iption": "Level, within the range of the region."
      },
      {
        "name": "pose",
        "type": "MT2MonsterPose",
        "description": "Table with position and rotation (x, y, z, w)."
      }
    ],
    "summary": "Place a single normal monster, elite or dungeon boss.",
    "returns": "MT2Action",
    "native_evidence": [
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/monster_action_runtime.inc",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/monster_action_codes.h",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/monster_zone_probe.inc",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/monster_zone_read.h"
    ],
    "native_result": "MT2Actor"
  },
  {
    "name": "npcs.place",
    "kind": "action",
    "parameters": [
      {
        "name": "character",
        "type": "MT2CharacterHandle",
        "description": "Handle of the character type the NPC looks like, from characters.list."
      },
      {
        "name": "region",
        "type": "integer",
        "description": "ID of the region that contains the position, from actors.regions."
      },
      {
        "name": "type",
        "type": "integer",
        "description": "0 quest giver, 1 guard, 2 class trainer."
      },
      {
        "name": "pose",
        "type": "MT2ActorPose",
        "description": "Table with position, rotation (x, y, z, w) and scale."
      }
    ],
    "summary": "Place an NPC. A quest giver starts with two generated quests.",
    "returns": "MT2Action",
    "native_evidence": [
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/npc_action_runtime.inc",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/npc_place_probe.inc",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/npc_census.h",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/typed_action/npc_codec.inc"
    ],
    "native_result": "MT2NpcPlacementResult"
  },
  {
    "name": "actors.move",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2ActorHandle",
        "description": "Handle of the actor, from actors.list."
      },
      {
        "name": "pose",
        "type": "MT2ActorPose",
        "description": "Table with the new position, rotation (x, y, z, w) and scale. A boss must stay in its region."
      }
    ],
    "summary": "Move an NPC, monster or boss. NPCs and monsters respawn at the new place, a boss keeps its old respawn point.",
    "returns": "MT2Action",
    "native_evidence": [
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/move_kiss/native_calls.cpp",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/npc_move_runtime.inc",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/monster_move_runtime.inc",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/monster_move_destination.h",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/monster_move_read.h"
    ],
    "native_result": "MT2Actor"
  },
  {
    "name": "actors.remove",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2ActorHandle",
        "description": "Handle of the actor, from actors.list."
      }
    ],
    "summary": "Remove an NPC, or a monster that does not belong to a monster zone. Quests that depend on it are removed too.",
    "returns": "MT2Action",
    "native_evidence": [
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/npc_remove_runtime.inc",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/npc_history_graph.h",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/monster_remove_runtime.inc",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/monster_remove_read.h",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/npc_quest_cascade.h"
    ],
    "native_result": "MT2ActorRemovalResult"
  },
  {
    "name": "monsters.zones",
    "kind": "query",
    "parameters": [
      {
        "name": "region",
        "type": "integer",
        "description": "Region ID from actors.regions. Leave it out for the whole world.",
        "optional": true
      }
    ],
    "summary": "List)MT2gameplay"
+ R"MT2gameplay( the monster zones with their shape, level, density and monsters.",
    "returns": "MT2MonsterZone[]",
    "native_evidence": [
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/monster_zone_read.h",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/npc_quest_targets.h",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/native_polyshape.h"
    ]
  },
  {
    "name": "monsters.get_zone",
    "kind": "query",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2ZoneHandle",
        "description": "Handle of the zone, from monsters.zones."
      }
    ],
    "summary": "Read one monster zone again.",
    "returns": "MT2MonsterZone",
    "native_evidence": [
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/monster_zone_read.h",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/npc_quest_targets.h"
    ]
  },
  {
    "name": "monsters.create_zone",
    "kind": "action",
    "parameters": [
      {
        "name": "character",
        "type": "MT2CharacterHandle",
        "description": "Handle of the monster type (kind 1), from characters.list."
      },
      {
        "name": "region",
        "type": "integer",
        "description": "ID of the region, from actors.regions."
      },
      {
        "name": "level",
        "type": "integer",
        "description": "Level, within the range of the region."
      },
      {
        "name": "stamps",
        "type": "MT2MonsterZoneStamp[]",
        "description": "1 to 64 shapes to paint. They must not touch another zone."
      }
    ],
    "summary": "Paint a new monster zone and fill it with monsters.",
    "returns": "MT2Action",
    "native_evidence": [
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/monster_zone_action_runtime.inc",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/monster_zone_action_codes.h",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/monster_zone_effect.h",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/native_polyshape.h"
    ],
    "native_result": "MT2MonsterZone"
  },
  {
    "name": "monsters.set_zone",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2ZoneHandle",
        "description": "Handle of the zone, from monsters.zones."
      },
      {
        "name": "settings",
        "type": "MT2MonsterZoneSettings",
        "description": "Table with character, density, level or several of them."
      }
    ],
    "summary": "Change the monster type, density or level of a zone. Its monsters are replaced.",
    "returns": "MT2Action",
    "native_evidence": [
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/zone_edit_calls.h",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/zone_edit_stored.h",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/zone_edit_graph.inc",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/zone_edit_execute.inc"
    ],
    "native_result": "MT2MonsterZone"
  },
  {
    "name": "monsters.reset_zone",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2ZoneHandle",
        "description": "Handle of the zone, from monsters.zones."
      }
    ],
    "summary": "Replace all monsters of a zone with new ones.",
    "returns": "MT2Action",
    "native_evidence": [
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/zone_edit_calls.h",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/zone_edit_execute.inc",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/zone_edit_graph.inc"
    ],
    "native_result": "MT2MonsterZone"
  },
  {
    "name": "monsters.respawn_zone",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2ZoneHandle",
        "description": "Handle of the zone, from monsters.zones."
      }
    ],
    "summary": "Bring the dead monsters of a zone back at once.",
    "returns": "MT2Action",
    "native_evidence": [
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/zone_edit_calls.h",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/zone_edit_execute.inc"
   )MT2gameplay"
+ R"MT2gameplay( ],
    "native_result": "MT2MonsterZoneRespawnResult"
  },
  {
    "name": "actors.remove_boss",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2ActorHandle",
        "description": "Handle of the actor, from actors.list."
      }
    ],
    "summary": "Remove a boss and get 1000 cash back. The game cannot undo the removal of the boss itself.",
    "returns": "MT2Action",
    "native_evidence": [
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/boss_placement_calls.h",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/character_boss_retirement_read.h",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/object_identity/remove_runtime/copy/undo_witness.cpp"
    ],
    "native_result": "MT2BossRemovalResult"
  },
  {
    "name": "monsters.remove_zone",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2ZoneHandle",
        "description": "Handle of the zone, from monsters.zones."
      }
    ],
    "summary": "Remove a monster zone, its monsters and the quests that lead to it.",
    "returns": "MT2Action",
    "native_evidence": [
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/zone_edit_remove.inc",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/zone_edit_stored.h",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/zone_edit_graph.inc",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/npc_quest_cascade.h"
    ],
    "native_result": "MT2MonsterZoneRemovalResult"
  },
  {
    "name": "monsters.paint_zone",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2ZoneHandle",
        "description": "Handle of the zone to extend, from monsters.zones."
      },
      {
        "name": "stamps",
        "type": "MT2MonsterZoneStamp[]",
        "description": "1 to 64 shapes to add, inside a region you own."
      }
    ],
    "summary": "Make a monster zone larger. It takes over the area of other zones it touches.",
    "returns": "MT2Action",
    "native_evidence": [
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/zone_edit_calls.h",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/zone_edit_execute.inc",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/zone_edit_graph.inc",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/zone_edit_stored.h"
    ],
    "native_result": "MT2ZonePaintResult"
  },
  {
    "name": "monsters.erase_zones",
    "kind": "action",
    "parameters": [
      {
        "name": "region",
        "type": "integer",
        "description": "ID of a region you own, from actors.regions."
      },
      {
        "name": "stamps",
        "type": "MT2MonsterZoneStamp[]",
        "description": "1 to 64 shapes to erase, inside this region."
      }
    ],
    "summary": "Erase an area from every monster zone in a region.",
    "returns": "MT2Action",
    "native_evidence": [
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/zone_edit_calls.h",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/zone_edit_execute.inc",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/zone_edit_graph.inc",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/zone_edit_stored.h"
    ],
    "native_result": "MT2ZonePaintResult"
  },
  {
    "name": "npcs.rename",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2ActorHandle",
        "description": "Handle of the actor, from actors.list."
      },
      {
        "name": "name",
        "type": "string",
        "description": "New name, 256 bytes at most."
      }
    ],
    "summary": "Rename an NPC.",
    "returns": "MT2Action",
    "native_evidence": [
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/npc_property_runtime.inc"
    ],
    "native_result": "MT2Actor"
  },
  {
    "name": "npcs.set_online",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2ActorHandle",
        "description": "Handle of the actor, from actors.list."
      },
      {
        "n)MT2gameplay"
+ R"MT2gameplay(ame": "mode",
        "type": "integer",
        "description": "Mode 0, 1 or 2. Mode 2 removes the forced tint."
      }
    ],
    "summary": "Change an NPC's online mode, which also controls its tint.",
    "returns": "MT2Action",
    "native_evidence": [
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/npc_property_runtime.inc"
    ],
    "native_result": "MT2Actor"
  },
  {
    "name": "npcs.change_level",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2ActorHandle",
        "description": "Handle of the actor, from actors.list."
      },
      {
        "name": "delta",
        "type": "integer",
        "description": "1 raises the level, -1 lowers it."
      }
    ],
    "summary": "Raise or lower an NPC's level by one, within the limits of its region.",
    "returns": "MT2Action",
    "native_evidence": [
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/npc_property_runtime.inc",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/typed_action/npc_property_action.h"
    ],
    "native_result": "MT2Actor"
  },
  {
    "name": "actors.create_boss_phase",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2CharacterHandle",
        "description": "Handle of the boss character, from characters.list."
      },
      {
        "name": "name",
        "type": "string",
        "description": "Name of the phase. Leave it out for a numbered name.",
        "optional": true
      }
    ],
    "summary": "Add a phase to a boss character.",
    "returns": "MT2Action",
    "native_evidence": [
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/boss_phase_property_runtime.inc"
    ],
    "native_result": "MT2BossPhase[]"
  },
  {
    "name": "actors.remove_boss_phase",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2CharacterHandle",
        "description": "Handle of the boss character, from characters.list."
      },
      {
        "name": "phase",
        "type": "integer",
        "description": "Position of the phase in actors.boss_phases. The first phase is 0."
      }
    ],
    "summary": "Remove a phase from a boss character.",
    "returns": "MT2Action",
    "native_evidence": [
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/boss_phase_property_runtime.inc"
    ],
    "native_result": "MT2BossPhase[]"
  },
  {
    "name": "actors.reorder_boss_phase",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2CharacterHandle",
        "description": "Handle of the boss character, from characters.list."
      },
      {
        "name": "phase",
        "type": "integer",
        "description": "Position of the phase in actors.boss_phases. The first phase is 0."
      },
      {
        "name": "boundary",
        "type": "integer",
        "description": "The phase is put before this position. Use the number of phases to put it last."
      }
    ],
    "summary": "Change the order of a boss character's phases.",
    "returns": "MT2Action",
    "native_evidence": [
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/boss_phase_runtime.inc",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/boss_phase_reader.h"
    ],
    "native_result": "MT2BossPhase[]"
  },
  {
    "name": "actors.set_boss_phase",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2CharacterHandle",
        "description": "Handle of the boss character, from characters.list."
      },
      {
        "name": "phase",
        "type": "integer",
        "description": "Position of the phase in actors.boss_phases. The first phase is 0."
      },
      {
        "name": "settings",
        "type": "MT2BossPhaseSettings",
        "description": "Table with name, health, vfx, color or several of them."
      }
    ],
    "summary": "Change the name, health, effect or color of a boss phase.",
    "returns": "MT2Action",
    "native_evidence": [
 )MT2gameplay"
+ R"MT2gameplay(     "MMORPGTycoon2-Multiplayer@8a13602/src/game/boss_phase_property.h",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/boss_phase_property_runtime.inc"
    ],
    "native_result": "MT2BossPhase[]"
  },
  {
    "name": "actors.add_phase_ability",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2CharacterHandle",
        "description": "Handle of the boss character, from characters.list."
      },
      {
        "name": "phase",
        "type": "integer",
        "description": "Position of the phase in actors.boss_phases. The first phase is 0."
      },
      {
        "name": "ability",
        "type": "integer",
        "description": "Slot of the ability in characters.abilities. The first slot is 0."
      }
    ],
    "summary": "Let a boss use one of its abilities in a phase.",
    "returns": "MT2Action",
    "native_evidence": [
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/boss_phase_property_runtime.inc"
    ],
    "native_result": "MT2BossPhase[]"
  },
  {
    "name": "actors.remove_phase_ability",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2CharacterHandle",
        "description": "Handle of the boss character, from characters.list."
      },
      {
        "name": "phase",
        "type": "integer",
        "description": "Position of the phase in actors.boss_phases. The first phase is 0."
      },
      {
        "name": "element",
        "type": "integer",
        "description": "Position in the phase's ability list. The first one is 0."
      }
    ],
    "summary": "Remove an ability from a boss phase.",
    "returns": "MT2Action",
    "native_evidence": [
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/boss_phase_property_runtime.inc"
    ],
    "native_result": "MT2BossPhase[]"
  },
  {
    "name": "characters.list",
    "kind": "query",
    "parameters": [
      {
        "name": "include_deleted",
        "type": "boolean",
        "description": "true also returns deleted character types.",
        "optional": true,
        "default": false
      }
    ],
    "summary": "List all character types: player classes, monsters, NPCs and bosses.",
    "returns": "MT2Character[]",
    "native_evidence": [
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/character_definition_identity.h",
      "adapters/mt2/gameplay/characters/native-evidence.json"
    ]
  },
  {
    "name": "characters.get",
    "kind": "query",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2CharacterHandle",
        "description": "Handle of the character type, from characters.list."
      }
    ],
    "summary": "Read a character type's name, state and stats.",
    "returns": "MT2Character",
    "native_evidence": [
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/character_definition_identity.h",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/character_rename_runtime.inc",
      "adapters/mt2/gameplay/characters/native-evidence.json"
    ]
  },
  {
    "name": "characters.stats",
    "kind": "query",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2CharacterHandle",
        "description": "Handle of the character type, from characters.list."
      }
    ],
    "summary": "Read a character type's health, mana, rage, speed and boss phase health.",
    "returns": "MT2CharacterStats",
    "native_evidence": [
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/character_rename_runtime.inc",
      "adapters/mt2/gameplay/characters/native-evidence.json"
    ]
  },
  {
    "name": "characters.appearance",
    "kind": "query",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2CharacterHandle",
        "description": "Handle of the character type, from characters.list."
      }
    ],
    "summary": "Read a character type's costume and the weapons it can carry.",
    "returns": "MT2CharacterAppearance",
    "native_evidence": [
      "MMORPGTycoon2-Multiplayer@8a13602)MT2gameplay"
+ R"MT2gameplay(/src/game/costume_record_reader.h",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/costume_weapon_read.h",
      "adapters/mt2/gameplay/characters/native-evidence.json"
    ]
  },
  {
    "name": "characters.abilities",
    "kind": "query",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2CharacterHandle",
        "description": "Handle of the character type, from characters.list."
      }
    ],
    "summary": "Read a character type's abilities with all their values.",
    "returns": "MT2CharacterAbility[]",
    "native_evidence": [
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/ability_edit_runtime.inc",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/ability_membership_runtime.inc",
      "adapters/mt2/gameplay/characters/native-evidence.json"
    ]
  },
  {
    "name": "characters.create",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2CharacterHandle",
        "description": "Handle of the character type, from characters.list."
      },
      {
        "name": "kind",
        "type": "integer",
        "description": "0 player class, 1 monster, 2 NPC, 3 boss, 4 dungeon boss. Leave it out to use the same kind.",
        "optional": true
      }
    ],
    "summary": "Create a new character type next to an existing one.",
    "returns": "MT2Action",
    "native_evidence": [
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/character_membership_runtime.inc",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/character_membership_codes.h",
      "adapters/mt2/gameplay/characters/native-evidence.json"
    ],
    "native_result": "MT2Character"
  },
  {
    "name": "characters.create_variant",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2CharacterHandle",
        "description": "Handle of the character type, from characters.list."
      },
      {
        "name": "name",
        "type": "string",
        "description": "Name of the variant. It must not exist yet."
      }
    ],
    "summary": "Copy a character type into a new variant.",
    "returns": "MT2Action",
    "native_evidence": [
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/character_membership_runtime.inc",
      "adapters/mt2/gameplay/characters/native-evidence.json"
    ],
    "native_result": "MT2Character"
  },
  {
    "name": "characters.remove",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2CharacterHandle",
        "description": "Handle of the character type, from characters.list."
      }
    ],
    "summary": "Delete a character type. The game removes the actors that use it.",
    "returns": "MT2Action",
    "native_evidence": [
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/character_membership_runtime.inc",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/character_membership_npc_completion.h",
      "adapters/mt2/gameplay/characters/native-evidence.json"
    ],
    "native_result": "table"
  },
  {
    "name": "characters.rename",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2CharacterHandle",
        "description": "Handle of the character type, from characters.list."
      },
      {
        "name": "name",
        "type": "string",
        "description": "New name. It must not exist yet."
      }
    ],
    "summary": "Rename a character type.",
    "returns": "MT2Action",
    "native_evidence": [
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/character_rename_runtime.inc",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/character_rename_codes.h",
      "adapters/mt2/gameplay/characters/native-evidence.json"
    ],
    "native_result": "MT2Character"
  },
  {
    "name": "characters.set_stat",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2CharacterHandle",
        "description": "Handle of the character type, from characters.list."
      },
      {
        "nam)MT2gameplay"
+ R"MT2gameplay(e": "field",
        "type": "\"health\"|\"mana\"|\"rage\"|\"speed\"",
        "description": "Which stat to change."
      },
      {
        "name": "value",
        "type": "number",
        "description": "New value, 0 to 1000000."
      }
    ],
    "summary": "Change the health, mana, rage or speed of a character type. Its variants follow.",
    "returns": "MT2Action",
    "native_evidence": [
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/character_rename_runtime.inc",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/typed_action/character_rename_action.h",
      "adapters/mt2/gameplay/characters/native-evidence.json"
    ],
    "native_result": "MT2CharacterStats"
  },
  {
    "name": "characters.set_appearance",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2CharacterHandle",
        "description": "Handle of the character type, from characters.list."
      },
      {
        "name": "record",
        "type": "MT2CostumeRecord",
        "description": "The record from characters.appearance with your changes."
      }
    ],
    "summary": "Replace the whole costume of a character type.",
    "returns": "MT2Action",
    "native_evidence": [
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/costume_native_view.h",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/costume_edit_runtime.inc",
      "adapters/mt2/gameplay/characters/native-evidence.json"
    ],
    "native_result": "MT2CostumeRecord"
  },
  {
    "name": "characters.set_weapon_category",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2CharacterHandle",
        "description": "Handle of the character type, from characters.list."
      },
      {
        "name": "category",
        "type": "string",
        "description": "Name of the weapon category, as in characters.appearance."
      },
      {
        "name": "enabled",
        "type": "boolean",
        "description": "true allows it, false forbids it."
      }
    ],
    "summary": "Allow or forbid a kind of weapon for a character type.",
    "returns": "MT2Action",
    "native_evidence": [
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/costume_edit_runtime.inc",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/costume_weapon_read.h",
      "adapters/mt2/gameplay/characters/native-evidence.json"
    ],
    "native_result": "string[]"
  },
  {
    "name": "characters.create_ability",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2CharacterHandle",
        "description": "Handle of the character type, from characters.list."
      },
      {
        "name": "level",
        "type": "integer",
        "description": "Level of the ability, 1 to 100. Use 1 for bosses.",
        "optional": true,
        "default": 1
      }
    ],
    "summary": "Give a character type a new ability.",
    "returns": "MT2Action",
    "native_evidence": [
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/ability_membership_runtime.inc",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/ability_receiver_cleanup.h",
      "adapters/mt2/gameplay/characters/native-evidence.json"
    ],
    "native_result": "MT2CharacterAbility[]"
  },
  {
    "name": "characters.copy_ability",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2CharacterHandle",
        "description": "Handle of the character type, from characters.list."
      },
      {
        "name": "ability",
        "type": "MT2AbilityHandle",
        "description": "Handle of the ability, from characters.abilities."
      },
      {
        "name": "level",
        "type": "integer",
        "description": "Level of the ability, 1 to 100.",
        "optional": true,
        "default": 1
      }
    ],
    "summary": "Copy an ability, also from one character type to another. The copy is not on the ability bar yet, use dock_ability for that.",
    "returns": "MT2Action",
    "native)MT2gameplay"
+ R"MT2gameplay(_evidence": [
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/ability_membership_runtime.inc",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/ability_receiver_cleanup.h",
      "adapters/mt2/gameplay/characters/native-evidence.json"
    ],
    "native_result": "MT2CharacterAbility[]"
  },
  {
    "name": "characters.remove_ability",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2CharacterHandle",
        "description": "Handle of the character type, from characters.list."
      },
      {
        "name": "ability",
        "type": "MT2AbilityHandle",
        "description": "Handle of the ability, from characters.abilities."
      }
    ],
    "summary": "Remove an ability from a character type.",
    "returns": "MT2Action",
    "native_evidence": [
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/ability_membership_runtime.inc",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/ability_receiver_cleanup.h",
      "adapters/mt2/gameplay/characters/native-evidence.json"
    ],
    "native_result": "MT2CharacterAbility[]"
  },
  {
    "name": "characters.dock_ability",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2CharacterHandle",
        "description": "Handle of the character type, from characters.list."
      },
      {
        "name": "ability",
        "type": "MT2AbilityHandle",
        "description": "Handle of the ability, from characters.abilities."
      },
      {
        "name": "level",
        "type": "integer",
        "description": "Level of the ability, 1 to 100."
      },
      {
        "name": "display_slot",
        "type": "integer",
        "description": "Slot on the ability bar, 0 to 11. -1 takes it off the bar."
      }
    ],
    "summary": "Put an ability on the ability bar and set the level it unlocks at.",
    "returns": "MT2Action",
    "native_evidence": [
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/ability_membership_runtime.inc",
      "adapters/mt2/gameplay/characters/native-evidence.json"
    ],
    "native_result": "MT2CharacterAbility[]"
  },
  {
    "name": "characters.set_ability",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2CharacterHandle",
        "description": "Handle of the character type, from characters.list."
      },
      {
        "name": "ability",
        "type": "MT2AbilityHandle",
        "description": "Handle of the ability, from characters.abilities."
      },
      {
        "name": "record",
        "type": "MT2AbilityRecord",
        "description": "The record from characters.abilities with your changes. Keep at least one effect."
      }
    ],
    "summary": "Change an ability's texts, costs, effects, colors, timing and level.",
    "returns": "MT2Action",
    "native_evidence": [
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/ability_edit_runtime.inc",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/typed_action/ability_edit_action.h",
      "adapters/mt2/gameplay/characters/native-evidence.json"
    ],
    "native_result": "MT2AbilityRecord"
  },
  {
    "name": "characters.import",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2CharacterHandle",
        "description": "Handle of the character type, from characters.list."
      },
      {
        "name": "compressed_record",
        "type": "string",
        "description": "The compressed character data from the PNG as lowercase hex, 30000 bytes at most before encoding."
      }
    ],
    "summary": "Import a character from the data inside a character card PNG.",
    "returns": "MT2Action",
    "native_evidence": [
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/character_import_runtime.inc",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/character_import_native.cpp",
      "MMORPGTycoon2-Multiplayer@8a13602/src/game/character_import_payload.h",
      "adapters/mt2/gameplay/characters/native-evi)MT2gameplay"
+ R"MT2gameplay(dence.json"
    ],
    "native_result": "table"
  },
  {
    "name": "dungeons.list",
    "kind": "query",
    "parameters": [],
    "summary": "List the dungeons in the world.",
    "returns": "table",
    "native_evidence": [
      "Multiplayer/src/game/dungeon_scene_roster.h"
    ]
  },
  {
    "name": "dungeons.get",
    "kind": "query",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2Handle",
        "description": "Handle of the dungeon, from dungeons.list."
      }
    ],
    "summary": "Read a dungeon's instance count, sound and lighting.",
    "returns": "MT2DungeonState",
    "native_evidence": [
      "Multiplayer/src/game/dungeon_config_reader.h",
      "Multiplayer/src/game/dungeon_light_runtime.inc",
      "Multiplayer/src/game/dungeon_sound_runtime.inc"
    ]
  },
  {
    "name": "dungeons.layout",
    "kind": "query",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2Handle",
        "description": "Handle of the dungeon, from dungeons.list."
      }
    ],
    "summary": "Read which cells of a dungeon are open, with their theme and colors.",
    "returns": "MT2DungeonLayout",
    "native_evidence": [
      "Multiplayer/src/game/dungeon_layout_reader.h"
    ]
  },
  {
    "name": "dungeons.erase_paint",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2Handle",
        "description": "Handle of the dungeon, from dungeons.list."
      },
      {
        "name": "paths",
        "type": "table",
        "description": "List of polygons with at least three points {x, z} each, as whole numbers in the game's clipping units."
      }
    ],
    "summary": "Erase floor paint from an area of a dungeon.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer/src/game/native_polyshape.h",
      "Multiplayer/src/game/dungeon_input_calls.h",
      "Multiplayer/src/game/dungeon_input_port.inc",
      "Multiplayer/src/game/dungeon_input_native.h"
    ],
    "native_result": "table"
  },
  {
    "name": "dungeons.paint",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2Handle",
        "description": "Handle of the dungeon, from dungeons.list."
      },
      {
        "name": "paths",
        "type": "table",
        "description": "List of polygons with at least three points {x, z} each, as whole numbers in the game's clipping units."
      },
      {
        "name": "fill_records",
        "type": "table",
        "description": "The paint as mmoFill rows {parentIndex, childIndex, {type, bits, text}, tokens}, breadth first. The root has parent -1, token types are 0 to 4, float tokens carry their uint32 bits."
      }
    ],
    "summary": "Paint an area of a dungeon floor.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer/src/game/dungeon_fill_record.h",
      "Multiplayer/src/game/dungeon_fill_native.cpp",
      "Multiplayer/src/game/subscriber_lifecycle/record_decode.cpp",
      "Multiplayer/src/game/subscriber_lifecycle/record_graph.cpp",
      "Multiplayer/src/game/dungeon_input_calls.h",
      "Multiplayer/src/game/dungeon_input_port.inc",
      "Multiplayer/src/game/dungeon_input_native.h"
    ],
    "native_result": "table"
  },
  {
    "name": "dungeons.instances",
    "kind": "query",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2Handle",
        "description": "Handle of the dungeon, from dungeons.list."
      }
    ],
    "summary": "List a dungeon's running copies and whether players have started them.",
    "returns": "MT2DungeonInstance[]",
    "native_evidence": [
      "Multiplayer/src/game/dungeon_config_reader.h",
      "Multiplayer/src/game/dungeon_scene_roster.h"
    ]
  },
  {
    "name": "dungeons.gizmos",
    "kind": "query",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2Handle",
        "description": "Handle of the dungeon, from dungeons.list."
      },
      {
)MT2gameplay"
+ R"MT2gameplay(        "name": "instance",
        "type": "integer",
        "description": "Index from dungeons.instances. Leave it out for the dungeon template that the player edits.",
        "optional": true
      }
    ],
    "summary": "List the doors, keys, treasures and other gizmos in a dungeon.",
    "returns": "MT2DungeonGizmo[]",
    "native_evidence": [
      "Multiplayer/src/game/dungeon_gizmo_reader.h"
    ]
  },
  {
    "name": "dungeons.monsters",
    "kind": "query",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2Handle",
        "description": "Handle of the dungeon, from dungeons.list."
      },
      {
        "name": "instance",
        "type": "integer",
        "description": "Index from dungeons.instances. Leave it out for the dungeon template that the player edits.",
        "optional": true
      }
    ],
    "summary": "List the monsters in a dungeon with their rank, level and position.",
    "returns": "table",
    "native_evidence": [
      "Multiplayer/src/game/monster_zone_read.h",
      "Multiplayer/src/game/dungeon_authored_sample.inc"
    ]
  },
  {
    "name": "dungeons.spawn_monster",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2Handle",
        "description": "Handle of the dungeon, from dungeons.list."
      },
      {
        "name": "character",
        "type": "MT2CharacterHandle",
        "description": "Handle of a monster type (kind 1), from characters.list."
      },
      {
        "name": "rank",
        "type": "integer",
        "description": "0 normal, 1 elite, 2 dungeon boss."
      },
      {
        "name": "level",
        "type": "integer",
        "description": "Level, 1 or higher."
      },
      {
        "name": "position",
        "type": "number[]",
        "description": "Position {x, y, z} inside the dungeon."
      },
      {
        "name": "rotation",
        "type": "number[]",
        "description": "Rotation {x, y, z, w}.",
        "optional": true,
        "default": [
          0,
          0,
          0,
          1
        ]
      },
      {
        "name": "instance",
        "type": "integer",
        "description": "Index from dungeons.instances. Leave it out for the dungeon template that the player edits.",
        "optional": true
      }
    ],
    "summary": "Place a monster in a dungeon.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer/src/game/dungeon_input_calls.h",
      "Multiplayer/src/game/dungeon_input_port.inc",
      "Multiplayer/src/game/dungeon_input_action_calls.h",
      "Multiplayer/src/game/monster_zone_read.h",
      "Multiplayer/src/game/character_definition_identity.h"
    ],
    "native_result": "table"
  },
  {
    "name": "dungeons.set_gizmo_runtime",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2Handle",
        "description": "Handle of the dungeon, from dungeons.list."
      },
      {
        "name": "gizmo",
        "type": "MT2Handle",
        "description": "Handle of the gizmo, from dungeons.gizmos."
      },
      {
        "name": "state",
        "type": "MT2DungeonGizmoRuntime",
        "description": "Table with triggered, state, immediate, on_map or several of them."
      },
      {
        "name": "instance",
        "type": "integer",
        "description": "Index from dungeons.instances. Leave it out for the dungeon template that the player edits.",
        "optional": true
      }
    ],
    "summary": "Set a gizmo's live state directly. Nothing reacts to the change, use set_gizmo_state if the door should really open.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer/src/game/dungeon_gizmo_live_native.inc",
      "Multiplayer/src/game/dungeon_gizmo_live_read.h",
      "Multiplayer/src/game/dungeon_gizmo_live_state.h"
    ],
    "native_result": "table"
  },
  {
    "name": "dungeons.set_gizmo_contents",
    "kind": "action",
    "parameters": [)MT2gameplay"
+ R"MT2gameplay(
      {
        "name": "handle",
        "type": "MT2Handle",
        "description": "Handle of the dungeon, from dungeons.list."
      },
      {
        "name": "gizmo",
        "type": "MT2Handle",
        "description": "Handle of a container, from dungeons.gizmos."
      },
      {
        "name": "contents",
        "type": "MT2DungeonGizmoContents",
        "description": "Table with gold, loot, vendor_trash, keys, boss_keys or several of them."
      },
      {
        "name": "instance",
        "type": "integer",
        "description": "Index from dungeons.instances. Leave it out for the dungeon template that the player edits.",
        "optional": true
      }
    ],
    "summary": "Set how much gold, loot and how many keys a container holds, 0 to 5 each.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer/src/game/dungeon_gizmo_reader.h",
      "Multiplayer/src/game/dungeon_gizmo_record.h",
      "Multiplayer/src/game/typed_action/dungeon_gizmo_action.h",
      "Multiplayer/src/game/dungeon_gizmo_live_native.inc"
    ],
    "native_result": "table"
  },
  {
    "name": "dungeons.rename_gizmo",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2Handle",
        "description": "Handle of the dungeon, from dungeons.list."
      },
      {
        "name": "gizmo",
        "type": "MT2Handle",
        "description": "Handle of the gizmo, from dungeons.gizmos."
      },
      {
        "name": "name",
        "type": "string",
        "description": "New name, 256 bytes at most."
      },
      {
        "name": "instance",
        "type": "integer",
        "description": "Index from dungeons.instances. Leave it out for the dungeon template that the player edits.",
        "optional": true
      }
    ],
    "summary": "Rename a gizmo.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer/src/game/dungeon_gizmo_rename.inc"
    ],
    "native_result": "table"
  },
  {
    "name": "dungeons.move_gizmo",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2Handle",
        "description": "Handle of the dungeon, from dungeons.list."
      },
      {
        "name": "gizmo",
        "type": "MT2Handle",
        "description": "Handle of a gizmo in the dungeon template, from dungeons.gizmos."
      },
      {
        "name": "position",
        "type": "number[]",
        "description": "New position {x, y, z}."
      },
      {
        "name": "rotation",
        "type": "number[]",
        "description": "New rotation {x, y, z, w}. Leave it out to keep the current one.",
        "optional": true
      },
      {
        "name": "scale",
        "type": "number[]",
        "description": "New scale {x, y, z}. Leave it out to keep the current one.",
        "optional": true
      }
    ],
    "summary": "Move, rotate or scale a gizmo in the dungeon template.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer/src/game/dungeon_gizmo_control_port.inc",
      "Multiplayer/src/game/move_kiss/native_calls.cpp",
      "Multiplayer/src/game/dungeon_gizmo_live_codes.h"
    ],
    "native_result": "table"
  },
  {
    "name": "dungeons.destroy_gizmo",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2Handle",
        "description": "Handle of the dungeon, from dungeons.list."
      },
      {
        "name": "gizmo",
        "type": "MT2Handle",
        "description": "Handle of a gizmo in the dungeon template, from dungeons.gizmos."
      }
    ],
    "summary": "Remove a gizmo from the dungeon template.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer/src/game/dungeon_gizmo_control_calls.h",
      "Multiplayer/src/game/dungeon_gizmo_control_port.inc",
      "Multiplayer/src/game/dungeon_gizmo_live_codes.h"
    ],
    "native_result": "table"
  },
  {
    "name": "dungeons.duplicate_gizmo",
    "kind": "action",
)MT2gameplay"
+ R"MT2gameplay(    "parameters": [
      {
        "name": "handle",
        "type": "MT2Handle",
        "description": "Handle of the dungeon, from dungeons.list."
      },
      {
        "name": "gizmo",
        "type": "MT2Handle",
        "description": "Handle of a gizmo in the dungeon template, from dungeons.gizmos."
      },
      {
        "name": "position",
        "type": "number[]",
        "description": "New position {x, y, z}."
      },
      {
        "name": "rotation",
        "type": "number[]",
        "description": "New rotation {x, y, z, w}. Leave it out to keep the current one.",
        "optional": true
      },
      {
        "name": "scale",
        "type": "number[]",
        "description": "New scale {x, y, z}. Leave it out to keep the current one.",
        "optional": true
      }
    ],
    "summary": "Buy a copy of a gizmo in the dungeon template.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer/src/game/dungeon_gizmo_control_port.inc",
      "Multiplayer/src/game/duplicate_calls.h",
      "Multiplayer/src/game/dungeon_gizmo_live_codes.h"
    ],
    "native_result": "table"
  },
  {
    "name": "dungeons.place_gizmo",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2Handle",
        "description": "Handle of the dungeon, from dungeons.list."
      },
      {
        "name": "tool",
        "type": "string",
        "description": "\"door\", \"key\" or \"treasure\"."
      },
      {
        "name": "type",
        "type": "string",
        "description": "Type of the gizmo, as in dungeons.gizmos."
      },
      {
        "name": "position",
        "type": "number[]",
        "description": "Position {x, y, z}."
      },
      {
        "name": "variant",
        "type": "string",
        "description": "Variant of the gizmo, as in dungeons.gizmos.",
        "optional": true,
        "default": ""
      },
      {
        "name": "rotation",
        "type": "number[]",
        "description": "Rotation {x, y, z, w}.",
        "optional": true,
        "default": [
          0,
          0,
          0,
          1
        ]
      },
      {
        "name": "scale",
        "type": "number[]",
        "description": "Scale {x, y, z}.",
        "optional": true,
        "default": [
          1,
          1,
          1
        ]
      }
    ],
    "summary": "Buy and place a door, key or treasure in the dungeon template.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer/src/game/dungeon_input_calls.h",
      "Multiplayer/src/game/dungeon_input_native.h",
      "Multiplayer/src/game/dungeon_input_port.inc",
      "Multiplayer/src/game/dungeon_input_action_calls.h",
      "Multiplayer/src/game/duplicate_calls.h"
    ],
    "native_result": "table"
  },
  {
    "name": "dungeons.buildings",
    "kind": "query",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2Handle",
        "description": "Handle of the dungeon, from dungeons.list."
      },
      {
        "name": "instance",
        "type": "integer",
        "description": "Index from dungeons.instances. Leave it out for the dungeon template that the player edits.",
        "optional": true
      }
    ],
    "summary": "List the buildings and portals inside a dungeon.",
    "returns": "MT2DungeonBuilding[]",
    "native_evidence": [
      "Multiplayer/src/game/dungeon_scene_roster.h",
      "Multiplayer/src/game/dungeon_building_children.h"
    ]
  },
  {
    "name": "dungeons.place_building",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2Handle",
        "description": "Handle of the dungeon, from dungeons.list."
      },
      {
        "name": "type",
        "type": "string",
        "description": "Building type, for example DungeonPortal. DungeonExterior and Scenery do not work here."
      },
      {
        "name": "variant",
        "type": "string",
        "description": "Var)MT2gameplay"
+ R"MT2gameplay(iant of the building, as in dungeons.buildings."
      },
      {
        "name": "position",
        "type": "number[]",
        "description": "Position {x, y, z} inside the dungeon."
      },
      {
        "name": "rotation",
        "type": "number[]",
        "description": "Rotation {x, y, z, w}.",
        "optional": true,
        "default": [
          0,
          0,
          0,
          1
        ]
      },
      {
        "name": "scale",
        "type": "number[]",
        "description": "Scale {x, y, z}.",
        "optional": true,
        "default": [
          1,
          1,
          1
        ]
      }
    ],
    "summary": "Place a building or portal in a dungeon. The player must have this dungeon open in the editor.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer/src/game/placement_kiss/native_build.cpp",
      "Multiplayer/src/game/placement_kiss/native_family.cpp",
      "Multiplayer/src/game/placement_kiss/effect_cleanup.h",
      "Multiplayer/src/game/dungeon_build_tasks.inc",
      "Multiplayer/src/game/dungeon_building_identity.inc"
    ],
    "native_result": "table"
  },
  {
    "name": "dungeons.configure_instances",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2Handle",
        "description": "Handle of the dungeon, from dungeons.list."
      },
      {
        "name": "count",
        "type": "integer",
        "description": "Number of copies, 1 to 10."
      }
    ],
    "summary": "Set how many copies of a dungeon can run at once. The normal price applies.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer/src/game/dungeon_config_runtime.inc",
      "Multiplayer/src/game/dungeon_config_codes.h"
    ],
    "native_result": "table"
  },
  {
    "name": "dungeons.set_atmosphere",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2Handle",
        "description": "Handle of the dungeon, from dungeons.list."
      },
      {
        "name": "atmosphere",
        "type": "integer",
        "description": "Sound 0 to 5, in the order of the game's dungeon sound list."
      }
    ],
    "summary": "Choose the background sound of a dungeon.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer/src/game/dungeon_sound_runtime.inc",
      "Multiplayer/src/game/dungeon_sound_codes.h"
    ],
    "native_result": "table"
  },
  {
    "name": "dungeons.set_lighting",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2Handle",
        "description": "Handle of the dungeon, from dungeons.list."
      },
      {
        "name": "spinners",
        "type": "integer[]",
        "description": "The four number fields of the game's lighting window, in order."
      },
      {
        "name": "sliders",
        "type": "integer[]",
        "description": "The three sliders of the game's lighting window, in order."
      },
      {
        "name": "colors",
        "type": "table",
        "description": "Four colors {r, g, b, a} with values from 0 to 1."
      }
    ],
    "summary": "Set all lighting values of a dungeon at once.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer/src/game/dungeon_light_input.h",
      "Multiplayer/src/game/dungeon_light_runtime.inc",
      "Multiplayer/src/game/dungeon_light_codes.h"
    ],
    "native_result": "table"
  },
  {
    "name": "dungeons.set_palette",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2Handle",
        "description": "Handle of the dungeon, from dungeons.list."
      },
      {
        "name": "colors",
        "type": "table",
        "description": "Four colors {r, g, b, a} with values from 0 to 1."
      },
      {
        "name": "defaults",
        "type": "boolean",
        "description": "true uses the theme's own colors for new cells.",
        "optional": true,
        "de)MT2gameplay"
+ R"MT2gameplay(fault": false
      }
    ],
    "summary": "Set the four colors for new dungeon cells. Existing cells keep their colors.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer/src/game/dungeon_palette_record.h",
      "Multiplayer/src/game/dungeon_palette_runtime.inc",
      "Multiplayer/src/game/dungeon_palette_codes.h"
    ],
    "native_result": "table"
  },
  {
    "name": "dungeons.open_cell",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2Handle",
        "description": "Handle of the dungeon, from dungeons.list."
      },
      {
        "name": "cell",
        "type": "integer",
        "description": "Index of the cell, from dungeons.layout."
      },
      {
        "name": "theme",
        "type": "string",
        "description": "Name of the theme, as in dungeons.layout."
      }
    ],
    "summary": "Dig out a dungeon cell. Nothing happens if it is already open.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer/src/game/dungeon_cells_calls.h",
      "Multiplayer/src/game/dungeon_cells_native.h",
      "Multiplayer/src/game/dungeon_cells_port.inc"
    ],
    "native_result": "table"
  },
  {
    "name": "dungeons.close_cell",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2Handle",
        "description": "Handle of the dungeon, from dungeons.list."
      },
      {
        "name": "cell",
        "type": "integer",
        "description": "Index of the cell, from dungeons.layout."
      }
    ],
    "summary": "Fill in an empty dungeon cell. Nothing happens if it is already closed.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer/src/game/dungeon_cells_calls.h",
      "Multiplayer/src/game/dungeon_cells_native.h",
      "Multiplayer/src/game/dungeon_cells_port.inc"
    ],
    "native_result": "table"
  },
  {
    "name": "dungeons.set_cell_theme",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2Handle",
        "description": "Handle of the dungeon, from dungeons.list."
      },
      {
        "name": "cell",
        "type": "integer",
        "description": "Index of the cell, from dungeons.layout."
      },
      {
        "name": "theme",
        "type": "string",
        "description": "Name of the theme, as in dungeons.layout."
      }
    ],
    "summary": "Change the theme of an open dungeon cell.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer/src/game/dungeon_cells_calls.h",
      "Multiplayer/src/game/dungeon_cells_port.inc"
    ],
    "native_result": "table"
  },
  {
    "name": "dungeons.apply_cell_palette",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2Handle",
        "description": "Handle of the dungeon, from dungeons.list."
      },
      {
        "name": "cell",
        "type": "integer",
        "description": "Index of the cell, from dungeons.layout."
      }
    ],
    "summary": "Color an open dungeon cell with the dungeon's current palette.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer/src/game/dungeon_cells_calls.h",
      "Multiplayer/src/game/dungeon_cells_port.inc"
    ],
    "native_result": "table"
  },
  {
    "name": "dungeons.make_instance",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2Handle",
        "description": "Handle of the dungeon, from dungeons.list."
      }
    ],
    "summary": "Start one more copy of a dungeon.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer/src/game/dungeon_instance_native.cpp",
      "Multiplayer/src/game/dungeon_instance_native_codes.h"
    ],
    "native_result": "table"
  },
  {
    "name": "dungeons.destroy_instance",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2Handle",
        "description": "Handle of th)MT2gameplay"
+ R"MT2gameplay(e dungeon, from dungeons.list."
      },
      {
        "name": "instance",
        "type": "integer",
        "description": "The index field from dungeons.instances, not the position in the list."
      }
    ],
    "summary": "Delete a running copy of a dungeon.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer/src/game/dungeon_instance_native.cpp",
      "Multiplayer/src/game/dungeon_instance_native_guard.h"
    ],
    "native_result": "table"
  },
  {
    "name": "dungeons.reset_instance",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2Handle",
        "description": "Handle of the dungeon, from dungeons.list."
      },
      {
        "name": "instance",
        "type": "integer",
        "description": "The index field from dungeons.instances, not the position in the list."
      }
    ],
    "summary": "Reset a dungeon copy so that players can start it again.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer/src/game/dungeon_instance_native.cpp",
      "Multiplayer/src/game/dungeon_instance_native_codes.h"
    ],
    "native_result": "table"
  },
  {
    "name": "dungeons.force_reset_instance",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2Handle",
        "description": "Handle of the dungeon, from dungeons.list."
      },
      {
        "name": "instance",
        "type": "integer",
        "description": "The index field from dungeons.instances, not the position in the list."
      }
    ],
    "summary": "Reset a dungeon copy with the game's forced reset.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer/src/game/dungeon_instance_native.cpp",
      "Multiplayer/src/game/dungeon_instance_native_codes.h"
    ],
    "native_result": "table"
  },
  {
    "name": "dungeons.set_gizmo_state",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2Handle",
        "description": "Handle of the dungeon, from dungeons.list."
      },
      {
        "name": "gizmo",
        "type": "MT2Handle",
        "description": "Handle of the gizmo, from dungeons.gizmos."
      },
      {
        "name": "state",
        "type": "integer",
        "description": "State 1 to 3. For anything but doors, 1 triggers and 3 resets."
      },
      {
        "name": "instance",
        "type": "integer",
        "description": "Index from dungeons.instances. Leave it out for the dungeon template that the player edits.",
        "optional": true
      }
    ],
    "summary": "Trigger, unlock or reset a gizmo as the game does, with animation and effects. The player must have this dungeon scene open.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer/src/game/dungeon_gizmo_runtime.inc",
      "Multiplayer/src/game/dungeon_gizmo_record.h",
      "Multiplayer/src/game/dungeon_gizmo_live_codes.h",
      "Multiplayer/src/game/typed_action/dungeon_gizmo_action.h"
    ],
    "native_result": "table"
  },
  {
    "name": "dungeons.move_building",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2Handle",
        "description": "Handle of the dungeon, from dungeons.list."
      },
      {
        "name": "building",
        "type": "MT2Handle",
        "description": "Handle of a building in the dungeon template, from dungeons.buildings."
      },
      {
        "name": "position",
        "type": "number[]",
        "description": "New position {x, y, z} inside the dungeon."
      },
      {
        "name": "rotation",
        "type": "number[]",
        "description": "New rotation {x, y, z, w}. Leave it out to keep the current one.",
        "optional": true
      },
      {
        "name": "scale",
        "type": "number[]",
        "description": "New scale {x, y, z}. Leave it out to keep the current one.",
        "optional": true
      }
    ],
    "summary": "Move a )MT2gameplay"
+ R"MT2gameplay(building or portal in a dungeon. The player must have this dungeon open in the editor.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer/src/game/dungeon_building_engine.inc",
      "Multiplayer/src/game/dungeon_building_identity.inc",
      "Multiplayer/src/game/dungeon_building_graph.h",
      "Multiplayer/src/game/move_kiss/native_calls.cpp",
      "Multiplayer/src/game/ui_remove/diagnostic/ui_diagnostic.cpp",
      "Multiplayer/src/game/duplicate_port.inc",
      "Multiplayer/src/game/duplicate_calls.h",
      "Multiplayer/src/game/duplicate_codeguards.h"
    ],
    "native_result": "table"
  },
  {
    "name": "dungeons.destroy_building",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2Handle",
        "description": "Handle of the dungeon, from dungeons.list."
      },
      {
        "name": "building",
        "type": "MT2Handle",
        "description": "Handle of a building in the dungeon template, from dungeons.buildings."
      }
    ],
    "summary": "Remove a building or portal from a dungeon. The player must have this dungeon open in the editor.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer/src/game/dungeon_building_engine.inc",
      "Multiplayer/src/game/dungeon_building_identity.inc",
      "Multiplayer/src/game/dungeon_building_graph.h",
      "Multiplayer/src/game/move_kiss/native_calls.cpp",
      "Multiplayer/src/game/ui_remove/diagnostic/ui_diagnostic.cpp",
      "Multiplayer/src/game/duplicate_port.inc",
      "Multiplayer/src/game/duplicate_calls.h",
      "Multiplayer/src/game/duplicate_codeguards.h"
    ],
    "native_result": "table"
  },
  {
    "name": "dungeons.duplicate_building",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2Handle",
        "description": "Handle of the dungeon, from dungeons.list."
      },
      {
        "name": "building",
        "type": "MT2Handle",
        "description": "Handle of a building in the dungeon template, from dungeons.buildings."
      },
      {
        "name": "position",
        "type": "number[]",
        "description": "New position {x, y, z} inside the dungeon."
      },
      {
        "name": "rotation",
        "type": "number[]",
        "description": "New rotation {x, y, z, w}. Leave it out to keep the current one.",
        "optional": true
      },
      {
        "name": "scale",
        "type": "number[]",
        "description": "New scale {x, y, z}. Leave it out to keep the current one.",
        "optional": true
      }
    ],
    "summary": "Buy a copy of a building or portal in a dungeon. The player must have this dungeon open in the editor.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer/src/game/dungeon_building_engine.inc",
      "Multiplayer/src/game/dungeon_building_identity.inc",
      "Multiplayer/src/game/dungeon_building_graph.h",
      "Multiplayer/src/game/move_kiss/native_calls.cpp",
      "Multiplayer/src/game/ui_remove/diagnostic/ui_diagnostic.cpp",
      "Multiplayer/src/game/duplicate_port.inc",
      "Multiplayer/src/game/duplicate_calls.h",
      "Multiplayer/src/game/duplicate_codeguards.h"
    ],
    "native_result": "table"
  },
  {
    "name": "management.fees",
    "kind": "query",
    "parameters": [],
    "summary": "Read the purchase price and the monthly subscription price.",
    "returns": "MT2ManagementFees",
    "native_evidence": [
      "Multiplayer commit 8a13602: src/game/management_runtime.cpp"
    ]
  },
  {
    "name": "management.loans",
    "kind": "query",
    "parameters": [],
    "summary": "Read the running loans and the offers the player can take.",
    "returns": "MT2ManagementLoans",
    "native_evidence": [
      "Multiplayer commit 8a13602: src/game/management_runtime.cpp"
    ]
  },
  {
    "name": "management.staff",
    "kind": "query",
    "parameters": [],
    "summary": "Read which Game Masters are employed and b)MT2gameplay"
+ R"MT2gameplay(usy.",
    "returns": "MT2ManagementStaff",
    "native_evidence": [
      "Multiplayer commit 8a13602: src/game/management_runtime.cpp"
    ]
  },
  {
    "name": "management.statistics",
    "kind": "query",
    "parameters": [],
    "summary": "Read the ten game statistics and the development points left to spend.",
    "returns": "MT2ManagementStatistics",
    "native_evidence": [
      "Multiplayer commit 8a13602: src/game/management_runtime.cpp"
    ]
  },
  {
    "name": "management.release",
    "kind": "query",
    "parameters": [],
    "summary": "Read the current version number and the planned release.",
    "returns": "MT2ManagementRelease",
    "native_evidence": [
      "Multiplayer commit 8a13602: src/game/management_runtime.cpp"
    ]
  },
  {
    "name": "management.policies",
    "kind": "query",
    "parameters": [],
    "summary": "Read the Game Master rules for chat and cheating.",
    "returns": "MT2ManagementPolicy[]",
    "native_evidence": [
      "Multiplayer commit 8a13602: src/game/management_runtime.cpp"
    ]
  },
  {
    "name": "management.rules",
    "kind": "query",
    "parameters": [],
    "summary": "Read the XP, respawn, PvP and party rules.",
    "returns": "MT2ManagementRules",
    "native_evidence": [
      "Multiplayer commit 8a13602: src/game/management_runtime.cpp"
    ]
  },
  {
    "name": "management.campaigns",
    "kind": "query",
    "parameters": [],
    "summary": "Read running ad campaigns, awards, buzz and the daily campaign prices.",
    "returns": "MT2ManagementCampaigns",
    "native_evidence": [
      "Multiplayer commit 8a13602: src/game/management_runtime.cpp"
    ]
  },
  {
    "name": "management.services",
    "kind": "query",
    "parameters": [
      {
        "name": "building",
        "type": "MT2Handle",
        "description": "Handle of the building, from objects.list or objects.selected."
      }
    ],
    "summary": "List the services a building offers with their prices.",
    "returns": "MT2ManagementService[]",
    "native_evidence": [
      "Multiplayer commit 8a13602: src/game/management_services.inc"
    ]
  },
  {
    "name": "management.release_cycle",
    "kind": "query",
    "parameters": [],
    "summary": "Read which release phase the game is in and the free points.",
    "returns": "MT2ManagementReleaseCycle",
    "native_evidence": [
      "Multiplayer commit 8a13602: src/game/release_cycle_runtime.inc"
    ]
  },
  {
    "name": "management.set_purchase_fee",
    "kind": "action",
    "parameters": [
      {
        "name": "value",
        "type": "integer",
        "description": "New value, 0 or higher."
      }
    ],
    "summary": "Set the purchase price of the player's MMO.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer commit 8a13602: src/game/ui_price_runtime.cpp"
    ],
    "native_result": "table"
  },
  {
    "name": "management.set_subscription_fee",
    "kind": "action",
    "parameters": [
      {
        "name": "value",
        "type": "integer",
        "description": "New value, 0 or higher."
      }
    ],
    "summary": "Set the monthly subscription price.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer commit 8a13602: src/game/ui_price_runtime.cpp"
    ],
    "native_result": "table"
  },
  {
    "name": "management.allocate_release_funds",
    "kind": "action",
    "parameters": [
      {
        "name": "value",
        "type": "integer",
        "description": "New value, 0 or higher."
      }
    ],
    "summary": "Set the money reserved for the next release. The difference is charged or paid back.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer commit 8a13602: src/game/management_runtime.cpp"
    ],
    "native_result": "table"
  },
  {
    "name": "management.set_respawn_seconds",
    "kind": "action",
    "parameters": [
      {
        "name": "value",
        "type": "integer",
        "description": "New value, 0 or higher."
      })MT2gameplay"
+ R"MT2gameplay(
    ],
    "summary": "Set how many seconds subscribers wait before they respawn.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer commit 8a13602: src/game/game_rules_native.cpp"
    ],
    "native_result": "table"
  },
  {
    "name": "management.hire_gm",
    "kind": "action",
    "parameters": [],
    "summary": "Hire a Game Master.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer commit 8a13602: src/game/management_runtime.cpp"
    ],
    "native_result": "table"
  },
  {
    "name": "management.fire_gm",
    "kind": "action",
    "parameters": [],
    "summary": "Fire a Game Master.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer commit 8a13602: src/game/management_runtime.cpp"
    ],
    "native_result": "table"
  },
  {
    "name": "management.take_loan",
    "kind": "action",
    "parameters": [
      {
        "name": "key",
        "type": "string",
        "description": "The key from management.loans."
      }
    ],
    "summary": "Take one of the offered loans.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer commit 8a13602: src/game/management_runtime.cpp"
    ],
    "native_result": "table"
  },
  {
    "name": "management.repay_loan",
    "kind": "action",
    "parameters": [
      {
        "name": "key",
        "type": "string",
        "description": "The key from management.loans."
      }
    ],
    "summary": "Pay back a running loan.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer commit 8a13602: src/game/management_runtime.cpp"
    ],
    "native_result": "table"
  },
  {
    "name": "management.purchase_statistic",
    "kind": "action",
    "parameters": [
      {
        "name": "index",
        "type": "integer",
        "description": "Statistic 0 to 9, in the order of management.statistics."
      }
    ],
    "summary": "Buy the next level of a game statistic.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer commit 8a13602: src/game/management_runtime.cpp"
    ],
    "native_result": "table"
  },
  {
    "name": "management.spend_statistics",
    "kind": "action",
    "parameters": [
      {
        "name": "values",
        "type": "integer[]",
        "description": "Ten numbers, the points for each statistic in the order of management.statistics."
      }
    ],
    "summary": "Spend development points on several statistics at once.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer commit 8a13602: src/game/management_runtime.cpp"
    ],
    "native_result": "table"
  },
  {
    "name": "management.set_policy",
    "kind": "action",
    "parameters": [
      {
        "name": "policy",
        "type": "integer",
        "description": "0 for chat, 1 for cheating."
      },
      {
        "name": "field",
        "type": "string",
        "description": "enabled, watchSeconds, checkLog, isBannable, banFavorites, banInfluencers or warnsBeforeBan."
      },
      {
        "name": "value",
        "type": "boolean|integer",
        "description": "true or false. A number for watchSeconds (0 to 3600) and warnsBeforeBan (0 to 30)."
      }
    ],
    "summary": "Change one Game Master rule for chat or cheating.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer commit 8a13602: src/game/gm_policy_native.cpp"
    ],
    "native_result": "table"
  },
  {
    "name": "management.set_respawn_delay",
    "kind": "action",
    "parameters": [
      {
        "name": "value",
        "type": "boolean",
        "description": "true turns it on, false turns it off."
      }
    ],
    "summary": "Turn the respawn wait for subscribers on or off.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer commit 8a13602: src/game/game_rules_native.cpp"
    ],
    "native_result": "table"
  },
  {
    "name": "management.set_xp",
    "kind": "action",
    "parameters": [
      {
        "name": "valu)MT2gameplay"
+ R"MT2gameplay(es",
        "type": "integer[]",
        "description": "Thirteen numbers in the order of the xp list from management.rules, without its hidden first entry."
      }
    ],
    "summary": "Set all XP rules at once.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer commit 8a13602: src/game/game_rules_native.cpp"
    ],
    "native_result": "table"
  },
  {
    "name": "management.set_feature",
    "kind": "action",
    "parameters": [
      {
        "name": "index",
        "type": "integer",
        "description": "0 for PvP duels, 1 for parties."
      },
      {
        "name": "enabled",
        "type": "boolean",
        "description": "true turns it on, false turns it off."
      }
    ],
    "summary": "Turn PvP duels or parties on or off, once the player has researched them.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer commit 8a13602: src/game/game_rules_native.cpp"
    ],
    "native_result": "table"
  },
  {
    "name": "management.set_release_type",
    "kind": "action",
    "parameters": [
      {
        "name": "type",
        "type": "integer",
        "description": "1 hotfix, 2 minor, 3 major."
      }
    ],
    "summary": "Choose hotfix, minor or major for the next release. This also sets its version number.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer commit 8a13602: src/game/release_edit_native.cpp"
    ],
    "native_result": "table"
  },
  {
    "name": "management.set_release_title",
    "kind": "action",
    "parameters": [
      {
        "name": "text",
        "type": "string",
        "description": "New text, 50000 bytes at most."
      }
    ],
    "summary": "Set the title of the next release.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer commit 8a13602: src/game/release_edit_native.cpp"
    ],
    "native_result": "table"
  },
  {
    "name": "management.set_release_announcement",
    "kind": "action",
    "parameters": [
      {
        "name": "text",
        "type": "string",
        "description": "New text, 50000 bytes at most."
      }
    ],
    "summary": "Set the announcement text of the next release. An empty text brings the default back.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer commit 8a13602: src/game/release_edit_native.cpp"
    ],
    "native_result": "table"
  },
  {
    "name": "management.set_release_changelog",
    "kind": "action",
    "parameters": [
      {
        "name": "text",
        "type": "string",
        "description": "New text, 50000 bytes at most."
      }
    ],
    "summary": "Set your own changelog for the next release. An empty text brings the default back.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer commit 8a13602: src/game/release_edit_native.cpp"
    ],
    "native_result": "table"
  },
  {
    "name": "management.reset_release_text",
    "kind": "action",
    "parameters": [],
    "summary": "Go back to the game's default announcement and changelog.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer commit 8a13602: src/game/release_edit_native.cpp"
    ],
    "native_result": "table"
  },
  {
    "name": "management.enable_release_custom",
    "kind": "action",
    "parameters": [],
    "summary": "Use the custom announcement and changelog for the next release.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer commit 8a13602: src/game/release_edit_native.cpp"
    ],
    "native_result": "table"
  },
  {
    "name": "management.show_release",
    "kind": "action",
    "parameters": [],
    "summary": "Announce the release if the game allows it. The launch release goes live at once.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer commit 8a13602: src/game/release_cycle_runtime.inc"
    ],
    "native_result": "table"
  },
  {
    "name": "management.begin_release",
    "kind": "action",
    "parameters": [],
    ")MT2gameplay"
+ R"MT2gameplay(summary": "Start the release celebration. A hotfix goes live at once.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer commit 8a13602: src/game/release_cycle_runtime.inc"
    ],
    "native_result": "table"
  },
  {
    "name": "management.abort_release",
    "kind": "action",
    "parameters": [],
    "summary": "Cancel the running release celebration.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer commit 8a13602: src/game/release_cycle_runtime.inc"
    ],
    "native_result": "table"
  },
  {
    "name": "management.skip_release",
    "kind": "action",
    "parameters": [],
    "summary": "Skip the release celebration and publish.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer commit 8a13602: src/game/release_cycle_runtime.inc"
    ],
    "native_result": "table"
  },
  {
    "name": "management.publish_release",
    "kind": "action",
    "parameters": [],
    "summary": "Publish a release that is already announced.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer commit 8a13602: src/game/release_cycle_runtime.inc"
    ],
    "native_result": "table"
  },
  {
    "name": "management.set_service_price",
    "kind": "action",
    "parameters": [
      {
        "name": "building",
        "type": "MT2Handle",
        "description": "Handle of the building, from objects.list or objects.selected."
      },
      {
        "name": "ordinal",
        "type": "integer",
        "description": "The ordinal field from management.services."
      },
      {
        "name": "currency",
        "type": "integer",
        "description": "Currency 0 or 1, as in management.services."
      },
      {
        "name": "value",
        "type": "integer",
        "description": "New value, 0 or higher."
      }
    ],
    "summary": "Set the price of a building's service. Buildings that share this price change too.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer commit 8a13602: src/game/management_services.inc"
    ],
    "native_result": "table"
  },
  {
    "name": "management.set_service_sync",
    "kind": "action",
    "parameters": [
      {
        "name": "building",
        "type": "MT2Handle",
        "description": "Handle of the building, from objects.list or objects.selected."
      },
      {
        "name": "ordinal",
        "type": "integer",
        "description": "The ordinal field from management.services."
      },
      {
        "name": "value",
        "type": "boolean",
        "description": "true turns it on, false turns it off."
      }
    ],
    "summary": "Choose whether a service shares its price with other buildings.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer commit 8a13602: src/game/management_services.inc"
    ],
    "native_result": "table"
  },
  {
    "name": "management.start_campaign",
    "kind": "action",
    "parameters": [
      {
        "name": "type",
        "type": "integer",
        "description": "0 magazine ad, 1 website ad, 2 game exhibition, 3 free game vouchers, 4 positive streamer, 5 negative streamer, 6 launch, 7 major release, 8 minor release."
      }
    ],
    "summary": "Pay for a seven-day ad campaign and start it.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer commit 8a13602: src/game/marketing_authority/native_port.cpp"
    ],
    "native_result": "table"
  },
  {
    "name": "management.abort_campaign",
    "kind": "action",
    "parameters": [
      {
        "name": "type",
        "type": "integer",
        "description": "0 magazine ad, 1 website ad, 2 game exhibition, 3 free game vouchers, 4 positive streamer, 5 negative streamer, 6 launch, 7 major release, 8 minor release."
      }
    ],
    "summary": "Stop a running ad campaign.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer commit 8a13602: src/game/marketing_authority/native_port.cpp"
    ],
    "native_resul)MT2gameplay"
+ R"MT2gameplay(t": "table"
  },
  {
    "name": "management.set_buzz",
    "kind": "action",
    "parameters": [
      {
        "name": "positive",
        "type": "integer",
        "description": "New positive buzz."
      },
      {
        "name": "negative",
        "type": "integer",
        "description": "New negative buzz."
      }
    ],
    "summary": "Set the positive and negative marketing buzz.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer commit 8a13602: src/game/marketing_authority/native_port.cpp"
    ],
    "native_result": "table"
  },
  {
    "name": "management.purge_expired_awards",
    "kind": "action",
    "parameters": [],
    "summary": "Remove awards that are older than six days.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer commit 8a13602: src/game/marketing_authority/native_port.cpp"
    ],
    "native_result": "table"
  },
  {
    "name": "management.add_award",
    "kind": "action",
    "parameters": [
      {
        "name": "name",
        "type": "string",
        "description": "Name of the award, 256 bytes at most."
      },
      {
        "name": "source",
        "type": "string",
        "description": "Who gives the award, 256 bytes at most."
      },
      {
        "name": "impressions",
        "type": "integer",
        "description": "Number of people who see it, 0 or higher."
      },
      {
        "name": "conversions",
        "type": "integer",
        "description": "Number of new players it brings, 0 or higher."
      },
      {
        "name": "good",
        "type": "boolean",
        "description": "true for a good award, false for a bad one."
      }
    ],
    "summary": "Give the player's MMO an award for today.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer commit 8a13602: src/game/marketing_authority/native_port.cpp"
    ],
    "native_result": "table"
  },
  {
    "name": "management.service",
    "kind": "query",
    "parameters": [
      {
        "name": "building",
        "type": "MT2Handle",
        "description": "Handle of the building that offers the service."
      },
      {
        "name": "handle",
        "type": "MT2Handle",
        "description": "Handle from the matching list function."
      }
    ],
    "summary": "Read one service of a building with its price.",
    "returns": "MT2ManagementService",
    "native_evidence": [
      "Framework gameplay adapter ownership, native registry and bounded snapshot readers"
    ]
  },
  {
    "name": "management.set_fees",
    "kind": "action",
    "parameters": [
      {
        "name": "purchase",
        "type": "integer",
        "description": "Purchase price, 0 or higher."
      },
      {
        "name": "subscription",
        "type": "integer",
        "description": "Monthly subscription price, 0 or higher."
      }
    ],
    "summary": "Set the purchase price and the subscription price together.",
    "returns": "MT2Action",
    "native_evidence": [
      "Framework gameplay adapter ownership, native registry and bounded snapshot readers"
    ],
    "native_result": "MT2ManagementFeeChange"
  },
  {
    "name": "modular.get_layout",
    "kind": "query",
    "parameters": [
      {
        "name": "building",
        "type": "MT2Handle",
        "description": "Handle of the modular building, from objects.list or objects.selected."
      }
    ],
    "summary": "Read the full block layout of a modular building.",
    "returns": "MT2ModularLayout",
    "native_evidence": [
      "src/game/modular_calls.h",
      "src/game/modular_transaction.h",
      "src/game/modular_layout_graph.h",
      "src/game/modular_identity.h",
      "src/game/modular_code.h",
      "src/game/subscriber_lifecycle/record_graph.cpp",
      "src/game/building_history_slice/native_bridge.cpp"
    ]
  },
  {
    "name": "modular.history",
    "kind": "query",
    "parameters": [],
    "summary": "List your modular edits that can still be undone or redone.)MT2gameplay"
+ R"MT2gameplay(",
    "returns": "MT2ModularHistory[]",
    "native_evidence": [
      "src/game/modular_calls.h",
      "src/game/modular_transaction.h",
      "src/game/modular_layout_graph.h",
      "src/game/modular_identity.h",
      "src/game/modular_code.h",
      "src/game/subscriber_lifecycle/record_graph.cpp",
      "src/game/building_history_slice/native_bridge.cpp"
    ]
  },
  {
    "name": "modular.add_block",
    "kind": "action",
    "parameters": [
      {
        "name": "building",
        "type": "MT2Handle",
        "description": "Handle of the modular building, from objects.list or objects.selected."
      },
      {
        "name": "position",
        "type": "number[]",
        "description": "Position {x, y, z} in the world."
      }
    ],
    "summary": "Add a block to a modular building.",
    "returns": "MT2Action",
    "native_evidence": [
      "src/game/modular_calls.h",
      "src/game/modular_transaction.h",
      "src/game/modular_layout_graph.h",
      "src/game/modular_identity.h",
      "src/game/modular_code.h",
      "src/game/subscriber_lifecycle/record_graph.cpp",
      "src/game/building_history_slice/native_bridge.cpp"
    ],
    "native_result": "MT2ModularEditResult"
  },
  {
    "name": "modular.remove_block",
    "kind": "action",
    "parameters": [
      {
        "name": "building",
        "type": "MT2Handle",
        "description": "Handle of the modular building, from objects.list or objects.selected."
      },
      {
        "name": "position",
        "type": "number[]",
        "description": "Position {x, y, z} in the world."
      }
    ],
    "summary": "Remove a block from a modular building.",
    "returns": "MT2Action",
    "native_evidence": [
      "src/game/modular_calls.h",
      "src/game/modular_transaction.h",
      "src/game/modular_layout_graph.h",
      "src/game/modular_identity.h",
      "src/game/modular_code.h",
      "src/game/subscriber_lifecycle/record_graph.cpp",
      "src/game/building_history_slice/native_bridge.cpp"
    ],
    "native_result": "MT2ModularEditResult"
  },
  {
    "name": "modular.add_entrance",
    "kind": "action",
    "parameters": [
      {
        "name": "building",
        "type": "MT2Handle",
        "description": "Handle of the modular building, from objects.list or objects.selected."
      },
      {
        "name": "position",
        "type": "number[]",
        "description": "Position {x, y, z} in the world."
      }
    ],
    "summary": "Add an entrance to a modular building.",
    "returns": "MT2Action",
    "native_evidence": [
      "src/game/modular_calls.h",
      "src/game/modular_transaction.h",
      "src/game/modular_layout_graph.h",
      "src/game/modular_identity.h",
      "src/game/modular_code.h",
      "src/game/subscriber_lifecycle/record_graph.cpp",
      "src/game/building_history_slice/native_bridge.cpp"
    ],
    "native_result": "MT2ModularEditResult"
  },
  {
    "name": "modular.remove_entrance",
    "kind": "action",
    "parameters": [
      {
        "name": "building",
        "type": "MT2Handle",
        "description": "Handle of the modular building, from objects.list or objects.selected."
      },
      {
        "name": "position",
        "type": "number[]",
        "description": "Position {x, y, z} in the world."
      }
    ],
    "summary": "Remove an entrance from a modular building.",
    "returns": "MT2Action",
    "native_evidence": [
      "src/game/modular_calls.h",
      "src/game/modular_transaction.h",
      "src/game/modular_layout_graph.h",
      "src/game/modular_identity.h",
      "src/game/modular_code.h",
      "src/game/subscriber_lifecycle/record_graph.cpp",
      "src/game/building_history_slice/native_bridge.cpp"
    ],
    "native_result": "MT2ModularEditResult"
  },
  {
    "name": "modular.undo",
    "kind": "action",
    "parameters": [
      {
        "name": "history",
        "type": "string",
        "description": "The history value from the result of your edit.)MT2gameplay"
+ R"MT2gameplay("
      }
    ],
    "summary": "Undo one of your modular edits. It must be the latest change in the game.",
    "returns": "MT2Action",
    "native_evidence": [
      "src/game/modular_calls.h",
      "src/game/modular_transaction.h",
      "src/game/modular_layout_graph.h",
      "src/game/modular_identity.h",
      "src/game/modular_code.h",
      "src/game/subscriber_lifecycle/record_graph.cpp",
      "src/game/building_history_slice/native_bridge.cpp"
    ],
    "native_result": "MT2ModularHistoryResult"
  },
  {
    "name": "modular.redo",
    "kind": "action",
    "parameters": [
      {
        "name": "history",
        "type": "string",
        "description": "The history value from the result of your edit."
      }
    ],
    "summary": "Redo one of your modular edits. It must be the latest undone change in the game.",
    "returns": "MT2Action",
    "native_evidence": [
      "src/game/modular_calls.h",
      "src/game/modular_transaction.h",
      "src/game/modular_layout_graph.h",
      "src/game/modular_identity.h",
      "src/game/modular_code.h",
      "src/game/subscriber_lifecycle/record_graph.cpp",
      "src/game/building_history_slice/native_bridge.cpp"
    ],
    "native_result": "MT2ModularHistoryResult"
  },
  {
    "name": "modular.place_prefab",
    "kind": "action",
    "parameters": [
      {
        "name": "layout",
        "type": "table",
        "description": "The layout table from modular.get_layout."
      },
      {
        "name": "plan",
        "type": "table",
        "description": "The plan table from modular.get_layout."
      },
      {
        "name": "theme",
        "type": "string",
        "description": "Name of the building theme."
      },
      {
        "name": "pose",
        "type": "number[]",
        "description": "Ten numbers: rotation x, y, z, w, position x, y, z and scale x, y, z. The game sets the height."
      },
      {
        "name": "clearance",
        "type": "number[]",
        "description": "Six numbers: the lower and upper corner of the box around the building in which scenery is cleared."
      }
    ],
    "summary": "Buy and place a complete modular building from a saved layout. Scenery in the way is cleared.",
    "returns": "MT2Action",
    "native_evidence": [
      "src/game/modular_calls.h",
      "src/game/modular_transaction.h",
      "src/game/modular_layout_graph.h",
      "src/game/modular_identity.h",
      "src/game/modular_code.h",
      "src/game/subscriber_lifecycle/record_graph.cpp",
      "src/game/building_history_slice/native_bridge.cpp",
      "src/game/modular_port.inc",
      "src/game/modular_graph.inc",
      "src/game/modular_dependencies.inc",
      "src/game/duplicate_service_history.h",
      "src/game/duplicate_quest_history.h"
    ],
    "native_result": "MT2ModularPrefabResult"
  },
  {
    "name": "walls.place_curve",
    "kind": "action",
    "parameters": [
      {
        "name": "curve",
        "type": "MT2WallCurve",
        "description": "Table with region, type, node_type, name and the points {x, y, z} in order."
      }
    ],
    "summary": "Buy and build a curved wall through 2 to 11 points.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer/src/game/wall_pass_cursor.h",
      "Multiplayer/src/game/world_path_wall_native.inc",
      "Multiplayer/src/game/world_path_capture.inc",
      "Multiplayer/src/game/wall_private_lifecycle.h"
    ],
    "native_result": "MT2WallCurveResult"
  },
  {
    "name": "paths.place_route",
    "kind": "action",
    "parameters": [
      {
        "name": "region",
        "type": "integer",
        "description": "ID of a region you own, from actors.regions."
      },
      {
        "name": "start",
        "type": "number[]",
        "description": "Start position {x, y, z}. The game sets the height."
      },
      {
        "name": "end",
        "type": "number[]",
        "description": "End position {x, y, z}. The game sets the height."
      })MT2gameplay"
+ R"MT2gameplay(,
      {
        "name": "start_node",
        "type": "MT2Handle",
        "description": "Handle of the junction the road must start at, from paths.graph.",
        "optional": true
      },
      {
        "name": "end_node",
        "type": "MT2Handle",
        "description": "Handle of the junction the road must end at, from paths.graph.",
        "optional": true
      },
      {
        "name": "start_split",
        "type": "MT2Handle",
        "description": "Handle of the road to split at the start, from paths.graph.",
        "optional": true
      },
      {
        "name": "end_split",
        "type": "MT2Handle",
        "description": "Handle of the road to split at the end, from paths.graph.",
        "optional": true
      }
    ],
    "summary": "Buy and build a road between two points. It snaps to existing roads and can split them, like the road tool.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer/src/game/ui_path_runtime.inc",
      "Multiplayer/src/game/path_reader.h",
      "Multiplayer/src/game/path_execution.inc",
      "Multiplayer/src/game/mixed_path_reader.h",
      "Multiplayer/src/game/world_path_history.inc"
    ],
    "native_result": "MT2PathRouteResult"
  },
  {
    "name": "paths.graph",
    "kind": "query",
    "parameters": [],
    "summary": "Read all roads, walls and passes with the points that connect them.",
    "returns": "MT2PathGraph",
    "native_evidence": [
      "Multiplayer/src/game/mixed_path_reader.h",
      "Multiplayer/src/game/mixed_path_graph.h"
    ]
  },
  {
    "name": "paths.place",
    "kind": "action",
    "parameters": [
      {
        "name": "region",
        "type": "integer",
        "description": "ID of a region you own, from actors.regions."
      },
      {
        "name": "start",
        "type": "number[]",
        "description": "Position {x, y, z}. The game sets the height."
      },
      {
        "name": "end",
        "type": "number[]",
        "description": "Position {x, y, z}. The game sets the height."
      },
      {
        "name": "start_node",
        "type": "MT2Handle",
        "description": "Handle of a road junction in the region, from paths.graph. The road starts there.",
        "optional": true
      },
      {
        "name": "end_node",
        "type": "MT2Handle",
        "description": "Handle of another road junction in the region. The road ends there.",
        "optional": true
      }
    ],
    "summary": "Buy and build one straight road segment. Use place_route if it should connect to existing roads.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer/src/game/ui_path_runtime.inc",
      "Multiplayer/src/game/path_execution.inc",
      "Multiplayer/src/game/path_reader.h"
    ],
    "native_result": "MT2Path"
  },
  {
    "name": "paths.link",
    "kind": "action",
    "parameters": [
      {
        "name": "start_region",
        "type": "integer",
        "description": "ID of the region where the pass starts. You must own it."
      },
      {
        "name": "end_region",
        "type": "integer",
        "description": "ID of the other region."
      },
      {
        "name": "name",
        "type": "string",
        "description": "Name of the pass type, as in paths.graph."
      },
      {
        "name": "start",
        "type": "number[]",
        "description": "Start position {x, y, z} in the first region."
      },
      {
        "name": "end",
        "type": "number[]",
        "description": "End position {x, y, z} in the second region."
      },
      {
        "name": "start_node",
        "type": "MT2Handle",
        "description": "Handle of a junction in the first region, from paths.graph.",
        "optional": true
      },
      {
        "name": "end_node",
        "type": "MT2Handle",
        "description": "Handle of a junction in the second region, from paths.graph.",
        "optional": true
      }
    ],
    "summary": "Build a pass between t)MT2gameplay"
+ R"MT2gameplay(wo regions.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer/src/game/world_path_replay.inc",
      "Multiplayer/src/game/wall_pass_cursor.h",
      "Multiplayer/src/game/mixed_path_reader.h"
    ],
    "native_result": "MT2Path"
  },
  {
    "name": "walls.place",
    "kind": "action",
    "parameters": [
      {
        "name": "plan",
        "type": "MT2WallPlan",
        "description": "Table with the wall plan. Each segment is one of the game's splines with 12 numbers."
      }
    ],
    "summary": "Buy and build a wall from a prepared spline. walls.place_curve is easier for most mods.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer/src/game/world_path_wall_native.inc",
      "Multiplayer/src/game/wall_private_lifecycle.h",
      "Multiplayer/src/game/wall_private_codes.h",
      "Multiplayer/src/game/wall_pass_cursor.h"
    ],
    "native_result": "MT2WallResult"
  },
  {
    "name": "paths.remove",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2Handle",
        "description": "Handle of the road, wall or pass, from paths.graph."
      }
    ],
    "summary": "Remove a road, wall or pass and get the refund.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer/src/game/world_path_remove.inc",
      "Multiplayer/src/game/mixed_path_remove.h",
      "Multiplayer/src/game/path_delete_execution.inc"
    ],
    "native_result": "MT2PathRemoval"
  },
  {
    "name": "paths.undo",
    "kind": "action",
    "parameters": [
      {
        "name": "receipt",
        "type": "string",
        "description": "The receipt value from the result of your change."
      }
    ],
    "summary": "Undo one of your road or wall changes. It must be the latest change in the game.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer/src/game/world_path_history.inc",
      "Multiplayer/src/game/path_history_runtime.inc",
      "Multiplayer/src/game/building_history_slice/native_bridge.cpp",
      "Multiplayer/src/game/building_history_slice/stack_transition.h"
    ],
    "native_result": "MT2PathHistoryResult"
  },
  {
    "name": "paths.redo",
    "kind": "action",
    "parameters": [
      {
        "name": "receipt",
        "type": "string",
        "description": "The receipt value from the result of your change."
      }
    ],
    "summary": "Redo one of your road or wall changes. It must be the latest undone change in the game.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer/src/game/world_path_history.inc",
      "Multiplayer/src/game/path_history_runtime.inc",
      "Multiplayer/src/game/building_history_slice/native_bridge.cpp",
      "Multiplayer/src/game/building_history_slice/stack_transition.h"
    ],
    "native_result": "MT2PathHistoryResult"
  },
  {
    "name": "regions.set_type",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2RegionHandle",
        "description": "Handle of the region, from regions.list or regions.at."
      },
      {
        "name": "type",
        "type": "integer",
        "description": "0 ocean, 1 land."
      },
      {
        "name": "position",
        "type": "number[]",
        "description": "A position {x, y, z} inside the region."
      }
    ],
    "summary": "Turn a region you do not own into land or ocean. Everything in it is removed.",
    "returns": "MT2Action",
    "native_evidence": [
      "multiplayer-source/src/game/region_properties_runtime.inc",
      "multiplayer-source/src/game/mixed_path_reader.h",
      "multiplayer-source/src/game/connected_network_reader.h",
      "adapters/mt2/gameplay/region_type/native_evidence.json",
      "adapters/mt2/gameplay/region_type/provenance.md"
    ],
    "native_result": "MT2RegionTypeResult"
  },
  {
    "name": "regions.list",
    "kind": "query",
    "parameters": [
      {
        "name": "offset",
        "type": "integer",
)MT2gameplay"
+ R"MT2gameplay(        "description": "First entry to return. Use next_offset from the previous page.",
        "optional": true,
        "default": 0
      },
      {
        "name": "limit",
        "type": "integer",
        "description": "How many regions to return, 1 to 128.",
        "optional": true,
        "default": 100
      }
    ],
    "summary": "List the regions of the world, up to 128 per call.",
    "returns": "MT2RegionPage",
    "native_evidence": [
      "Multiplayer/src/game/region_saved_identity.h",
      "Multiplayer/src/game/region_properties_runtime.inc",
      "Multiplayer/src/game/region_appearance_runtime.inc"
    ]
  },
  {
    "name": "regions.get",
    "kind": "query",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2RegionHandle",
        "description": "Handle of the region, from regions.list or regions.at."
      }
    ],
    "summary": "Read a region's name, owner state, levels, terrain styles and look.",
    "returns": "MT2RegionDetails",
    "native_evidence": [
      "Multiplayer/src/game/region_saved_identity.h",
      "Multiplayer/src/game/region_properties_runtime.inc",
      "Multiplayer/src/game/region_appearance_runtime.inc"
    ]
  },
  {
    "name": "regions.presets",
    "kind": "query",
    "parameters": [],
    "summary": "List the names of the game's region presets.",
    "returns": "string[]",
    "native_evidence": [
      "Multiplayer/src/game/region_saved_identity.h",
      "Multiplayer/src/game/region_properties_runtime.inc",
      "Multiplayer/src/game/region_appearance_runtime.inc"
    ]
  },
  {
    "name": "regions.rename",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2RegionHandle",
        "description": "Handle of the region, from regions.list or regions.at."
      },
      {
        "name": "name",
        "type": "string",
        "description": "New name, 256 bytes at most."
      }
    ],
    "summary": "Rename a region.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer/src/game/region_saved_identity.h",
      "Multiplayer/src/game/region_properties_runtime.inc",
      "Multiplayer/src/game/region_appearance_runtime.inc"
    ],
    "native_result": "MT2RegionDetails"
  },
  {
    "name": "regions.set_tint",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2RegionHandle",
        "description": "Handle of the region, from regions.list or regions.at."
      },
      {
        "name": "values",
        "type": "number[]",
        "description": "Color {r, g, b, a}, in the same range that regions.get returns."
      }
    ],
    "summary": "Set the color tint of a region.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer/src/game/region_saved_identity.h",
      "Multiplayer/src/game/region_properties_runtime.inc",
      "Multiplayer/src/game/region_appearance_runtime.inc"
    ],
    "native_result": "MT2RegionDetails"
  },
  {
    "name": "regions.set_light",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2RegionHandle",
        "description": "Handle of the region, from regions.list or regions.at."
      },
      {
        "name": "values",
        "type": "number[]",
        "description": "Color {r, g, b, a}, in the same range that regions.get returns."
      }
    ],
    "summary": "Set the light color of a region.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer/src/game/region_saved_identity.h",
      "Multiplayer/src/game/region_properties_runtime.inc",
      "Multiplayer/src/game/region_appearance_runtime.inc"
    ],
    "native_result": "MT2RegionDetails"
  },
  {
    "name": "regions.set_ambient",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2RegionHandle",
        "description": "Handle of the region, from regions.list or regions.at."
      },
      {
        "name": "values",
     )MT2gameplay"
+ R"MT2gameplay(   "type": "number[]",
        "description": "Color {r, g, b, a}, in the same range that regions.get returns."
      }
    ],
    "summary": "Set the ambient light color of a region.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer/src/game/region_saved_identity.h",
      "Multiplayer/src/game/region_properties_runtime.inc",
      "Multiplayer/src/game/region_appearance_runtime.inc"
    ],
    "native_result": "MT2RegionDetails"
  },
  {
    "name": "regions.set_sky",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2RegionHandle",
        "description": "Handle of the region, from regions.list or regions.at."
      },
      {
        "name": "values",
        "type": "number[]",
        "description": "The sixteen numbers of the sky field from regions.get."
      }
    ],
    "summary": "Set the sky colors of a region.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer/src/game/region_saved_identity.h",
      "Multiplayer/src/game/region_properties_runtime.inc",
      "Multiplayer/src/game/region_appearance_runtime.inc"
    ],
    "native_result": "MT2RegionDetails"
  },
  {
    "name": "regions.set_particles",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2RegionHandle",
        "description": "Handle of the region, from regions.list or regions.at."
      },
      {
        "name": "type",
        "type": "integer",
        "description": "0 none, 1 snow, 2 fireflies, 3 rain, 4 storm, 5 wind, 6 ground mist."
      }
    ],
    "summary": "Choose the weather particles of a region, for example snow or rain.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer/src/game/region_saved_identity.h",
      "Multiplayer/src/game/region_properties_runtime.inc",
      "Multiplayer/src/game/region_appearance_runtime.inc"
    ],
    "native_result": "MT2RegionDetails"
  },
  {
    "name": "regions.set_particle_color",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2RegionHandle",
        "description": "Handle of the region, from regions.list or regions.at."
      },
      {
        "name": "values",
        "type": "number[]",
        "description": "Color {r, g, b, a}, in the same range that regions.get returns."
      }
    ],
    "summary": "Set the color of a region's weather particles.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer/src/game/region_saved_identity.h",
      "Multiplayer/src/game/region_properties_runtime.inc",
      "Multiplayer/src/game/region_appearance_runtime.inc"
    ],
    "native_result": "MT2RegionDetails"
  },
  {
    "name": "regions.styles",
    "kind": "query",
    "parameters": [],
    "summary": "List the names of the nine terrain styles.",
    "returns": "string[]",
    "native_evidence": [
      "Multiplayer/src/game/region_saved_identity.h",
      "Multiplayer/src/game/region_properties_runtime.inc",
      "Multiplayer/src/game/region_appearance_runtime.inc"
    ]
  },
  {
    "name": "regions.set_styles",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2RegionHandle",
        "description": "Handle of the region, from regions.list or regions.at."
      },
      {
        "name": "styles",
        "type": "string[]",
        "description": "Four names from regions.styles."
      }
    ],
    "summary": "Set the four terrain styles a region uses.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer/src/game/region_saved_identity.h",
      "Multiplayer/src/game/region_properties_runtime.inc",
      "Multiplayer/src/game/region_appearance_runtime.inc"
    ],
    "native_result": "MT2RegionDetails"
  },
  {
    "name": "terrain.heights",
    "kind": "query",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2RegionHandle",
        "description": "Handle of a region you own, from r)MT2gameplay"
+ R"MT2gameplay(egions.list or regions.at."
      },
      {
        "name": "offset",
        "type": "integer",
        "description": "First cell to return. Use next_offset from the previous page.",
        "optional": true,
        "default": 0
      },
      {
        "name": "limit",
        "type": "integer",
        "description": "How many cells to return, 1 to 4096.",
        "optional": true,
        "default": 256
      }
    ],
    "summary": "Read the height grid of a region, up to 4096 cells per call.",
    "returns": "MT2TerrainHeightPage",
    "native_evidence": [
      "Multiplayer/src/game/terrain_height_grid.h"
    ]
  },
  {
    "name": "terrain.change_height",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2RegionHandle",
        "description": "Handle of a region you own, from regions.list or regions.at."
      },
      {
        "name": "position",
        "type": "number[]",
        "description": "Position {x, y, z} inside the region."
      },
      {
        "name": "up",
        "type": "boolean",
        "description": "true raises the ground by 20, false lowers it by 20."
      },
      {
        "name": "radius",
        "type": "number",
        "description": "Size of the brush, up to 10000.",
        "optional": true,
        "default": 1
      }
    ],
    "summary": "Raise or lower the ground at a position by one step. It costs 100 cash and cannot be undone in the game.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer/src/game/ui_terrain_height.inc",
      "Multiplayer/src/game/terrain_height_grid.h"
    ],
    "native_result": "MT2TerrainHeightResult"
  },
  {
    "name": "regions.set_levels",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2RegionHandle",
        "description": "Handle of a region you own, from regions.list or regions.at."
      },
      {
        "name": "minimum",
        "type": "integer",
        "description": "Lowest level."
      },
      {
        "name": "maximum",
        "type": "integer",
        "description": "Highest level."
      },
      {
        "name": "position",
        "type": "number[]",
        "description": "A position {x, y, z} inside the region. Leave it out for its center.",
        "optional": true
      }
    ],
    "summary": "Set the lowest and highest level of a region. Actors outside the range are adjusted.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer/src/game/region_level_runtime.inc",
      "Multiplayer/src/game/region_level_reader.h"
    ],
    "native_result": "MT2RegionDetails"
  },
  {
    "name": "regions.set_preset",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2RegionHandle",
        "description": "Handle of the region, from regions.list or regions.at."
      },
      {
        "name": "name",
        "type": "string",
        "description": "A name from regions.presets."
      }
    ],
    "summary": "Give a region the look of one of the game's presets.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer/src/game/ui_region_runtime.cpp"
    ],
    "native_result": "MT2RegionDetails"
  },
  {
    "name": "regions.purchase",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2RegionHandle",
        "description": "Handle of the region, from regions.list or regions.at."
      },
      {
        "name": "position",
        "type": "number[]",
        "description": "A position {x, y, z} inside the region. Leave it out for its center.",
        "optional": true
      }
    ],
    "summary": "Buy a region.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer/src/game/region_properties_runtime.inc",
      "Multiplayer/src/game/region_ownership_native.inc",
      "Multiplayer/src/game/region_sale_runtime.inc"
    ],
    "native_result": "MT2RegionDetails"
  },
  {
    ")MT2gameplay"
+ R"MT2gameplay(name": "regions.sell",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2RegionHandle",
        "description": "Handle of the region, from regions.list or regions.at."
      },
      {
        "name": "position",
        "type": "number[]",
        "description": "A position {x, y, z} inside the region. Leave it out for its center.",
        "optional": true
      }
    ],
    "summary": "Sell a region.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer/src/game/region_properties_runtime.inc",
      "Multiplayer/src/game/region_ownership_native.inc",
      "Multiplayer/src/game/region_sale_runtime.inc"
    ],
    "native_result": "MT2RegionDetails"
  },
  {
    "name": "terrain.contours",
    "kind": "query",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2RegionHandle",
        "description": "Handle of the region, from regions.list or regions.at."
      },
      {
        "name": "style",
        "type": "integer",
        "description": "Which of the region's four styles, 0 to 3."
      },
      {
        "name": "path",
        "type": "integer",
        "description": "Which outline to read. The first one is 0.",
        "optional": true,
        "default": 0
      },
      {
        "name": "offset",
        "type": "integer",
        "description": "First point to return. Use next_offset from the previous page.",
        "optional": true,
        "default": 0
      },
      {
        "name": "limit",
        "type": "integer",
        "description": "How many points to return, 1 to 4096.",
        "optional": true,
        "default": 256
      }
    ],
    "summary": "Read the outline of a painted terrain style.",
    "returns": "MT2TerrainContourPage",
    "native_evidence": [
      "Multiplayer/src/game/native_polyshape.h",
      "Multiplayer/src/game/ui_terrain_runtime.inc"
    ]
  },
  {
    "name": "terrain.paint",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2RegionHandle",
        "description": "Handle of the region, from regions.list or regions.at."
      },
      {
        "name": "style",
        "type": "integer",
        "description": "Which of the region's four styles, 0 to 3."
      },
      {
        "name": "stamps",
        "type": "MT2TerrainStamp[]",
        "description": "1 to 64 shapes to paint, in the coordinates that terrain.contours returns."
      },
      {
        "name": "label",
        "type": "string",
        "description": "Name of the edit in the game's undo list.",
        "optional": true,
        "default": "Paint terrain"
      }
    ],
    "summary": "Paint one of a region's terrain styles onto the ground.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer/src/game/ui_terrain_runtime.inc",
      "Multiplayer/src/game/terrain_history_runtime.inc"
    ],
    "native_result": "MT2TerrainPaintResult"
  },
  {
    "name": "regions.at",
    "kind": "query",
    "parameters": [
      {
        "name": "x",
        "type": "number",
        "description": "X position in the world."
      },
      {
        "name": "z",
        "type": "number",
        "description": "Z position in the world."
      }
    ],
    "summary": "Find the region at a position. Returns nil outside the map.",
    "returns": "MT2RegionHandle|nil",
    "native_evidence": [
      "Framework gameplay adapter ownership, native registry and bounded snapshot readers"
    ]
  },
  {
    "name": "terrain.sample",
    "kind": "query",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2RegionHandle",
        "description": "Handle of the region, from regions.list or regions.at."
      },
      {
        "name": "column",
        "type": "integer",
        "description": "Column of the cell. The first one is 0."
      },
      {
        "name": "row",
        "type": "integer",
        "description": "Row of the cell. The first one is )MT2gameplay"
+ R"MT2gameplay(0."
      }
    ],
    "summary": "Read the height of one cell of a region's height grid.",
    "returns": "MT2TerrainSample",
    "native_evidence": [
      "Framework gameplay adapter ownership, native registry and bounded snapshot readers"
    ]
  },
  {
    "name": "terrain.samples",
    "kind": "query",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2RegionHandle",
        "description": "Handle of the region, from regions.list or regions.at."
      },
      {
        "name": "points",
        "type": "MT2TerrainSamplePoint[]",
        "description": "1 to 128 cells as {column=..., row=...}. The results have the same order."
      }
    ],
    "summary": "Read the height of up to 128 cells at once.",
    "returns": "MT2TerrainSample[]",
    "native_evidence": [
      "Framework gameplay adapter ownership, native registry and bounded snapshot readers"
    ]
  },
  {
    "name": "scenery.stroke",
    "kind": "action",
    "parameters": [
      {
        "name": "kind",
        "type": "string",
        "description": "\"paint\" adds scenery, \"category_erase\" erases one category, \"erase\" erases everything."
      },
      {
        "name": "region",
        "type": "integer",
        "description": "ID of a region you own, from actors.regions."
      },
      {
        "name": "finish_position",
        "type": "number[]",
        "description": "Position {x, y, z} where the stroke ends. The game shows the price there."
      },
      {
        "name": "stamps",
        "type": "MT2SceneryStrokeStamp[]",
        "description": "1 to 4096 shapes in the game's clipping units. When painting, each one also lists its objects in dots."
      },
      {
        "name": "type",
        "type": "string",
        "description": "Scenery category. Leave it out for \"erase\".",
        "optional": true
      },
      {
        "name": "variant",
        "type": "string",
        "description": "Scenery object in the category. Leave it out for \"erase\" and for random_variant.",
        "optional": true
      },
      {
        "name": "random_variant",
        "type": "boolean",
        "description": "true picks random objects of the category.",
        "optional": true,
        "default": false
      },
      {
        "name": "replace",
        "type": "boolean",
        "description": "true replaces scenery that is already there.",
        "optional": true,
        "default": false
      },
      {
        "name": "bounds",
        "type": "number[]",
        "description": "Six numbers for the bounds of the brush object. Leave it out for zeros.",
        "optional": true
      }
    ],
    "summary": "Paint or erase scenery with the game's brush, using the normal prices and refunds.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer/src/game/scenery_stroke_calls.h",
      "Multiplayer/src/game/scenery_stroke_port.inc",
      "Multiplayer/src/game/scenery_stroke_native.h",
      "Multiplayer/src/game/scenery_stroke_graph.h",
      "Multiplayer/src/game/scenery_make_history.h",
      "Multiplayer/src/game/scenery_stroke_bugs.h",
      "Multiplayer/src/game/scenery_stroke_transition.h"
    ],
    "native_result": "MT2SceneryStrokeResult"
  },
  {
    "name": "scenery.transform",
    "kind": "action",
    "parameters": [
      {
        "name": "targets",
        "type": "MT2SceneryTransform[]",
        "description": "1 to 4096 tables with handle, position and, if needed, rotation and scale. Move grouped objects with move_group."
      }
    ],
    "summary": "Move, rotate or scale many scenery objects in one step.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer/src/game/selection_move_native.h",
      "Multiplayer/src/game/selection_move_runtime.inc",
      "Multiplayer/src/game/selection_move_reader.h",
      "Multiplayer/src/game/scenery_kiss/lifecycle_native.cpp"
    ],
    "native_result": "MT2SceneryProp[]"
  },
  {
    "name": "scenery.duplicate",
  )MT2gameplay"
+ R"MT2gameplay(  "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2Handle",
        "description": "Handle of a scenery object or group, from scenery.list or scenery.groups."
      },
      {
        "name": "position",
        "type": "number[]",
        "description": "Position {x, y, z} of the copy."
      },
      {
        "name": "rotation",
        "type": "number[]",
        "description": "Rotation {x, y, z, w}. Leave it out to keep the rotation of the original.",
        "optional": true
      },
      {
        "name": "scale",
        "type": "number[]",
        "description": "Scale {x, y, z}. Leave it out to keep the scale of the original.",
        "optional": true
      }
    ],
    "summary": "Buy a copy of a scenery object or of a whole group.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer/src/game/duplicate_calls.h",
      "Multiplayer/src/game/duplicate_port.inc",
      "Multiplayer/src/game/duplicate_native.h",
      "Multiplayer/src/game/duplicate_codeguards.h",
      "Multiplayer/src/game/duplicate_transition.h"
    ],
    "native_result": "table"
  },
  {
    "name": "scenery.list",
    "kind": "query",
    "parameters": [],
    "summary": "List all scenery in the overworld with position, rotation and scale.",
    "returns": "MT2SceneryProp[]",
    "native_evidence": [
      "Multiplayer/src/game/duplicate_reader.h",
      "Multiplayer/src/game/group_reader.h"
    ]
  },
  {
    "name": "scenery.move_group",
    "kind": "action",
    "parameters": [
      {
        "name": "group",
        "type": "MT2Handle",
        "description": "Handle of the group, from scenery.groups."
      },
      {
        "name": "position",
        "type": "number[]",
        "description": "New position {x, y, z}."
      },
      {
        "name": "rotation",
        "type": "number[]",
        "description": "New rotation {x, y, z, w}. Leave it out to keep the current one.",
        "optional": true
      },
      {
        "name": "scale",
        "type": "number[]",
        "description": "New scale {x, y, z}. Leave it out to keep the current one.",
        "optional": true
      }
    ],
    "summary": "Move, rotate or scale a whole scenery group.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer/src/game/group_object_calls.h",
      "Multiplayer/src/game/group_object_runtime.inc",
      "Multiplayer/src/game/group_object_move_reader.h",
      "Multiplayer/src/game/group_object_graph.h",
      "Multiplayer/src/game/move_kiss/native_calls.cpp"
    ],
    "native_result": "MT2SceneryGroup"
  },
  {
    "name": "scenery.destroy_group",
    "kind": "action",
    "parameters": [
      {
        "name": "group",
        "type": "MT2Handle",
        "description": "Handle of the group, from scenery.groups."
      }
    ],
    "summary": "Remove a scenery group and everything in it.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer/src/game/group_object_calls.h",
      "Multiplayer/src/game/group_object_runtime.inc",
      "Multiplayer/src/game/group_object_transition.h"
    ],
    "native_result": "table"
  },
  {
    "name": "scenery.groups",
    "kind": "query",
    "parameters": [],
    "summary": "List the scenery groups and their members.",
    "returns": "MT2SceneryGroup[]",
    "native_evidence": [
      "Multiplayer/src/game/group_reader.h",
      "Multiplayer/src/game/duplicate_reader.h"
    ]
  },
  {
    "name": "scenery.group",
    "kind": "action",
    "parameters": [
      {
        "name": "handles",
        "type": "MT2Handle[]",
        "description": "Two or more handles of scenery or groups. Everything joins the first group in the list, if there is one."
      }
    ],
    "summary": "Combine scenery objects into a group.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer/src/game/group_runtime.inc",
      "Multiplayer/src/game/group_native.h",
      "Multiplayer/src/game/group_invers)MT2gameplay"
+ R"MT2gameplay(e.h",
      "Multiplayer/src/game/group_transition.h"
    ],
    "native_result": "MT2SceneryGroup"
  },
  {
    "name": "scenery.ungroup",
    "kind": "action",
    "parameters": [
      {
        "name": "handles",
        "type": "MT2Handle[]",
        "description": "Handles of the groups, from scenery.groups."
      }
    ],
    "summary": "Split groups into single scenery objects.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer/src/game/group_runtime.inc",
      "Multiplayer/src/game/group_native.h",
      "Multiplayer/src/game/group_inverse.h",
      "Multiplayer/src/game/group_transition.h"
    ],
    "native_result": "table"
  },
  {
    "name": "world.entities",
    "kind": "query",
    "parameters": [
      {
        "name": "limit",
        "type": "integer",
        "description": "How many objects to return, 1 to 128.",
        "optional": true,
        "default": 100
      }
    ],
    "summary": "List objects in the world and see which ones are buildings.",
    "returns": "MT2WorldEntity[]",
    "native_evidence": [
      "adapters/mt2/native_engine.cpp: list_world_props"
    ]
  },
  {
    "name": "subscribers.candidates",
    "kind": "query",
    "parameters": [],
    "summary": "List subscribers you can look at. The list can be incomplete in large worlds.",
    "returns": "MT2SubscriberCandidates",
    "native_evidence": [
      "adapters/mt2/native_engine.cpp: read_subscriber_candidates"
    ]
  },
  {
    "name": "subscribers.get",
    "kind": "query",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2SubscriberHandle",
        "description": "Handle of the subscriber, from subscribers.candidates."
      }
    ],
    "summary": "Read a subscriber's satisfaction, addiction, online state and needs.",
    "returns": "MT2SubscriberState",
    "native_evidence": [
      "adapters/mt2/native_engine.cpp: read_subscriber_needs"
    ]
  },
  {
    "name": "development.staff",
    "kind": "query",
    "parameters": [],
    "summary": "List all 50 developer slots and see who is employed and busy.",
    "returns": "MT2DeveloperPool",
    "native_evidence": [
      "Multiplayer commit 8a13602: src/game/developer_staff/read.cpp"
    ]
  },
  {
    "name": "development.research",
    "kind": "query",
    "parameters": [],
    "summary": "Read the current development project and everything that could be started.",
    "returns": "MT2ProjectSnapshot",
    "native_evidence": [
      "Multiplayer commit 8a13602: src/game/general_project_reader.h"
    ]
  },
  {
    "name": "projects.catalogue",
    "kind": "query",
    "parameters": [],
    "summary": "List all development projects and see which ones can be started.",
    "returns": "MT2ProjectCatalogueRow[]",
    "native_evidence": [
      "Multiplayer commit 8a13602: src/game/general_project_runtime.cpp"
    ]
  },
  {
    "name": "projects.current",
    "kind": "query",
    "parameters": [],
    "summary": "Read the progress, bugs and developers of the current project.",
    "returns": "MT2ProjectProgress",
    "native_evidence": [
      "Multiplayer commit 8a13602: src/game/general_project_reader.h"
    ]
  },
  {
    "name": "network.snapshot",
    "kind": "query",
    "parameters": [],
    "summary": "Read all servers and cables and how they are connected.",
    "returns": "MT2ServerNetwork",
    "native_evidence": [
      "Multiplayer commit 8a13602: src/game/connected_network_reader.h"
    ]
  },
  {
    "name": "network.catalogue",
    "kind": "query",
    "parameters": [],
    "summary": "List the server parts you can build and their prices.",
    "returns": "MT2ServerNodeDefinition[]",
    "native_evidence": [
      "Multiplayer commit 8a13602: src/game/ui_network_runtime.inc"
    ]
  },
  {
    "name": "development.hire",
    "kind": "action",
    "parameters": [],
    "summary": "Hire a developer for 500 cash.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer commit 8a13602: src/game/devel)MT2gameplay"
+ R"MT2gameplay(oper_staff/action_native.cpp"
    ],
    "native_result": "table"
  },
  {
    "name": "development.fire",
    "kind": "action",
    "parameters": [],
    "summary": "Fire the developer who was hired last. It fails while this developer has a job.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer commit 8a13602: src/game/developer_staff/action_native.cpp"
    ],
    "native_result": "table"
  },
  {
    "name": "development.set_state",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2Handle",
        "description": "Handle of the developer, from development.staff."
      },
      {
        "name": "value",
        "type": "integer",
        "description": "0 idle, 1 going to a job, 2 doing a job, 3 transporting, 4 going home, 5 going home from tech work, 6 developing, 7 debugging."
      }
    ],
    "summary": "Set the activity of a developer who has no job.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer commit 8a13602: src/game/developer_staff/scalar_calls.cpp"
    ],
    "native_result": "table"
  },
  {
    "name": "development.set_active",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2Handle",
        "description": "Handle of the developer, from development.staff."
      },
      {
        "name": "value",
        "type": "boolean",
        "description": "true or false."
      }
    ],
    "summary": "Set the active flag of a developer who has no job.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer commit 8a13602: src/game/developer_staff/scalar_calls.cpp"
    ],
    "native_result": "table"
  },
  {
    "name": "projects.start",
    "kind": "action",
    "parameters": [
      {
        "name": "source",
        "type": "MT2ProjectSource",
        "description": "The source table from projects.catalogue."
      }
    ],
    "summary": "Pay for a project and start it.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer commit 8a13602: src/game/general_project_runtime.cpp"
    ],
    "native_result": "table"
  },
  {
    "name": "projects.cancel",
    "kind": "action",
    "parameters": [],
    "summary": "Cancel the current project.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer commit 8a13602: src/game/general_project_runtime.cpp"
    ],
    "native_result": "table"
  },
  {
    "name": "projects.commit",
    "kind": "action",
    "parameters": [],
    "summary": "Deploy the current project once it is finished.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer commit 8a13602: src/game/general_project_runtime.cpp"
    ],
    "native_result": "table"
  },
  {
    "name": "projects.set_workers",
    "kind": "action",
    "parameters": [
      {
        "name": "count",
        "type": "integer",
        "description": "Number of developers, 0 to 50. You cannot use more than you employ or than the project allows."
      }
    ],
    "summary": "Set how many developers work on the current project.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer commit 8a13602: src/game/tutorial_replication/staff_native.inc"
    ],
    "native_result": "table"
  },
  {
    "name": "development.assign_research_workers",
    "kind": "action",
    "parameters": [
      {
        "name": "count",
        "type": "integer",
        "description": "Number of developers, 0 to 50. You cannot use more than you employ or than the project allows."
      }
    ],
    "summary": "Set how many developers work on the current project. Same as projects.set_workers.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer commit 8a13602: src/game/tutorial_replication/staff_native.inc"
    ],
    "native_result": "table"
  },
  {
    "name": "network.place_node",
    "kind": "action",
    "parameters": [
      {
        "name": "key",
        "type": "string",
        "descript)MT2gameplay"
+ R"MT2gameplay(ion": "The key from network.catalogue."
      },
      {
        "name": "position",
        "type": "number[]",
        "description": "Position {x, y, z}. The game checks whether the part fits there."
      }
    ],
    "summary": "Buy and place a server part.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer commit 8a13602: src/game/ui_network_runtime.inc"
    ],
    "native_result": "table"
  },
  {
    "name": "network.place_pipe",
    "kind": "action",
    "parameters": [
      {
        "name": "start",
        "type": "MT2Handle",
        "description": "Handle of the server part the cable starts at, from network.snapshot."
      },
      {
        "name": "end",
        "type": "MT2Handle|nil",
        "description": "Handle of the server part the cable ends at, in the same region. Leave it out to build a junction.",
        "optional": true
      },
      {
        "name": "position",
        "type": "number[]|nil",
        "description": "Position {x, y, z} of the new junction. Needed when you leave out end.",
        "optional": true
      }
    ],
    "summary": "Buy a cable between two servers, or from a server to a new junction.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer commit 8a13602: src/game/ui_network_pipe.inc"
    ],
    "native_result": "table"
  },
  {
    "name": "network.remove",
    "kind": "action",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2Handle",
        "description": "Handle of the server part or cable, from network.snapshot."
      }
    ],
    "summary": "Remove a server part or a cable.",
    "returns": "MT2Action",
    "native_evidence": [
      "Multiplayer commit 8a13602: src/game/network_remove_runtime.inc"
    ],
    "native_result": "table"
  },
  {
    "name": "network.node",
    "kind": "query",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2Handle",
        "description": "Handle from the matching list function."
      }
    ],
    "summary": "Read one server part and its connections.",
    "returns": "MT2ServerNode",
    "native_evidence": [
      "Framework gameplay adapter ownership, native registry and bounded snapshot readers"
    ]
  },
  {
    "name": "network.pipe",
    "kind": "query",
    "parameters": [
      {
        "name": "handle",
        "type": "MT2Handle",
        "description": "Handle from the matching list function."
      }
    ],
    "summary": "Read one cable, its route and its two ends.",
    "returns": "MT2ServerPipe",
    "native_evidence": [
      "Framework gameplay adapter ownership, native registry and bounded snapshot readers"
    ]
  },
  {
    "name": "projects.get",
    "kind": "query",
    "parameters": [
      {
        "name": "source",
        "type": "MT2ProjectSource",
        "description": "The source table from projects.catalogue."
      }
    ],
    "summary": "Check whether a project is available, what it costs and how many developers fit.",
    "returns": "MT2ProjectCatalogueRow",
    "native_evidence": [
      "Framework gameplay adapter ownership, native registry and bounded snapshot readers"
    ]
  }
]
)MT2gameplay"
