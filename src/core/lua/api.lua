-- SPDX-License-Identifier: MIT
-- The mt2 table every Lua mod sees. CMake embeds this file into the Framework and appends the
-- generated gameplay functions, which use the local `call` below.
local invoke, reference, traceback = _mt2_call, _mt2_reference, _mt2_traceback
local patch_add, patch_remove = _mt2_patch_add, _mt2_patch_remove
local on, off, owner = _mt2_on, _mt2_off, _mt2_owner
_mt2_call, _mt2_reference, _mt2_traceback, _mt2_patch_add, _mt2_patch_remove = nil, nil, nil, nil, nil
_mt2_on, _mt2_off, _mt2_owner = nil, nil, nil

local require_local = require
require = function(name)
    local module, problem = require_local(name)
    if problem then error(problem, 2) end
    return module
end

-- Raises host errors at the line in the mod that called the API function.
local function call(operation, arguments)
    local result, problem = invoke(operation, arguments or {})
    if problem then error(problem, 2) end
    return result
end

local function check_function(value, name)
    if type(value) ~= 'function' then error(name .. ' must be a function', 3) end
end

mt2 = {}

mt2.log = {}
for _, level in ipairs({'debug', 'info', 'warn', 'error'}) do
    mt2.log[level] = function(message) return call('log', {level = level, message = tostring(message)}) end
end
print = function(...)
    local parts = {}
    for i = 1, select('#', ...) do parts[i] = tostring(select(i, ...)) end
    mt2.log.info(table.concat(parts, '\t'))
end

mt2.report = {problem = function(reason) return call('report.problem', {reason = tostring(reason)}) end}

mt2.events = {
    on = on,
    off = off,
    emit = function(name, data) return call('events.emit', {name = name, data = data}) end
}

mt2.config = {
    define = function(key, schema) return call('config.define', {key = key, schema = schema}) end,
    get = function(key) return call('config.get', {key = key}) end,
    set = function(key, value) return call('config.set', {key = key, value = value}) end
}

mt2.storage = {
    get = function(key, default, scope) return call('storage.get', {key = key, default = default, scope = scope or 'profile'}) end,
    set = function(key, value, scope) return call('storage.set', {key = key, value = value, scope = scope or 'profile'}) end,
    remove = function(key, scope) return call('storage.remove', {key = key, scope = scope or 'profile'}) end,
    keys = function(scope) return call('storage.keys', {scope = scope or 'profile'}) end
}

mt2.files = {
    text = function(path) return call('files.text', {path = path}) end,
    json = function(path) return call('files.json', {path = path}) end,
    list = function(folder) return call('files.list', {folder = folder or ''}) end
}

mt2.json = {
    encode = function(value, pretty) return call('json.encode', {value = value, pretty = pretty or false}) end,
    decode = function(text) return call('json.decode', {text = text}) end
}

mt2.data = {
    read = function(path) return call('data.read', {path = path}) end,
    list = function(folder) return call('data.list', {folder = folder or ''}) end,
    get = function(path, selector) return call('data.get', {path = path, selector = selector}) end,
    set = function(path, selector, value)
        if type(value) ~= 'function' then return call('data.set', {path = path, selector = selector, value = value}) end
        local values = call('data.get', {path = path, selector = selector})
        for index, old in ipairs(values) do
            local new = value(old, index)
            if new ~= nil then values[index] = new end
        end
        return call('data.set_each', {path = path, selector = selector, values = values})
    end,
    insert = function(path, selector, text) return call('data.insert', {path = path, selector = selector or '', text = text}) end,
    remove = function(path, selector) return call('data.remove', {path = path, selector = selector}) end,
    write = function(path, text) return call('data.write', {path = path, text = text}) end,
    overlay = function(folder) return call('data.overlay', {folder = folder}) end,
    changes = function() return call('data.changes') end
}

-- A function another mod or the console can call. Arguments travel by position, so nil stays nil.
local function exported(callback)
    return reference(function(packed)
        local values = {}
        for i = 1, packed.count do values[i] = packed['a' .. i] end
        return callback(table.unpack(values, 1, packed.count))
    end)
end

