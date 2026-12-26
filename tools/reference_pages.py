"""Function pages of the API reference: a call that fits the signature, the result fields and the rules that apply."""
import re

GROUPS=[
    ('Basics',['events','timer','task','input','log','report','config','storage']),
    ('Game files',['data']),
    ('Own files, other mods and the console',['files','json','mods','commands']),
    ('Windows and UI',['ui','tools']),
    ('World and time',['world','time','camera']),
    ('Objects and scenery',['objects','actions','scenery','content']),
    ('NPCs, monsters and quests',['actors','npcs','monsters','quests','characters']),
    ('Dungeons',['dungeons']),
    ('Building and terrain',['regions','terrain','paths','walls','modular']),
    ('Running the MMO',['management','subscribers','development','projects','network']),
    ('Hooks and discovery',['patches','experimental']),
]
GROUP_TEXT={
    'data':"Change the game's own files: prices, limits, texts, icons and models.",'timer':'Run code later or repeatedly.',
    'task':'Write steps that wait for time, events or world changes.','files':'Read files from your mod folder.','json':'Convert JSON.',
    'mods':'Find other mods and work with them.','commands':'Commands for the Lua console of the developer tools.',
    'events':'React to what happens in the game.','input':'Keyboard shortcuts.','log':'Write to the Framework log.','report':'Ask the player for a report after a problem.',
    'config':'Settings that players change in the Mods window.','storage':'Save data for your mod.',
    'ui':'Windows, buttons and the entry in the Mods window.','tools':"Buttons and tools in the game's build bar.",'world':'Read the state of the world.',
    'time':'Game clock and speed.','camera':'Read and move the camera.','objects':'Find objects and read them.',
    'actions':'Place, move and remove objects.','scenery':'Trees, rocks and other scenery in bulk.',
    'content':'Add your own models.','actors':'NPCs, monsters and bosses in the overworld.','npcs':'Quest givers, guards and trainers.',
    'monsters':'Monsters and monster zones.','quests':'Quests of a quest giver.',
    'characters':'Character types: classes, monsters, NPCs and bosses with their stats, looks and abilities.',
    'dungeons':'Dungeon layout, monsters, doors and treasures.','regions':'Regions, their look and their owner.',
    'terrain':'Ground height and terrain styles.','paths':'Roads and passes.','walls':'Walls.','modular':'Buildings made of blocks.',
    'management':'Prices, staff, loans, rules, marketing and releases.','subscribers':'The players of the MMO.',
    'development':'Developers.','projects':'Development projects.','network':'Servers and cables.',
    'patches':'Run code before or after a supported game function.','experimental':'List the gameplay functions at runtime.',
}

