-- Unsynced Recoil helper. Put Foundry.lua, Foundry.glsl and the chosen
-- Foundry-RGBA.png or Foundry-RGB.png in LuaUI/Foundry/ in your game.
-- Use this within an existing material or effect draw pass.
--
-- Once at shader setup, with your own vertex and fragment sources:
--   local F = VFS.Include("LuaUI/Foundry/Foundry.lua")
--   local slot = 0  -- pick a free texture unit in your pass
--   local shader = gl.CreateShader({
--       vertex = vertexSource,
--       fragment = "#version 150\n" .. F.fragment .. "\n" .. fragmentBody,
--       uniformInt = {foundryAtlas = slot},
--   })
--   assert(shader, gl.GetShaderLog())
--   local stepLoc = gl.GetUniformLocation(shader, "foundryStep")
--
-- Inside the pass:
--   gl.UseShader(shader)
--   gl.Texture(slot, F.rgba)
--   gl.Uniform(stepLoc, F.step(0, true))
--   -- Draw your construction geometry. Use sampleFoundry(tileUV) in the fragment.
--   -- Or sampleFoundryStaggered(tileUV) for neighbor offsets of 2, 4 or 6 s.
--   gl.Texture(slot, false)
--   gl.UseShader(0)
-- Delete your shader with gl.DeleteShader(shader) on shutdown.
-- For an overlay pass with premultiplied output use GL.ONE and
-- GL.ONE_MINUS_SRC_ALPHA for blending. Restore your pass state afterward.
-- Keep UV and phase continuous across adjacent patches of a single machine.
-- For separate objects try F.step((unitID * 0.618034 % 1) * F.duration, true).
local path = "LuaUI/Foundry/"
local F = {
    fragment = assert(VFS.LoadFile(path .. "Foundry.glsl"), "Missing Foundry.glsl"),
    rgba = path .. "Foundry-RGBA.png",
    rgb  = path .. "Foundry-RGB.png",
    count = 144, fps = 18, duration = 8,
}

local function simSeconds()
    if Spring.GetGameSecondsInterpolated then
        return Spring.GetGameSecondsInterpolated()
    end
    return (Spring.GetGameFrame() + (Spring.GetFrameTimeOffset() or 0)) / (Game.gameSpeed or 30)
end

-- Returns three floats for gl.Uniform. Pass false for one fetch, or supply
-- an explicit third argument in seconds for scrubbing or a per-unit clock.
function F.step(offsetSeconds, interpolate, seconds)
    local t = (seconds or simSeconds()) + (offsetSeconds or 0)
    local f = (t % F.duration) * F.fps
    local i = math.floor(f)
    return i % F.count, (i + 1) % F.count, interpolate and (f - i) or 0
end

-- Stable in Lua 5.1 and later. Pass a model polygon or panel ID, not
-- the GPU triangle index. Adjacent triangles of a panel share one key.
function F.variant(unitID, panelID)
    local x = ((unitID or 0) % 65521) * 4051 + ((panelID or 0) % 65521) * 7919
    x = x % 65521
    return ((x * x + 37 * x + 101) % 65521 + 1) / 65535
end

return F
