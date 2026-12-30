-- EPN-VR settings page (UEVR menu > Script UI). The mod itself lives in plugins/epnvr.dll.
local api = uevr.api
local defs, groups, status, asked, message = {}, {}, {}, 0, nil

local buttons = { "Not used", "A (right, lower)", "B (right, upper)", "X (left, lower)", "Y (left, upper)", "Left trigger", "Right trigger", "Left grip", "Right grip", "Left stick press", "Right stick press", "Right stick up", "Right stick down", "Menu button", "Hold A", "Hold B", "Hold X", "Hold Y", "Hold left stick press", "Hold right stick press" }

local function split(s, sep)
    local out = {}
    for part in (s .. sep):gmatch("(.-)" .. sep:gsub("%p", "%%%0")) do out[#out + 1] = part end
    return out
end

uevr.sdk.callbacks.on_lua_event(function(name, data)
    if name ~= "epnvr.state" then return end
    defs, groups, status = {}, {}, {}
    local seen = {}
    for line in data:gmatch("[^\n]+") do
        local f = split(line, "|")
        if f[1] == "#status" then
            for i = 2, #f do status[#status + 1] = f[i] end
        elseif #f >= 8 then
            local d = { key = f[1], kind = f[2], value = tonumber(f[3]), def = tonumber(f[4]), lo = tonumber(f[5]), hi = tonumber(f[6]), label = f[7], group = f[8] }
            defs[#defs + 1] = d
            if not seen[d.group] and d.group ~= "Hidden" then seen[d.group] = true; groups[#groups + 1] = d.group end
        end
    end
end)

local function set(d, v)
    d.value = v
    api:dispatch_custom_event("epnvr.set", d.key .. "=" .. string.format("%.4f", v))
end

uevr.sdk.callbacks.on_draw_ui(function()
    local t = os.clock()
    if t - asked > 1 then asked = t; api:dispatch_custom_event("epnvr.get", "") end
    imgui.text("EPN-VR for Echo Point Nova")
    if #defs == 0 then
        imgui.text("Plugin not answering. Is plugins/epnvr.dll in place and UEVR a recent nightly?")
        return
    end
    imgui.text("Status: " .. table.concat(status, ", "))
    if imgui.button("Reset everything to default") then api:dispatch_custom_event("epnvr.reset", ""); asked = 0 end
    for _, g in ipairs(groups) do
        if imgui.collapsing_header(g) then
            for _, d in ipairs(defs) do
                if d.group == g then
                    local changed, v
                    if d.kind == "b" then
                        changed, v = imgui.checkbox(d.label, d.value > 0)
                        if changed then set(d, v and 1 or 0) end
                    elseif d.kind == "k" then
                        changed, v = imgui.combo(d.label, math.floor(d.value + 0.5) + 1, buttons)
                        if changed then set(d, v - 1) end
                    elseif d.kind == "i" then
                        changed, v = imgui.slider_int(d.label, math.floor(d.value + 0.5), math.floor(d.lo), math.floor(d.hi))
                        if changed then set(d, v) end
                    else
                        changed, v = imgui.slider_float(d.label, d.value, d.lo, d.hi)
                        if changed then set(d, v) end
                    end
                end
            end
        end
    end
end)