# Lines that fetch a value of this type, and the expression that uses it.
CHARACTER=['local character = mt2.characters.list()[1].handle']
OBJECT=['local selected = mt2.objects.selected()','if not selected then return end']
REGION=['local region = mt2.regions.list().handles[1]']
ACTOR=['local actor = mt2.actors.list()[1].handle']
NPC=['local npc = mt2.npcs.list()[1].handle']
ZONE=['local zone = mt2.monsters.zones()[1].handle']
OWNED_REGION=['local camera = mt2.camera.get()','local region = mt2.regions.at(camera.focus_x, camera.focus_z)','if not region then return end']
POSITION='{camera.focus_x, camera.focus_y, camera.focus_z}'
DUNGEON=['local dungeon = mt2.dungeons.list()[1].handle']
HANDLES={
    'MT2CharacterHandle':(CHARACTER,'character'),'MT2ActorHandle':(ACTOR,'actor'),'MT2RegionHandle':(REGION,'region'),
    'MT2ZoneHandle':(ZONE,'zone'),
    'MT2NpcQuestHandle':(NPC+['local quest = mt2.quests.list(npc)[1].handle'],'quest'),
    'MT2SubscriberHandle':(['local subscriber = mt2.subscribers.candidates().handles[1]'],'subscriber'),
    'MT2AbilityHandle':(['local ability = mt2.characters.abilities(character)[1].handle'],'ability'),
    'MT2ProjectSource':(['local project = mt2.projects.catalogue()[1].source'],'project'),
}
# (function or group, parameter) -> (setup lines, expression). The most specific entry wins.
VALUES={
    ('events.on','event'):([],'"world_ready"'),('events.on','callback'):([],'function(event)\n    mt2.log.info(event.name)\nend'),
    ('events.off','subscription'):(['local subscription = mt2.events.on("saved", function() end)'],'subscription'),
    ('ui.window','title'):([],'"My window"'),('ui.window','draw'):([],'function()\n    mt2.ui.text("Hello!")\nend'),
    ('ui.text','text'):([],'"Hello!"'),('ui.button','label'):([],'"Click me"'),('ui','label'):([],'"Option"'),
    ('ui.checkbox','value'):([],'enabled'),('ui.number','value'):([],'amount'),('ui.number','min'):([],'0'),('ui.number','max'):([],'10'),
    ('input.bind','name'):([],'"toggle"'),('input.bind','key'):([],'"F9"'),('input.down','key'):([],'"Shift"'),('input.bind','callback'):([],'function()\n    mt2.log.info("F9 pressed")\nend'),
    ('log','message'):([],'"Something happened"'),('report','reason'):([],'"The connection to the other player was lost"'),
    ('config','key'):([],'"greeting"'),('config.define','schema'):([],'{type = "string", default = "Hello", label = "Greeting"}'),
    ('config.set','value'):([],'"Good morning"'),
    ('storage','key'):([],'"visits"'),('storage.get','default'):([],'0'),('storage.set','value'):([],'5'),
    ('objects.persist','handle'):(OBJECT,'selected.handle'),('objects.resolve','id'):(['local id = mt2.storage.get("building", nil, "world")','if not id then return end'],'id'),
    ('objects','handle'):(OBJECT,'selected.handle'),('actions','handle'):(OBJECT,'selected.handle'),
    ('actions.place','definition'):([],'"mt2:Scenery/circustent"'),('actions.status','id'):(OBJECT+['local action = mt2.actions.remove(selected.handle)'],'action.id'),
    ('actions.move','x'):([],'selected.x + 10'),('actions.move','y'):([],'selected.y'),('actions.move','z'):([],'selected.z'),
    ('camera.focus','distance'):([],'100'),('time.set','paused'):([],'false'),('time.set','speed'):([],'2'),
    ('events.emit','name'):([],'"yourname.hello:opened"'),('events.emit','data'):([],'{count = 1}'),
    ('storage.remove','key'):([],'"visits"'),
    ('ui.overlay','anchor'):([],'"top_right"'),('ui.overlay','draw'):([],'function()\n    mt2.ui.text("Always visible")\nend'),('ui.notify','text'):([],'"Saved"'),
    ('ui.heading','text'):([],'"General"'),('ui.tooltip','text'):([],'"Shown when the mouse is over the button"'),
    ('ui.progress','fraction'):([],'0.4'),('ui.progress','label'):([],'"4 of 10"'),
    ('ui.input','value'):([],'name'),('ui.choice','value'):([],'size'),('ui.choice','options'):([],'{"small", "large"}'),('ui.color','value'):([],'color'),
    ('ui.table','columns'):([],'{"Name", "Level"}'),('ui.table','rows'):([],'{{"Ada", 12}, {"Grace", 9}}'),
    ('data','path'):([],'"buildings/definitions/Inn.def"'),('data','selector'):([],'"mmoBuildingDefinition/maxResidents"'),('data.set','value'):([],'5000'),
    ('data.list','folder'):([],'"buildings/definitions"'),
    ('data.insert','path'):([],'"i18n/english/00-base.vrt"'),('data.insert','selector'):([],'""'),('data.insert','text'):([],"'yourname_shop_title \"My shop\"'"),
    ('data.remove','path'):([],'"techs/base.vrt"'),('data.remove','selector'):([],'"mmoTechFeature[id=instantmessages]/prerequisite"'),
    ('data.write','path'):([],'"tweak/tweak.vrt"'),('data.write','text'):([],'mt2.files.text("tweak.vrt")'),('data.overlay','folder'):([],'"overlay"'),
    ('timer','seconds'):([],'5'),('timer','callback'):([],'function()\n    mt2.log.info("5 seconds passed")\nend'),
    ('timer.cancel','id'):(['local timer = mt2.timer.every(5, function() end)'],'timer'),
    ('task.run','callback'):([],'function(name)\n    mt2.task.wait(5)\n    mt2.log.info("Hello, " .. name)\nend'),('task.run','...'):([],'"world"'),
    ('task.cancel','id'):(['local task = mt2.task.run(function() mt2.task.wait(60) end)'],'task'),
    ('task.wait','seconds'):([],'5'),('task.wait_event','event'):([],'"world_ready"'),('task.wait_action','receipt'):([],'mt2.management.hire_gm()'),
    ('mods.get','id'):([],'"example.data"'),('mods.export','name'):([],'"greet"'),('mods.export','callback'):([],'function(name)\n    return "Hello, " .. name\nend'),
    ('mods.call','id'):([],'"example.mods"'),('mods.call','name'):([],'"greet"'),('mods.call','...'):([],'"Ada"'),
    ('commands.add','name'):([],'"greet"'),('commands.add','help'):([],'"Greets a person: /greet NAME"'),('commands.add','callback'):([],'function(name)\n    return "Hello, " .. (name or "you")\nend'),
    ('files','path'):([],'"names.json"'),('json.encode','value'):([],'{name = "Ada", level = 12}'),('json.decode','text'):([],"'{\"name\": \"Ada\"}'"),
    ('content.register','definitions'):(['local definitions = require("definitions")'],'definitions'),
    ('patches.add','spec'):([],'{id = "count", target = "objects.create"}'),
    ('patches.add','callbacks'):([],'{\n    after = function(call) mt2.log.info("Object created") end\n}'),('patches.remove','id'):([],'"count"'),
    ('ui.app','options'):([],'{id = "main", title = "My mod"}'),
    ('ui.alert','title'):([],'"Harvest festival"'),('ui.alert','text'):([],'"The festival starts tomorrow."'),('ui.alert','style'):([],'"success"'),
    ('ui','place'):([],'"npc.quests"'),('ui.add_rows','rows'):([],'{\n    {id = "state", type = "text"},\n    {id = "open", type = "button", text = "Notes..."}\n}'),
    ('ui.rows','rows'):([],'{state = {text = "No notes yet"}}'),
    ('tools.add','tool'):([],'{\n    id = "flag", name = "Flags", icon = "icon-landmark",\n    tab = "Scenery", radius = 10\n}'),
    ('tools','id'):([],'"flag"'),('tools.on','callback'):([],'function(event)\n    if event.action == "click" then mt2.log.info("Flag at " .. event.x .. ", " .. event.z) end\nend'),
    ('tools.update','changes'):([],'{radius = 25}'),('tools.things','things'):([],'{{id = "1", x = 120, z = -40, radius = 10}}'),
    ('ui.native','options'):([],'{\n    id = "main", open = true, width = 420, height = 300,\n    widgets = {{id = "hello", type = "text", x = 20, y = 20, width = 380, height = 40, text = "Hello!"}}\n}'),
    ('ui.document','document'):([],'{\n    id = "main", title = "My mod",\n    content = {type = "panel", id = "body", children = {{type = "text", text = "Hello!"}}}\n}'),
    ('world','x'):(['local camera = mt2.camera.get()'],'camera.focus_x'),('world','z'):([],'camera.focus_z'),
    ('regions.at','x'):(['local camera = mt2.camera.get()'],'camera.focus_x'),('regions.at','z'):([],'camera.focus_z'),
    ('quests','handle'):HANDLES['MT2NpcQuestHandle'],('quests.list','handle'):(NPC,'npc'),('quests.create','handle'):(NPC,'npc'),
    ('quests.swap','slot'):([],'1'),('quests.set_name','name'):([],'"The lost sword"'),('quests.set_kills','kills'):([],'10'),
    ('quests.set_rewards','defaults'):([],'false'),('quests.set_rewards','xp'):([],'500'),('quests.set_rewards','gold'):([],'50'),
    ('quests.set_destination','destination'):(OBJECT,'selected.handle'),
    ('npcs','handle'):(NPC,'npc'),('npcs','name'):([],'"Old Tom"'),('npcs','mode'):([],'2'),('npcs','delta'):([],'1'),('npcs','type'):([],'0'),
    ('monsters.set_zone','settings'):([],'{level = 5}'),
    ('monsters','level'):([],'5'),('monsters','rank'):([],'0'),
    ('actors','phase'):([],'0'),('actors','boundary'):([],'1'),('actors','element'):([],'0'),('actors','ability'):([],'0'),
    ('actors.create_boss_phase','name'):([],'"Enraged"'),('actors.set_boss_phase','settings'):([],'{health = 5000}'),
    ('characters.create_variant','name'):([],'"Frost Wolf"'),('characters.rename','name'):([],'"Snow Wolf"'),
    ('characters','field'):([],'"health"'),('characters.set_stat','value'):([],'250'),
    ('characters.set_appearance','record'):(['local look = mt2.characters.appearance(character).record','look.parts[1].model_scale = 1.5'],'look'),
    ('characters','category'):(['local category = mt2.characters.appearance(character).weapon_categories[1]'],'category'),
    ('characters','enabled'):([],'true'),('characters','level'):([],'1'),('characters','display_slot'):([],'0'),
    ('characters.set_ability','record'):(['local record = mt2.characters.abilities(character)[1].record','record.level = 5'],'record'),
    ('characters.import','compressed_record'):([],'card_hex'),
    ('dungeons','handle'):(DUNGEON,'dungeon'),('dungeons','gizmo'):(['local gizmo = mt2.dungeons.gizmos(dungeon)[1].handle'],'gizmo'),
    ('dungeons','building'):(['local building = mt2.dungeons.buildings(dungeon)[1].handle'],'building'),
    ('dungeons','instance'):(['local instance = mt2.dungeons.instances(dungeon)[1].index'],'instance'),
    ('dungeons','cell'):(['local cell = mt2.dungeons.layout(dungeon).cells[1]'],'cell.index'),('dungeons','theme'):([],'cell.theme'),
    ('dungeons.spawn_monster','character'):(['local character','for _, row in ipairs(mt2.characters.list()) do','    if row.handle.kind == 1 then character = row.handle end','end','local near = mt2.dungeons.gizmos(dungeon)[1]'],'character'),
    ('dungeons.spawn_monster','position'):([],'near.position'),
    ('dungeons.move_gizmo','position'):(['local target = mt2.dungeons.gizmos(dungeon)[1].position','target[1] = target[1] + 5'],'target'),
    ('dungeons.duplicate_gizmo','position'):(['local target = mt2.dungeons.gizmos(dungeon)[1].position','target[1] = target[1] + 5'],'target'),
    ('dungeons.place_gizmo','tool'):(['local source = mt2.dungeons.gizmos(dungeon)[1]'],'"treasure"'),('dungeons.place_gizmo','type'):([],'source.type'),
    ('dungeons.place_gizmo','position'):([],'source.position'),('dungeons.place_building','position'):(['local source = mt2.dungeons.buildings(dungeon)[1]'],'source.position'),
    ('dungeons.place_building','type'):([],'"DungeonPortal"'),('dungeons.place_building','variant'):([],'source.variant'),
    ('dungeons.move_building','position'):(['local target = mt2.dungeons.buildings(dungeon)[1].position','target[1] = target[1] + 5'],'target'),
    ('dungeons.duplicate_building','position'):(['local target = mt2.dungeons.buildings(dungeon)[1].position','target[1] = target[1] + 5'],'target'),
    ('dungeons','name'):([],'"Vault door"'),('dungeons','rank'):([],'0'),('dungeons','level'):([],'5'),('dungeons','count'):([],'3'),
    ('dungeons','atmosphere'):([],'1'),('dungeons.set_gizmo_runtime','state'):([],'{triggered = true}'),('dungeons.set_gizmo_state','state'):([],'1'),
    ('dungeons','contents'):([],'{gold = 3, loot = 1}'),
    ('dungeons','paths'):([],'{{{0, 0}, {1000, 0}, {1000, 1000}, {0, 1000}}}'),('dungeons','fill_records'):([],'fill_records'),
    ('dungeons.set_lighting','spinners'):([],'spinners'),('dungeons.set_lighting','sliders'):([],'sliders'),
    ('dungeons','colors'):([],'{{1, 0, 0, 1}, {0, 1, 0, 1}, {0, 0, 1, 1}, {1, 1, 1, 1}}'),
    ('management','building'):(OBJECT,'selected.handle'),('management.service','handle'):(['local service = mt2.management.services(selected.handle)[1]'],'service.handle'),
    ('management','ordinal'):(['local service = mt2.management.services(selected.handle)[1]'],'service.ordinal'),('management','currency'):([],'service.currency'),
    ('management.set_service_sync','value'):([],'true'),('management.set_service_price','value'):([],'25'),
    ('management.set_purchase_fee','value'):([],'40'),('management.set_subscription_fee','value'):([],'12'),('management','purchase'):([],'40'),('management','subscription'):([],'12'),
    ('management.allocate_release_funds','value'):([],'5000'),('management.set_respawn_seconds','value'):([],'30'),('management.set_respawn_delay','value'):([],'true'),
    ('management.take_loan','key'):(['local offer = mt2.management.loans().offers[1]'],'offer.key'),('management.repay_loan','key'):(['local loan = mt2.management.loans().loans[1]'],'loan.key'),
    ('management.purchase_statistic','index'):([],'0'),('management.spend_statistics','values'):([],'{1, 0, 0, 0, 0, 0, 0, 0, 0, 0}'),
    ('management','policy'):([],'0'),('management','field'):([],'"warnsBeforeBan"'),('management.set_policy','value'):([],'3'),
    ('management.set_xp','values'):(['local xp = mt2.management.rules().xp','table.remove(xp, 1)'],'xp'),
    ('management.set_feature','index'):([],'1'),('management','enabled'):([],'true'),('management.set_release_type','type'):([],'2'),
    ('management.set_release_title','text'):([],'"The Frozen North"'),('management','text'):([],'"New dungeons and a new region."'),
    ('management','type'):([],'1'),('management','positive'):([],'500'),('management','negative'):([],'0'),
    ('management.add_award','name'):([],'"Best newcomer"'),('management','source'):([],'"MMO Weekly"'),('management','impressions'):([],'1000'),
    ('management','conversions'):([],'50'),('management','good'):([],'true'),
    ('modular','building'):(OBJECT,'selected.handle'),('modular','position'):([],'{selected.x, selected.y, selected.z}'),
    ('modular','history'):(['local history = mt2.modular.history()'],'history[#history].history'),
    ('modular.place_prefab','layout'):(OBJECT+['local source = mt2.modular.get_layout(selected.handle)'],'source.layout'),('modular.place_prefab','plan'):([],'source.plan'),
    ('modular.place_prefab','theme'):([],'theme'),('modular.place_prefab','pose'):([],'{0, 0, 0, 1, selected.x + 50, selected.y, selected.z, 1, 1, 1}'),
    ('modular.place_prefab','clearance'):([],'{selected.x + 40, selected.y - 5, selected.z - 10, selected.x + 60, selected.y + 20, selected.z + 10}'),
    ('walls.place_curve','curve'):(OWNED_REGION+['local wall','for _, path in ipairs(mt2.paths.graph().paths) do','    if path.name == wall_name then wall = path end','end','local x, y, z = camera.focus_x, camera.focus_y, camera.focus_z'],
        '{\n    region = region.id, type = wall.type, node_type = node_type, name = wall.name,\n    points = {{x, y, z}, {x + 20, y, z + 10}, {x + 40, y, z}}\n}'),
    ('walls.place','plan'):([],'plan'),
    ('paths','region'):(OWNED_REGION,'region.id'),('paths.place_route','start'):([],POSITION),('paths.place_route','end'):([],'{camera.focus_x + 60, camera.focus_y, camera.focus_z}'),
    ('paths.place','start'):([],POSITION),('paths.place','end'):([],'{camera.focus_x + 60, camera.focus_y, camera.focus_z}'),
    ('paths.link','start_region'):(['local regions = mt2.regions.list().handles','local first, second = mt2.regions.get(regions[1]), mt2.regions.get(regions[2])'],'regions[1].id'),
    ('paths.link','end_region'):([],'regions[2].id'),('paths.link','name'):([],'pass_name'),('paths.link','start'):([],'first.position'),('paths.link','end'):([],'second.position'),
    ('paths.remove','handle'):(['local path = mt2.paths.graph().paths[1]'],'path.handle'),('paths','receipt'):([],'receipt'),
    ('regions','name'):([],'"Frozen North"'),('regions.set_preset','name'):([],'mt2.regions.presets()[1]'),
    ('regions.set_type','type'):([],'0'),('regions.set_particles','type'):([],'1'),('regions.set_type','position'):([],'mt2.regions.get(region).position'),
    ('regions.set_tint','values'):(['local color = mt2.regions.get(region).tint','color[1] = color[1] * 0.8'],'color'),
    ('regions.set_light','values'):(['local color = mt2.regions.get(region).light','color[1] = color[1] * 0.8'],'color'),
    ('regions.set_ambient','values'):(['local color = mt2.regions.get(region).ambient','color[1] = color[1] * 0.8'],'color'),
    ('regions.set_sky','values'):(['local sky = mt2.regions.get(region).sky'],'sky'),
    ('regions.set_particle_color','values'):(['local color = mt2.regions.get(region).particle_color','color[1] = color[1] * 0.8'],'color'),
    ('regions.set_styles','styles'):(['local styles = mt2.regions.get(region).styles','styles[1] = mt2.regions.styles()[1]'],'styles'),
    ('regions','minimum'):([],'1'),('regions','maximum'):([],'10'),
    ('terrain.change_height','position'):([],'mt2.regions.get(region).position'),('terrain','up'):([],'true'),('terrain','style'):([],'0'),
    ('terrain.paint','stamps'):(['local outline = mt2.terrain.contours(region, 1).points'],'{{\n    position = mt2.regions.get(region).position, radius = 20,\n    shape = {outline}\n}}'),
    ('terrain','column'):([],'0'),('terrain','row'):([],'0'),('terrain','points'):([],'{{column = 0, row = 0}, {column = 1, row = 0}}'),
    ('scenery.stroke','kind'):(OWNED_REGION,'"erase"'),('scenery.stroke','region'):([],'region.id'),('scenery.stroke','finish_position'):([],POSITION),
    ('scenery.stroke','stamps'):([],'{{shape = {outline}}}'),
    ('scenery.transform','targets'):(['local tree = mt2.scenery.list()[1]','local x, y, z = table.unpack(tree.pose, 5, 7)'],'{{handle = tree.handle, position = {x + 5, y, z}}}'),
    ('scenery.duplicate','handle'):(['local tree = mt2.scenery.list()[1]','local x, y, z = table.unpack(tree.pose, 5, 7)'],'tree.handle'),('scenery','position'):([],'{x + 5, y, z}'),
    ('scenery.move_group','group'):(['local group = mt2.scenery.groups()[1]','local x, y, z = table.unpack(group.pose, 5, 7)'],'group.handle'),
    ('scenery.destroy_group','group'):(['local group = mt2.scenery.groups()[1]'],'group.handle'),
    ('scenery.group','handles'):(['local rows = mt2.scenery.list()'],'{rows[1].handle, rows[2].handle}'),
    ('scenery.ungroup','handles'):(['local group = mt2.scenery.groups()[1]'],'{group.handle}'),
    ('development','handle'):(['local developer = mt2.development.staff().developers[1]'],'developer.handle'),('development.set_state','value'):([],'0'),
    ('development.set_active','value'):([],'true'),('development','count'):([],'5'),('projects','count'):([],'5'),
    ('network.place_node','key'):(['local part = mt2.network.catalogue()[1]','local camera = mt2.camera.get()'],'part.key'),('network.place_node','position'):([],POSITION),
    ('network.place_pipe','start'):(['local nodes = mt2.network.snapshot().nodes'],'nodes[1].handle'),('network.place_pipe','end'):([],'nodes[2].handle'),
    ('network.pipe','handle'):(['local first = mt2.network.snapshot().pipes[1]'],'first.handle'),
    ('network','handle'):(['local first = mt2.network.snapshot().nodes[1]'],'first.handle'),
}
# Characters have a kind; these calls need one kind and a place in the overworld.
def find_kind(kind):return ['local character','for _, row in ipairs(mt2.characters.list()) do','    if row.handle.kind == '+str(kind)+' then character = row.handle end','end']+OWNED_REGION
for name,kind in (('npcs.place',2),('monsters.place',1),('monsters.create_zone',1),('actors.place_boss',3)):
    VALUES[name,'character']=(find_kind(kind),'character');VALUES[name,'region']=([],'region.id')
    if name=='monsters.create_zone':continue
    parts=['position = '+POSITION,'rotation = {0, 0, 0, 1}']+([] if name=='monsters.place' else ['scale = {1, 1, 1}'])
    VALUES[name,'pose']=([],'{\n    '+',\n    '.join(parts)+'\n}')
