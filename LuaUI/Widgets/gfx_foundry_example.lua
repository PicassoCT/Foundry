-- LuaUI/Widgets/gfx_foundry_example.lua
-- Put Foundry.lua, Foundry.glsl, Window.vert, Window.frag and Foundry-RGBA.png
-- in LuaUI/Foundry/. Enable this widget, select a unit and zoom in.
function widget:GetInfo()
    return {
        name = "Foundry window demo",
        desc = "Show a recessed fabrication bay above the first selected unit",
        author = "Foundry",
        layer = 0,
        enabled = false,
    }
end

local folder = "LuaUI/Foundry/"
local F, shader, vao, vbo, texture
local threshold, depth, tiles, debugMode = 90, 0.19, 1.17, 0

function widget:Shutdown()
    if vao then vao:Delete() end
    if vbo then vbo:Delete() end
    if shader then gl.DeleteShader(shader) end
    vao, vbo, shader = nil, nil, nil
end

local waveSeconds = 3.84  -- 2.56 to 4.96 s of working time before subsidence

local function stop(reason)
    Spring.Echo("[Foundry] " .. tostring(reason))
    widget:Shutdown()
    widgetHandler:RemoveWidget(widget)
end

function widget:Initialize()
    if not (gl.GetVBO and gl.GetVAO and gl.CreateShader) then
        return stop("Recoil GL4 support required")
    end
    local ok, module = pcall(VFS.Include, folder .. "Foundry.lua")
    if not ok or not module then return stop(module or "Missing Foundry.lua") end
    F = module
    local vert = VFS.LoadFile(folder .. "Window.vert")
    local frag = VFS.LoadFile(folder .. "Window.frag")
    texture = VFS.FileExists(F.rgba) and F.rgba or F.rgb
    if not (vert and frag and VFS.FileExists(texture)) then
        return stop("Check LuaUI/Foundry/ for the shaders and an atlas")
    end
    frag = frag:gsub("/%*FOUNDRY%*/", function() return F.fragment end)
    shader = gl.CreateShader({
        vertex = vert, fragment = frag, uniformInt = {foundryAtlas = 0},
    })
    if not shader then return stop(gl.GetShaderLog()) end
    vao, vbo = gl.GetVAO(), gl.GetVBO(GL.ARRAY_BUFFER, false)
    if not (vao and vbo) then return stop("Could not allocate geometry") end
    vbo:Define(6, {{id = 0, name = "uv", size = 2}})
    vbo:Upload({0,0, 1,0, 1,1,  0,0, 1,1, 0,1})
    vao:AttachVertexBuffer(vbo)
end

-- Pass XYZ triples for the top left corner and two full edge vectors.
-- For triangle ABC use A, B-A, C-A, true. For a parallelogram omit true.
-- Both triangles of a quad share one UV domain and one size decision.
local function drawFace(origin, axisU, axisV, triangle, variant, detailTriangle)
    gl.Uniform("uOrigin", origin[1], origin[2], origin[3])
    gl.Uniform("uAxisU", axisU[1], axisU[2], axisU[3])
    gl.Uniform("uAxisV", axisV[1], axisV[2], axisV[3])
    gl.Uniform("uTriangle", triangle and 1 or 0)
    gl.Uniform("uVariant", variant or 0)
    gl.Uniform("uDetailedTriangle", detailTriangle and 1 or 0)
    vao:DrawArrays(GL.TRIANGLES, 6)
end

function widget:DrawWorld()
    local id = Spring.GetSelectedUnits()[1]
    if not id or not Spring.IsUnitVisible(id, nil, true) then return end
    local x,y,z = Spring.GetUnitViewPosition(id, true)
    if not x then return end
    local radius = Spring.GetUnitRadius(id) or 20
    local half = math.max(64, radius * 1.25)
    local w,h = Spring.GetViewGeometry()
    local t = Spring.GetGameSecondsInterpolated and Spring.GetGameSecondsInterpolated()
        or (Spring.GetGameFrame() + (Spring.GetFrameTimeOffset() or 0)) / (Game.gameSpeed or 30)

    gl.PushAttrib()
    gl.DepthTest(true)
    gl.DepthMask(false)
    gl.Culling(false)
    gl.Blending(false)
    gl.UseShader(shader)
    if gl.Texture(0, texture) then  -- default trilinear mip chain, capped by Foundry.glsl
        gl.UniformMatrix("uVP", "viewprojection")
        gl.Uniform("uEye", Spring.GetCameraPosition())
        gl.Uniform("uViewport", w, h)
        gl.Uniform("uTime", t % F.duration)
        gl.Uniform("foundryStep", F.step(0, true, t))
        gl.Uniform("uThreshold", threshold)
        gl.Uniform("uColor", 0.34, 0.39, 0.44)
        gl.Uniform("uDepth", depth)
        gl.Uniform("uTiles", tiles)
        gl.Uniform("uDebug", debugMode)
        local _,_,_,_,built = Spring.GetUnitHealth(id)
        -- The two passes use the same material clock, including through the grilles.
        gl.Uniform("uWaveSeconds", waveSeconds)
        gl.Uniform("uLayered", 1)
        gl.Uniform("uConstruction", built or 1)  -- housing gauge and wall lights

        -- Replace this demo panel with the game's world-space face(s).
        drawFace({x-half, y+radius+4, z-half}, {2*half,0,0}, {0,0,2*half}, false, F.variant(id, 1))
    end
    gl.Texture(0, false)
    gl.UseShader(0)
    gl.PopAttrib()
end