mt2.mods = {
    list = function() return call('mods.list') end,
    get = function(id) return call('mods.get', {id = id}) end,
    export = function(name, callback)
        check_function(callback, 'callback')
        return call('mods.export', {name = name, reference = exported(callback)})
    end,
    call = function(id, name, ...)
        local packed = {count = select('#', ...)}
        for i = 1, packed.count do packed['a' .. i] = select(i, ...) end
        return call('mods.call', {id = id, name = name, arguments = packed})
    end
}

mt2.commands = {
    add = function(name, help, callback)
        check_function(callback, 'callback')
        return call('commands.add', {name = name, help = help, reference = exported(callback)})
    end
}

mt2.world = {
    status = function() return call('world.status') end,
    region = function(x, z) return call('world.region', {x = x, z = z}) end,
    simulation = function() return call('world.simulation') end,
    software = function() return call('world.software') end
}

mt2.objects = {
    list = function(limit) return call('objects.list', {limit = limit or 100}) end,
    get = function(handle) return call('objects.get', {handle = handle}) end,
    building = function(handle) return call('objects.building', {handle = handle}) end,
    selected = function() return call('objects.selected') end,
    persist = function(handle) return call('objects.persist', {handle = handle}) end,
    resolve = function(id) return call('objects.resolve', {id = id}) end
}

mt2.camera = {
    get = function() return call('camera.get') end,
    focus = function(x, y, z, distance) return call('camera.focus', {x = x, y = y, z = z, distance = distance}) end
}

mt2.time = {
    get = function() return call('time.get') end,
    set = function(paused, speed) return call('time.set', {paused = paused, speed = speed or 1}) end,
    clock = function() return call('time.clock') end
}

mt2.actions = {
    place = function(definition, x, y, z) return call('actions.place', {definition = definition, x = x, y = y, z = z}) end,
    move = function(handle, x, y, z) return call('actions.move', {handle = handle, x = x, y = y, z = z}) end,
    remove = function(handle) return call('actions.remove', {handle = handle}) end,
    status = function(id) return call('actions.status', {id = id}) end
}

mt2.input = {
    bind = function(name, key, callback)
        check_function(callback, 'callback')
        call('input.bind', {name = name, key = key})
        return on('input', function(event)
            if event.name == name and event.owner == owner then callback(event) end
        end)
    end,
    down = function(key) return call('input.down', {key = key}) end
}