VALUES['actors.remove_boss','handle']=(['local boss','for _, row in ipairs(mt2.actors.list()) do','    if row.kind == "boss" then boss = row.handle end','end'],'boss')
for name in ('actors.boss_phases','actors.create_boss_phase','actors.remove_boss_phase','actors.reorder_boss_phase','actors.set_boss_phase','actors.add_phase_ability','actors.remove_phase_ability'):
    VALUES[name,'handle']=(find_kind(3)[:4],'character')
VALUES['actors.move','pose']=(['local current = mt2.actors.get(actor)','current.position[1] = current.position[1] + 5'],'{position = current.position, rotation = current.rotation, scale = current.scale}')
STAMP='{{\n    position = '+POSITION+',\n    shape = shape\n}}'
VALUES['monsters.create_zone','stamps']=([],STAMP)
VALUES['monsters.paint_zone','stamps']=(['local camera = mt2.camera.get()'],STAMP)
VALUES['monsters.erase_zones','stamps']=([],STAMP)
VALUES['monsters.erase_zones','region']=(OWNED_REGION,'region.id')
# Optional parameters that make the example clearer than leaving them out.
SHOW={('storage.get','default'),('time.set','speed'),('quests.set_rewards','defaults'),('quests.set_rewards','xp'),('quests.set_rewards','gold'),('network.place_pipe','end'),('actors.create_boss_phase','name'),('data.list','folder'),('events.emit','data'),('ui.progress','label'),('task.wait','seconds')}
# Values the reader has to supply, because no function returns them.
ZONE_SHAPE='`shape` is a list of outlines, each with three or more points `{x = ..., z = ...}` in whole numbers. They are positions in the world times 1024, so `x = 512000` is the position 500. The `shape` field of `mt2.monsters.zones()` uses the same numbers.'
NOTES={
    'data.remove':'The example lets players research Instant Messages without the Friends List.',
    'data.write':'The example replaces the file with `tweak.vrt` from the mod folder.',
    'monsters.create_zone':ZONE_SHAPE,'monsters.paint_zone':ZONE_SHAPE,'monsters.erase_zones':ZONE_SHAPE,
    'terrain.paint':'The example paints the outline that style 1 already has with style 0.',
    'scenery.stroke':'`outline` is a list of points `{x = ..., z = ...}` in whole numbers, in the game\'s clipping units.',
    'dungeons.erase_paint':'Each point is `{x, z}` in whole numbers, in the game\'s clipping units.',
    'characters.import':'`card_hex` is the data from the PNG, see `compressed_record` below.',
    'dungeons.paint':'`fill_records` are the rows that describe the paint, see below. Each point is `{x, z}` in whole numbers, in the game\'s clipping units.',
    'dungeons.set_lighting':'`spinners` holds four whole numbers and `sliders` three, see below.',
    'modular.place_prefab':'`theme` is the name of a building theme.',
    'walls.place_curve':'`wall_name` is the name of a wall that already stands in the world. `node_type` is the `type` of one of its end nodes in `mt2.paths.graph().nodes`.',
    'walls.place':'`plan` is the finished wall plan, see below.',
    'paths.link':'`pass_name` is the `name` of a pass from `mt2.paths.graph()`.',
    'paths.undo':'`receipt` is `action.result.receipt` of your confirmed change.','paths.redo':'`receipt` is `action.result.receipt` of your confirmed change.',
}
UI_DRAW={'ui.text','ui.button','ui.checkbox','ui.number','ui.heading','ui.separator','ui.same_line','ui.tooltip','ui.progress','ui.input','ui.choice','ui.color','ui.table'}
UI_STATE={'ui.checkbox':('enabled','true'),'ui.number':('amount','5'),'ui.input':('name','"Ada"'),'ui.choice':('size','"small"'),'ui.color':('color','{1, 0.5, 0}')}
UI_BESIDE={'ui.separator','ui.same_line','ui.tooltip'}
TASK_WAIT={'task.wait','task.wait_event','task.wait_action'}
UI_FRAME={'ui.app','ui.native','ui.document','ui.rows'}
# What to print for each row of a list, so the example shows a useful field.
LOOPS={
    'actors.list':'row.name','npcs.list':'row.name','monsters.list':'row.name','quests.list':'row.name','monsters.zones':'row.name','characters.list':'row.name',
    'actors.regions':'row.id .. ": level " .. row.minimum_level .. " to " .. row.maximum_level','actors.boss_phases':'row.name .. ": " .. row.health',
    'objects.list':'row.handle.uid','world.entities':'row.type .. "/" .. row.variant','regions.presets':'row','regions.styles':'row',
    'dungeons.gizmos':'row.name .. " (" .. row.type .. ")"','dungeons.buildings':'row.type .. "/" .. row.variant','dungeons.instances':'row.index',
    'management.services':'row.config_key .. ": " .. row.price','network.catalogue':'row.key .. ": " .. row.cost','patches.targets':'row.id',
    'experimental.operations':'row.name','data.list':'row','files.list':'row','storage.keys':'row','mods.list':'row.name .. " " .. row.version',
}
RESULT_NAME={'data.get':'values','data.read':'text','data.changes':'changes','files.text':'text','files.json':'names','json.encode':'text','json.decode':'value','mods.get':'mod','mods.call':'greeting','input.down':'held','time.clock':'seconds','world.status':'world','camera.get':'camera','time.get':'clock','time.set':'clock','objects.persist':'id','objects.building':'building'}

