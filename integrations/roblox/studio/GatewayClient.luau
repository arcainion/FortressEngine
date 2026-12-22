--!strict
-- Studio plugin-side feasibility probe; not a live experience client.
-- Place as a ModuleScript in a local Studio plugin. The operator supplies
-- the ephemeral token at runtime. Never put a production secret in source.
local HttpService = game:GetService("HttpService")

local GatewayClient = {}
type Client = {
    baseUrl: string,
    token: string,
}

function GatewayClient.new(token: string, port: number?): Client
    assert(#token >= 16 and #token <= 128, "Invalid gateway token length")
    local p = port or 8765
    assert(p % 1 == 0 and p >= 1024 and p <= 65535, "Invalid gateway port")
    return {baseUrl = "http://127.0.0.1:" .. tostring(p), token = token}
end

function GatewayClient.request(client: Client, method: string, path: string, payload: any?): any
    assert(string.sub(path, 1, 4) == "/v1/", "Invalid gateway route")
    local options = {
        Url = client.baseUrl .. path,
        Method = method,
        Headers = {
            Authorization = "Bearer " .. client.token,
            ["Content-Type"] = "application/json",
        },
    }
    if payload ~= nil then
        (options :: any).Body = HttpService:JSONEncode(payload)
    end
    local ok, response = pcall(function()
        return HttpService:RequestAsync(options)
    end)
    if not ok then
        -- The outcome may be unknown: never blindly resend a mutation.
        error("Gateway transport failed; reconcile the world sequence before retrying")
    end
    if not response.Success then
        error("Gateway returned HTTP " .. tostring(response.StatusCode))
    end
    return HttpService:JSONDecode(response.Body)
end

function GatewayClient.probe(client: Client): any
    local health = GatewayClient.request(client, "GET", "/v1/health", nil)
    assert(health.protocol == 1, "Unexpected gateway protocol")
    local created = GatewayClient.request(client, "POST", "/v1/worlds", {19, 17, 19, 4, 42, 0})
    local path = "/v1/worlds/" .. tostring(created.id)
    local ok, result = pcall(function()
        local start = GatewayClient.request(client, "GET", path .. "/state", nil)
        local receipt = GatewayClient.request(client, "POST", path .. "/commands",
            {start.sequence, {{1, 18, 0, 9}}})
        assert(receipt.results[1] == 0 and not receipt.faulted, "Mining request rejected")
        local moved = GatewayClient.request(client, "POST", path .. "/step", {receipt.sequence, 4})
        assert(moved.native_status == 0 and moved.tick == 4, "Step failed")
        local changed = GatewayClient.request(client, "GET", path .. "/chunk/1/0/0/none", nil)
        assert(changed.changed and #changed.tiles == 4096, "Malformed chunk")
        local unchanged = GatewayClient.request(client, "GET", path .. "/chunk/1/0/0/" .. changed.revision, nil)
        assert(not unchanged.changed and unchanged.tiles == nil, "Conditional chunk failed")
        return {passed = true, abi = health.abi, feature = health.feature, tick = moved.tick}
    end)
    -- Best-effort cleanup, including failed probes.
    local cleaned = pcall(function()
        GatewayClient.request(client, "DELETE", path, nil)
    end)
    assert(cleaned, "Probe cleanup failed; restart local gateway to release the session")
    if not ok then
        error(tostring(result))
    end
    return result
end

return GatewayClient