-- One update subscription drives all timers of the mod and exists only while a timer does.
local timers, timer_order, next_timer, timer_token = {}, {}, 1, nil
local function run_timers()
    local now = call('time.clock')
    local due = {}
    for _, id in ipairs(timer_order) do
        local timer = timers[id]
        if timer and timer.due <= now then due[#due + 1] = id end
    end
    for _, id in ipairs(due) do
        local timer = timers[id]
        if timer then
            if timer.interval then timer.due = math.max(timer.due + timer.interval, now)
            else timers[id] = nil end
            timer.callback()
        end
    end
    local kept = {}
    for _, id in ipairs(timer_order) do if timers[id] then kept[#kept + 1] = id end end
    timer_order = kept
    if #kept == 0 and timer_token then off(timer_token); timer_token = nil end
end
local function add_timer(seconds, callback, interval)
    if type(seconds) ~= 'number' or seconds < 0 or seconds ~= seconds then error('seconds must be a number from 0', 2) end
    check_function(callback, 'callback')
    local id = next_timer
    next_timer = next_timer + 1
    timers[id] = {due = call('time.clock') + seconds, callback = callback, interval = interval}
    timer_order[#timer_order + 1] = id
    if not timer_token then timer_token = on('update', run_timers) end
    return id
end
mt2.timer = {
    after = function(seconds, callback) return add_timer(seconds, callback) end,
    every = function(seconds, callback) return add_timer(seconds, callback, seconds) end,
    cancel = function(id)
        local found = timers[id] ~= nil
        timers[id] = nil
        return found
    end
}

-- A task is a coroutine that yields a function; that function arranges the next resume.
local tasks, next_task = {}, 1
local function resume(id, ...)
    local thread = tasks[id]
    local ok, arrange = coroutine.resume(thread, ...)
    if not ok then
        tasks[id] = nil
        error(traceback(thread, arrange), 0)
    end
    if coroutine.status(thread) == 'dead' then tasks[id] = nil return end
    local function wake(...) if tasks[id] == thread then resume(id, ...) end end
    if type(arrange) == 'function' then arrange(wake) else mt2.timer.after(0, wake) end
end
local function wait_for(arrange)
    if not coroutine.isyieldable() then error('Waiting works only inside mt2.task.run', 2) end
    return coroutine.yield(arrange)
end
mt2.task = {
    run = function(callback, ...)
        check_function(callback, 'callback')
        local id = next_task
        next_task = next_task + 1
        tasks[id] = coroutine.create(callback)
        resume(id, ...)
        return id
    end,
    cancel = function(id)
        local found = tasks[id] ~= nil
        tasks[id] = nil
        return found
    end,
    wait = function(seconds)
        return wait_for(function(wake) mt2.timer.after(seconds or 0, function() wake() end) end)
    end,
    wait_event = function(name, timeout)
        return wait_for(function(wake)
            local token, timer
            token = on(name, function(event)
                off(token)
                if timer then mt2.timer.cancel(timer) end
                wake(event)
            end)
            if timeout then timer = mt2.timer.after(timeout, function() off(token) wake(nil) end) end
        end)
    end,
    wait_action = function(receipt)
        local result = call('actions.status', {id = receipt.id})
        while result.status == 'accepted' do
            local event = mt2.task.wait_event('action_completed')
            if event.id == receipt.id then result = event end
        end
        return result
    end
}

mt2.tools = {
    add = function(tool) return call('tools.add', tool) end,
    on = function(id, callback)
        check_function(callback, 'callback')
        return on('tool', function(event) if event.tool == id then callback(event) end end)
    end,
    state = function(id) return call('tools.state', {id = id}) end,
    update = function(id, changes) return call('tools.update', {id = id, changes = changes}) end,
    things = function(id, things) return call('tools.things', {id = id, things = things}) end
}

local function drawn(options, draw)
    check_function(draw, 'draw')
    return on('render', function()
        local ok, problem = true, nil
        if call('ui.begin', options) then ok, problem = pcall(draw) end
        call('ui.end')
        if not ok then error(problem, 0) end
    end)
end
mt2.ui = {
    app = function(options) return call('ui.app', options) end,
    native = function(options) return call('ui.native', options) end,
    alert = function(title, text, style) return call('ui.alert', {title = title, text = text, style = style or 'info'}) end,
    add_rows = function(place, rows) return call('ui.add_rows', {place = place, rows = rows}) end,
    rows = function(place, rows) return call('ui.rows', {place = place, rows = rows}) end,
    document = function(document) return call('ui.document', {document = document}) end,
    window = function(title, draw, options)
        options = options or {}
        return drawn({title = title, width = options.width, height = options.height}, draw)
    end,
    overlay = function(anchor, draw) return drawn({title = 'overlay ' .. tostring(anchor), anchor = anchor}, draw) end,
    notify = function(text, seconds) return call('ui.notify', {text = tostring(text), seconds = seconds or 4}) end,
    text = function(text) return call('ui.text', {text = tostring(text)}) end,
    heading = function(text) return call('ui.heading', {text = tostring(text)}) end,
    separator = function() return call('ui.separator') end,
    same_line = function() return call('ui.same_line') end,
    tooltip = function(text) return call('ui.tooltip', {text = tostring(text)}) end,
    progress = function(fraction, label) return call('ui.progress', {value = fraction, label = label}) end,
    button = function(label) return call('ui.button', {label = label}) end,
    checkbox = function(label, value) return call('ui.checkbox', {label = label, value = value}) end,
    number = function(label, value, min, max) return call('ui.number', {label = label, value = value, min = min, max = max}) end,
    input = function(label, value) return call('ui.input', {label = label, value = value}) end,
    choice = function(label, value, options) return call('ui.choice', {label = label, value = value, options = options}) end,
    color = function(label, value) return call('ui.color', {label = label, value = value}) end,
    table = function(columns, rows) return call('ui.table', {columns = columns, rows = rows}) end
}

mt2.content = {register = function(definitions) return call('content.register', {definitions = definitions}) end}

mt2.patches = {
    add = function(spec, callbacks)
        local result, problem = patch_add(spec, callbacks)
        if problem then error(problem, 2) end
        return result
    end,
    remove = function(id)
        local result, problem = patch_remove(id)
        if problem then error(problem, 2) end
        return result
    end,
    targets = function() return call('patches.targets') end,
    status = function() return call('patches.status') end
}