def value_for(name,parameter):
    group=name.split('.')[0]
    for key in ((name,parameter['name']),(group,parameter['name'])):
        if key in VALUES:return VALUES[key]
    if parameter['type'] in HANDLES:return HANDLES[parameter['type']]
    raise ValueError('No example value for '+name+'.'+parameter['name']+' in tools/reference_pages.py')

def snippet(f):
    """Lua that fetches the arguments, makes the call and uses the result."""
    name=f['name'][4:];setup=[];arguments=[];skipped=0
    if name=='actions.place':setup=['local camera = mt2.camera.get()'];arguments=['"mt2:Scenery/circustent"','camera.focus_x','camera.focus_y','camera.focus_z']
    elif name=='camera.focus':setup=list(OBJECT);arguments=['selected.x','selected.y','selected.z','100']
    else:
        for p in f['parameters']:
            if p.get('optional') and (name,p['name']) not in SHOW:skipped+=1;continue
            if skipped:arguments+=['nil']*skipped;skipped=0
            lines,expression=value_for(name,p)
            setup+=[line for line in lines if line not in setup or line=='end'];arguments.append(expression)
    call=f['name']+'('+', '.join(arguments)+')'
    if name in UI_DRAW:
        variable,start=UI_STATE.get(name,('',''));state='local '+variable+' = '+start+'\n\n' if variable else ''
        body=variable+' = '+call if variable else call
        if name=='ui.button':body='if '+call+' then\n    mt2.log.info("Clicked")\nend'
        if name in UI_BESIDE:body='mt2.ui.button("First")\n'+call+('' if name=='ui.tooltip' else '\nmt2.ui.button("Second")')
        return state+'mt2.ui.window("My window", function()\n'+indent(body)+'\nend)'
    if name in TASK_WAIT:
        body=call if name=='task.wait' else 'local '+('event' if name=='task.wait_event' else 'result')+' = '+call
        if name=='task.wait_action':body+='\nmt2.log.info(result.status)'
        return 'mt2.task.run(function()\n'+indent(body)+'\nend)'
    if name in UI_FRAME:
        if name=='ui.app':return 'local open = false\n\nmt2.events.on("render", function()\n    local app = '+call+'\n    if app.open_requested then open = true end\nend)'
        return 'mt2.events.on("render", function()\n'+indent('local result = '+call)+'\nend)'
    if f['returns']=='nil' or name.startswith('log.') or name in ('events.on','ui.window','input.bind','config.define','config.set','storage.set','content.register','patches.add','patches.remove','events.emit','ui.overlay','ui.notify','storage.remove','data.set','data.insert','data.remove','data.write','data.overlay','timer.after','timer.every','timer.cancel','task.run','task.cancel','mods.export','commands.add'):
        return '\n'.join(setup+[call])
    if f['returns']=='MT2Action' and name not in ('actions.status','task.wait_action'):return '\n'.join(setup+['local action = '+call])
    if name in LOOPS:
        head='for _, row in ipairs('+call+') do';return '\n'.join(setup+[head,'    mt2.log.info('+LOOPS[name]+')','end'])
    result=RESULT_NAME.get(name,'result')
    if any(re.match(r'local (\w+, )*'+result+r'\b',line) for line in setup):result='result'
    return '\n'.join(setup+['local '+result+' = '+call])

