--!strict
-- RBX-002 development-only protocol. Keep this module inside a local Studio
-- plugin. The operator generates and securely retains the world ID, owner
-- capability and gateway bearer token outside source control.
local HttpService = game:GetService("HttpService")
local Persistent = {}
export type Client = { baseUrl: string, token: string, owner: string, worldId: string }
export type Mutation = { route: string, body: string }

local function isHex(s: string, n: number): boolean
    return #s == n and string.match(s, "^[0-9a-f]+$") ~= nil
end

function Persistent.new(token: string, owner: string, worldId: string, port: number?): Client
    assert(#token >= 16 and #token <= 128, "Gateway token required")
    assert(isHex(owner, 64), "Operator-generated 256-bit owner capability required")
    assert(isHex(worldId, 32), "Persistent 128-bit world ID required")
    local p = port or 8765
    assert(p % 1 == 0 and p >= 1024 and p <= 65535, "Invalid port")
    return {baseUrl = "http://127.0.0.1:" .. tostring(p) .. "/v2/worlds/" .. worldId,
        token = token, owner = owner, worldId = worldId}
end

local function request(client: Client, method: string, route: string, body: string?): any
    local options: any = {
        Url = client.baseUrl .. route,
        Method = method,
        Headers = {
            Authorization = "Bearer " .. client.token,
            ["X-Fortress-Owner"] = client.owner,
            ["Content-Type"] = "application/json",
        },
    }
    if body ~= nil then options.Body = body end
    local ok, response = pcall(function() return HttpService:RequestAsync(options) end)
    if not ok then
        error("Transport outcome unknown; resend the exact retained mutation or inspect state")
    end
    if not response.Success then
        error("Gateway returned HTTP " .. tostring(response.StatusCode))
    end
    return HttpService:JSONDecode(response.Body)
end

function Persistent.encodeCreate(config: {number}): string
    -- Preserve the exact serialized bytes if creation may need to be retried.
    assert(#config == 6, "Expected [width,height,levels,workers,seed,profile]")
    return HttpService:JSONEncode(config)
end

function Persistent.create(client: Client, exactBody: string): any
    return request(client, "POST", "", exactBody)
end

function Persistent.state(client: Client): any
    return request(client, "GET", "/state", nil)
end

function Persistent.prepareStep(sequence: number, ticks: number): Mutation
    return {route = "/step", body = HttpService:JSONEncode({sequence, ticks})}
end

function Persistent.prepareCommands(sequence: number, commands: {{number}}): Mutation
    return {route = "/commands", body = HttpService:JSONEncode({sequence, commands})}
end

function Persistent.submit(client: Client, mutation: Mutation): any
    assert(mutation.route == "/step" or mutation.route == "/commands", "Invalid mutation route")
    -- Retain this immutable route/body pair in caller-owned storage until its
    -- result is known. Never recreate from a newer sequence on transport error.
    return request(client, "POST", mutation.route, mutation.body)
end

function Persistent.snapshot(client: Client, chunks: {{number}}): any
    assert(#chunks <= 8, "At most eight chunks in a coherent request")
    -- Use 4294967295 as the unknown version. For an empty refresh use state()
    -- since an empty Luau table may JSON-encode as an object.
    if #chunks == 0 then return Persistent.state(client) end
    return request(client, "POST", "/snapshot", HttpService:JSONEncode(chunks))
end

return Persistent