def indent(text):return '\n'.join('    '+line if line else line for line in text.split('\n'))

def type_link(kind,types,base='../types.md'):
    """Show a type as code and link the first declared record in it."""
    text='`'+kind.replace('|','\\|')+'`'
    match=re.search(r'MT2\w+',kind)
    return '['+text+']('+base+'#'+match[0].lower()+')' if match and match[0] in types else text

def fields_table(kind,types):
    match=re.search(r'MT2\w+',kind)
    if not match or match[0] not in types:return ''
    rows=''.join('| `'+key.rstrip('?')+'` | '+type_link(re.sub(r'\?$|\|nil$','',value),types)+(' (can be missing)' if key.endswith('?') or value.endswith('?') or 'nil' in value else '')+' |\n' for key,value in types[match[0]].items())
    each='Each entry has' if '[]' in kind else 'The table has'
    return each+' these fields:\n\n| Field | Type |\n| --- | --- |\n'+rows

def link_functions(text,names):
    """Link names such as actors.list in a description to their function page."""
    return re.sub(r'\b(?:mt2\.)?([a-z]+\.[a-z_]+)\b',lambda m:'[`'+m[0]+'`]('+m[1].replace('.','-')+'.md)' if m[1] in names else m[0],text)

def example_capabilities(code,c):
    used={name for name in re.findall(r'mt2\.([a-z]+\.[a-z_]+)',code)}
    return sorted({cap for f in c['functions'] if f['name'][4:] in used for cap in f['capabilities']})

GENERIC_ERROR=re.compile(r'^(Invalid (host )?arguments raise|A required capability|Missing capability)')
DEFAULT_REST=('No implicit persistence','Subscriptions owned by the old','Reads state only','Draws a widget','Owned UI registrations','No registrations')
def body(f,c,lua_literal,signature):
    name=f['name'][4:];types=c['types'];gameplay='gameplay_kind' in f;action=f['returns']=='MT2Action' and name not in ('actions.status','task.wait_action')
    badges=[]
    if f['stability']!='stable-within-api-1':badges.append('Experimental')
    if action and name!='task.wait_action' or name=='time.set':badges.append('Singleplayer only')
    if f['capabilities']:badges.append('Needs '+', '.join('[`'+cap+'`](../capabilities.md#'+cap.replace('.','-')+')' for cap in f['capabilities']))
    text=f['summary']+'\n\n'+(' - '.join(badges)+'\n\n' if badges else '')
    code=snippet(f);names={row['name'][4:] for row in c['functions']};needed=example_capabilities(code,c)
    text+='```lua\n'+code+'\n```\n\n'
    if set(needed)-set(f['capabilities']):text+='Capabilities for this example: '+', '.join('`'+cap+'`' for cap in needed)+'.\n\n'
    if name in NOTES:text+=NOTES[name]+'\n\n'
    text+='## Parameters\n\n'
    if f['parameters']:
        text+='`'+signature(f)+'`\n\n| Name | Type | Default | Meaning |\n| --- | --- | --- | --- |\n'
        for p in f['parameters']:
            default='`'+lua_literal(p.get('default'))+'`' if p.get('optional') else 'required'
            text+='| `'+p['name']+'` | '+type_link(p['type'],types)+' | '+default+' | '+link_functions(p['description'],names-{name}).replace('|','\\|')+' |\n'
    else:text+='None.\n'
    text+='\n## Result\n\n'
    if action:
        native=f.get('native_result','MT2Object');target=type_link(native,types)
        text+='The call returns at once with an [`MT2Action`](../types.md#mt2action) in the state `accepted`. The change happens a moment later, see [Change the world](../../guides/world-actions.md).\n\n'
        if gameplay:text+='- **Confirmed action.result:** '+target+'\n\n'
        else:text+='When it is `confirmed`, `action.object` holds the object.\n\n'
        if gameplay:text+=fields_table(native,types)
    else:
        text+='Returns '+type_link(f['returns'],types)+'.\n\n'+fields_table(f['returns'],types)
    text+='\n## Good to know\n\n'
    if name in UI_DRAW:text+='- Call it inside the function you pass to `mt2.ui.window`.\n'
    elif name in ('data.set','data.insert','data.remove','data.write','data.overlay'):text+='- Call it at the top of `main.lua` or in `start`. The game reads its files once, so a change needs a restart of the game. See [Change game values](../../guides/change-game-values.md).\n'
    elif name in TASK_WAIT:text+='- Call it inside a function you started with [`task.run`](task-run.md).\n'
    elif name in UI_FRAME:text+='- Call it in every `render` event, not inside `mt2.ui.window`.\n'
    elif gameplay and name!='experimental.operations':text+='- Call it while a world is loaded, for example in `world_ready`, `update` or a shortcut. It does not work while a window is drawn, see [Which call goes where](../../guides/how-mods-work.md#which-call-goes-where).\n'
    elif name=='content.register':text+='- Call it at the top of `main.lua`, before a world is loaded.\n'
    elif 'Game-dependent' in f['lifecycle'] or 'loaded world;' in f['lifecycle']:text+='- Call it while a world is loaded. It does not work at the top of `main.lua` or in `start`.\n'
    if not gameplay:
        for key in ('side_effects','persistence'):
            if not f[key].startswith(DEFAULT_REST):text+='- '+link_functions(f[key],names-{name})+'\n'
        for error in f['errors']:
            if not GENERIC_ERROR.match(error):text+='- '+link_functions(error,names-{name})+'\n'
    if name in ('data.get','data.set','data.remove'):text+='- [Selectors](../../guides/change-game-values.md#name-a-value) explains how to name a value.\n'
    if any(p['type'] in HANDLES or p['type']=='MT2Handle' for p in f['parameters']):text+='- Handles are valid until the world is closed. Get them again after `world_ready`.\n'
    text+='- An error message is explained under [Troubleshooting](../../guides/troubleshooting.md).\n'
    text+='- Introduced in Lua API **'+f['since']+'**.'
    if f.get('minimum_framework_version'):text+=' Requires Framework **'+f['minimum_framework_version']+'** or newer.'
    text+='\n'
    if not gameplay:text+='\nComplete mod: [`'+f['example'].rsplit('/',1)[0]+'`](https://github.com/DooDesch-Mods/MMORPGTycoon2-ModFramework/tree/main/'+f['example'].rsplit('/',1)[0]+')\n'
    return text

def index(c,link):
    groups={f['group'] for f in c['functions']};listed=[g for _,names in GROUPS for g in names]
    if groups!=set(listed):raise ValueError('Reference groups differ: '+str(groups^set(listed)))
    text='Every function of Lua API **'+c['api_version']+'** (Framework **'+c['framework_version']+'**). Looking for a feature rather than a function? Start with [What you can mod](../guides/what-you-can-mod.md).\n\n'
    text+='[Events](events.md) | [Types](types.md) | [Capabilities](capabilities.md) | [mod.json](manifests.md) | [Command line](cli.md) | [Native C++ API](native.md)\n\n'
    text+='Functions marked "changes the world" work in singleplayer.\n\n'
    for title,names in GROUPS:
        text+='## '+title+'\n\n'
        for group in names:
            text+='### mt2.'+group+'\n\n'+GROUP_TEXT[group]+'\n\n| Function | |\n| --- | --- |\n'
            for f in c['functions']:
                if f['group']!=group:continue
                writes=' *Changes the world.*' if f['returns']=='MT2Action' and f['name'] not in ('mt2.actions.status','mt2.task.wait_action') or f['name']=='mt2.time.set' else ''
                text+='| [`'+group+'.'+f['name'].split('.')[-1]+'`]('+link(f)+') | '+f['summary']+writes+' |\n'
            text+='\n'
    return text
