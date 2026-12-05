-- Updates of this engine: once a session the launcher reads the engine's releases on GitHub (FafLibrary_Releases) and
-- compares them with the running build (GetEngineInfo().Version: "2026.11.015", "2026.11.013-nightly", or the newest
-- release in a build's history with its commit, "2026.11.015-a48d131"). A newer release of the same channel (releases
-- for a release build, nightlies too for a nightly) shows as a notice; its notes, and those of every release between,
-- open in "What's new" with the download page a click away. After an update the running release's notes show once.
-- The list is read again every hour while the launcher is open.
--
-- With "Update automatically" on (Options, on by default) and a release build installed by setup or by hand, the
-- newest release downloads by itself (FafUpdate_Start: its release.json signature, then the package and setup, each
-- checked) and installs when the game closes, or at once with Restart now (FafUpdate_Install; the engine side is
-- src/moho/app/LauncherUpdates.cpp). A development build, a release without a signed release.json, or the option
-- off: the notice and the download page only.
--
-- The FAF game version FAF plays (/lua/version.lua) is checked against the versions this build's replay checks
-- covered and the engine patches it carries (GetEngineInfo): a version it wasn't tested on shows as a notice.

local LayoutHelpers = import('/lua/maui/layouthelpers.lua')
local Group = import('/lua/maui/group.lua').Group
local Prefs = import('/lua/user/prefs.lua')
local Theme = import('/fafengine/modules/lua/ui/launcher/theme.lua')
local Widgets = import('/fafengine/modules/lua/ui/launcher/widgets.lua')
local C = Theme.Colors
local Scale = Theme.Scale

local kSeenKey = 'fafre_whatsnew_seen' -- the newest version whose notes the player has seen
local kAutoKey = 'fafre_auto_update' -- Options: a new release downloads and installs by itself (default on)
local kRecheckSeconds = 3600

--- Whether a new release downloads and installs by itself: the option, on unless turned off.
function AutoUpdate()
    return Prefs.GetOption(kAutoKey) ~= false
end

--- Whether a GitHub release lists a file of that name.
function HasAsset(release, name)
    for _, asset in (release and release.assets) or {} do
        if asset.name == name then
            return true
        end
    end
    return false
end

--- The FAF game version FAF's files say (/lua/version.lua), or nil.
function FafGameVersion()
    local ok, version = pcall(function() return import('/lua/version.lua').GetVersion() end)
    return ok and tonumber(version) or nil
end

--- A line about the FAF game version against what this build was tested on, or nil when it was tested on it.
--- `info` is GetEngineInfo()'s table; `faf` the version FAF plays.
function VersionNote(info, faf)
    if not info or not faf or not info.TestedGameVersions then
        return nil
    end
    local tested = {}
    for _, version in info.TestedGameVersions do
        if version == faf then
            return nil
        end
        table.insert(tested, tostring(version))
    end
    local latest = info.LatestGameVersion or 0
    if faf > latest then
        return 'FAF plays game version ' .. faf .. ', newer than this build knows (up to ' .. latest .. '). ' ..
            'Games and replays of ' .. faf .. ' may not match the players on FAF\'s own game; update when a release ' ..
            'for it is out.'
    end
    return 'FAF plays game version ' .. faf .. '. This build carries its engine changes, but its replay checks ' ..
        'covered ' .. (tested[1] and table.concat(tested, ', ') or 'no version') .. ' only.'
end

--- A version's numbers {year, month, number} and whether it's a nightly; nil for a build without a release number.
function Parse(version)
    local _, _, year, month, number = string.find(version or '', '^(%d+)%.(%d+)%.(%d+)')
    if not year then
        return nil
    end
    return { tonumber(year), tonumber(month), tonumber(number), nightly = string.find(version, 'nightly') ~= nil,
        exact = string.find(version, '^%d+%.%d+%.%d+$') ~= nil or string.find(version, '^%d+%.%d+%.%d+%-nightly$') ~= nil }
end

--- -1, 0 or 1 as release number a is older than, the same as or newer than b.
function Compare(a, b)
    for i = 1, 3 do
        if a[i] ~= b[i] then
            return a[i] < b[i] and -1 or 1
        end
    end
    return 0
end

--- The releases newer than `running` that a player on its channel would take, newest first.
function Newer(releases, running)
    local mine = Parse(running)
    local list = {}
    if not mine then
        return list
    end
    for _, release in releases or {} do
        local version = Parse(release.tag_name)
        -- A build of a commit after a release ("2026.11.015-a48d131") is past that release already.
        local newer = version and (Compare(version, mine) > 0 or (Compare(version, mine) == 0 and mine.nightly and
            not version.nightly))
        if newer and not release.draft and (mine.nightly or not (release.prerelease or version.nightly)) then
            table.insert(list, release)
        end
    end
    table.sort(list, function(a, b) return Compare(Parse(a.tag_name), Parse(b.tag_name)) > 0 end)
    return list
end

--- A release's notes (GitHub Markdown) as the launcher's text blocks: headings, bullets, paragraphs.
function Blocks(body)
    local blocks = {}
    body = string.gsub(body or '', '\r', '')
    for line in string.gfind(body .. '\n', '([^\n]*)\n') do
        local text = string.gsub(line, '%*%*', '')
        text = string.gsub(text, '`', '')
        text = string.gsub(text, '%[([^%]]*)%]%([^%)]*%)', '%1') -- [words](address) as the words
        local _, _, hashes, heading = string.find(text, '^(#+)%s+(.*)$')
        local _, _, indent, bullet = string.find(text, '^(%s*)[%-%*]%s+(.*)$')
        if heading then
            table.insert(blocks, { style = string.len(hashes) <= 2 and 'h2' or 'h3', text = heading })
        elseif bullet then
            table.insert(blocks, { style = string.len(indent) >= 2 and 'bullet2' or 'bullet', text = bullet })
        elseif string.find(text, '%S') then
            table.insert(blocks, { style = 'text', text = text })
        end
    end
    return blocks
end

local Updates = {}
Updates.__index = Updates

function Updates:Running()
    if self.testVersion then
        return self.testVersion -- a test's stand-in for the build's own version
    end
    local ok, info = pcall(function() return GetEngineInfo() end)
    return ok and info and info.Version or ''
end

function Updates:Check()
    if not rawget(_G, 'FafLibrary_Releases') then
        return
    end
    self.job = FafLibrary_Releases()
    self.failure = nil
end

function Updates:Notify(title, text, action)
    local launcher = self.launcher
    if launcher.notify then
        launcher.notify:Add('update', title, text, action)
    end
end

--- How a downloaded release fits the FAF game version FAF plays (FafUpdate_State's versions from its release.json):
--- '' when it was tested on it, else one sentence saying how far it is from it.
function ReleaseFit(state, faf)
    if not state or not faf then
        return ''
    end
    for _, version in state.testedGameVersions or {} do
        if version == faf then
            return ''
        end
    end
    if (state.latestGameVersion or 0) > 0 and faf > state.latestGameVersion then
        return ' It doesn\'t carry the engine changes of game version ' .. faf .. ', which FAF plays, either.'
    end
    local tested = {}
    for _, version in state.testedGameVersions or {} do
        table.insert(tested, tostring(version))
    end
    return ' Its parity run tested game version ' .. (tested[1] and table.concat(tested, ', ') or 'none') ..
        '; FAF plays ' .. faf .. '.'
end

--- The newest release: downloaded and installed by itself when it can be, else the notice with the download page.
function Updates:Offer(newest)
    local running = self:Running()
    local system = rawget(_G, 'FafUpdate_System') and FafUpdate_System()
    if not AutoUpdate() then
        self.autoWhy = 'Automatic updates are off (Options).'
    elseif not system then
        self.autoWhy = 'This build can\'t update itself.'
    elseif not system.canInstall then
        self.autoWhy = 'This build can\'t update itself: ' .. tostring(system.why) .. '.'
    elseif not (HasAsset(newest, 'release.json') and HasAsset(newest, 'release.json.sig')) then
        self.autoWhy = newest.tag_name .. ' came out before automatic updates.'
    else
        self.autoWhy = nil
    end
    if self.autoWhy then
        LOG('LAUNCHER: updates: ' .. newest.tag_name .. ' by hand: ' .. self.autoWhy)
        if self.offered ~= newest.tag_name then
            self.offered = newest.tag_name
            self:Notify('Update available: ' .. newest.tag_name,
                'You run ' .. running .. '. Click to see what\'s new and where to download it.',
                function() self:Open() end)
        end
        return
    end
    local state = FafUpdate_State()
    if state.key == newest.tag_name and (state.state == 'working' or state.state == 'ready') then
        self.staging = newest.tag_name -- the launcher was made again after a match; the download goes on
        return
    end
    if FafUpdate_Start(newest) then
        if self.failNoted ~= newest.tag_name then
            self.failNoted = nil
        end
        self.staging = newest.tag_name
        self.armed = nil
        self.stageFailure = nil
        LOG('LAUNCHER: updates: downloading ' .. newest.tag_name)
        self:Notify('Downloading ' .. newest.tag_name, 'You run ' .. running .. '. It installs when you close the ' ..
            'game. Click to see what\'s new.', function() self:Open() end)
    elseif state.state == 'ready' then
        self.staging = state.key -- setup waits to install this one; the newer one comes after it
    end
end

--- The download under way: once it's ready, setup is started to install it when the game closes.
function Updates:PollStaging()
    if not self.staging or not rawget(_G, 'FafUpdate_State') then
        return
    end
    local state = FafUpdate_State()
    if state.key ~= self.staging then
        return
    end
    self.stageState = state
    -- nil until setup was started, false when it didn't start: said once, not tried again on every poll.
    if state.state == 'ready' and self.armed == nil then
        local ok, why = FafUpdate_Install(false)
        self.armed = ok and 'exit' or false
        if ok then
            LOG('LAUNCHER: updates: ' .. self.staging .. ' installs when the game closes')
            self.fit = ReleaseFit(state, FafGameVersion())
            LOG('LAUNCHER: updates: ' .. self.staging .. ' against FAF\'s game version:' ..
                (self.fit ~= '' and self.fit or ' tested on it'))
            self:Notify(self.staging .. ' is ready', 'It installs when you close the game. Click to restart now.' ..
                self.fit, function() self:RestartNow() end)
            -- /fafre_update_restart_test: Restart now, as a click on the notice.
            if HasCommandLineArg('/fafre_update_restart_test') then
                self:RestartNow()
            end
        else
            self.stageFailure = why
            WARN('LAUNCHER: updates: setup didn\'t start: ' .. tostring(why))
            self:Notify('Update not installed', tostring(why) .. ' Click for the download page.',
                function() self:Open() end)
        end
    elseif state.state == 'failed' and self.failNoted ~= self.staging then
        self.failNoted = self.staging
        self.stageFailure = state.message
        WARN('LAUNCHER: updates: ' .. self.staging .. ' didn\'t download: ' .. tostring(state.message))
        self:Notify('Update not downloaded', tostring(state.message) .. '. Click for the download page.',
            function() self:Open() end)
    end
end

--- Restart now: setup installs the downloaded release once this game has closed, then starts it again.
function Updates:RestartNow()
    if self.armed ~= 'exit' then
        self:Open()
        return
    end
    local ok, why = FafUpdate_Install(true)
    if not ok then
        self:Notify('Can\'t restart', tostring(why), nil)
        return
    end
    LOG('LAUNCHER: updates: restarting to install ' .. tostring(self.staging))
    if rawget(_G, 'SavePreferences') then
        SavePreferences()
    end
    local launcher = self.launcher
    if launcher.StopSounds then
        launcher:StopSounds()
    end
    if launcher.root then
        launcher.root:Destroy()
    end
    ExitApplication()
end

function Updates:Poll()
    if not self.job then
        self:PollStaging()
        if self.nextCheck and GetSystemTimeSeconds() >= self.nextCheck then
            self:Check()
        end
        return
    end
    local state = FafLibrary_Job(self.job)
    if state and state.state == 'working' then
        return
    end
    self.job = nil
    self.nextCheck = GetSystemTimeSeconds() + kRecheckSeconds
    if not state or state.state ~= 'done' then
        self.failure = state and state.message or 'GitHub didn\'t answer'
        LOG('LAUNCHER: updates: the release list didn\'t load: ' .. tostring(self.failure))
        return
    end
    self.releases = state.data or {}
    local running = self:Running()
    self.newer = Newer(self.releases, running)
    LOG('LAUNCHER: updates: running ' .. running .. ', ' .. table.getn(self.releases) .. ' releases, ' ..
        table.getn(self.newer) .. ' newer' .. (self.newer[1] and (', newest ' .. self.newer[1].tag_name) or ''))
    if self.newer[1] then
        self:Offer(self.newer[1])
    end
    -- The running release's notes once, after an update: the version differs from the one last seen.
    local mine = Parse(running)
    local seen = Parse(Prefs.GetFromCurrentProfile(kSeenKey) or '')
    if mine and mine.exact and seen and Compare(mine, seen) > 0 then
        for _, release in self.releases do
            if release.tag_name == running then
                self:Open({ release }, 'What\'s new in ' .. running)
                break
            end
        end
    end
    if mine and mine.exact and (not seen or Compare(mine, seen) > 0) then
        Prefs.SetToCurrentProfile(kSeenKey, running)
    end
end

--- "What's new": the notes of `list` (the newer releases by default), newest first, with their download pages.
function Updates:Open(list, heading)
    list = list or self.newer or {}
    if self.dialog then
        self.dialog:Destroy()
        self.dialog = nil
    end
    local launcher = self.launcher
    local width, height = Widgets.FrameUnits()
    local cover = Widgets.Modal(launcher.root, 820, math.min(640, height - 60))
    self.dialog = cover
    local panel = cover.panel
    local running = self:Running()
    local newest = list[1]
    local title = Theme.Title(panel, heading or 'What\'s new', 18, C.text)
    LayoutHelpers.AtLeftTopIn(title, panel, 26, 22)
    local note = Theme.Text(panel, newest and heading == nil and ('You run ' .. running .. '; ' .. newest.tag_name ..
        ' is out.') or ('You run ' .. running .. '.'), 13, C.muted)
    note.Left:Set(title.Left)
    note.Top:Set(function() return title.Bottom() + Scale(8) end)
    local close = Theme.Button(panel, '', function() self:Close() end, 'ghost', { icon = 'close', width = 40 })
    LayoutHelpers.AtRightTopIn(close, panel, 16, 16)
    local download = Theme.Button(panel, 'Download page', function()
        if newest and newest.html_url then
            LOG('LAUNCHER: updates: opening ' .. newest.html_url)
            OpenURL(newest.html_url)
        end
    end, 'primary', { icon = 'download', width = 200 })
    LayoutHelpers.AtRightIn(download, panel, 26)
    LayoutHelpers.AtBottomIn(download, panel, 20)
    Theme.SetVisible(download, newest ~= nil and newest.html_url ~= nil and heading == nil)
    local later = Theme.Button(panel, heading and 'Close' or 'Later', function() self:Close() end, 'secondary',
        { width = 120 })
    later.Right:Set(function() return (download:IsHidden() and panel.Right() - Scale(26)) or (download.Left() - Scale(10)) end)
    LayoutHelpers.AtBottomIn(later, panel, 20)
    local hintText = 'Install it the way you installed this build; your settings stay.'
    if self.armed == 'exit' then
        hintText = tostring(self.staging) .. ' is downloaded: it installs when you close the game.' .. (self.fit or '')
    elseif self.staging and self.stageState and self.stageState.state == 'working' then
        local total = self.stageState.total or 0
        hintText = 'Downloading ' .. tostring(self.staging) .. (total > 0 and string.format(' (%d %%)',
            math.floor(100 * (self.stageState.received or 0) / total)) or '') .. '; it installs when you close the game.'
    elseif self.stageFailure then
        hintText = 'The update failed (' .. tostring(self.stageFailure) .. '); install it the way you installed this build.'
    elseif self.autoWhy then
        hintText = self.autoWhy .. ' Install it the way you installed this build; your settings stay.'
    end
    local hint = Theme.Text(panel, hintText, 12, C.subtle)
    hint.Left:Set(title.Left)
    LayoutHelpers.AtVerticalCenterIn(hint, later)
    Theme.SetVisible(hint, heading == nil)
    local document = Widgets.TextView(panel)
    document.Left:Set(title.Left)
    document.Right:Set(function() return panel.Right() - Scale(16) end)
    document.Top:Set(function() return note.Bottom() + Scale(16) end)
    document.Bottom:Set(function() return later.Top() - Scale(14) end)
    document.Width:Set(function() return document.Right() - document.Left() end)
    document.Height:Set(function() return document.Bottom() - document.Top() end)
    local blocks = {}
    for _, release in list do
        local when = rawget(_G, 'FafLibrary_LocalTime') and release.published_at and
            FafLibrary_LocalTime(release.published_at) or release.published_at or ''
        table.insert(blocks, { style = 'h1', text = release.tag_name .. '   ' .. string.sub(tostring(when), 1, 10) })
        for _, block in Blocks(release.body) do
            table.insert(blocks, block)
        end
        table.insert(blocks, { style = 'gap', text = '' })
    end
    if not list[1] then
        blocks = { { style = 'text', text = 'You run the newest release.' } }
    end
    document:SetBlocks(blocks)
    self.shownBlocks = table.getn(blocks)
    LOG('LAUNCHER: updates: what\'s new open, ' .. table.getn(list) .. ' releases, ' .. self.shownBlocks .. ' blocks')
end

function Updates:Close()
    if self.dialog then
        self.dialog:Destroy()
        self.dialog = nil
    end
end

--- Once a start: what the last install by setup came to, and FAF's game version against what this build was tested on.
local startChecked = false

function Updates:StartChecks()
    if startChecked then
        return
    end
    startChecked = true
    if rawget(_G, 'FafUpdate_LastResult') then
        local result = FafUpdate_LastResult()
        if result and not result.ok then
            self:Notify('The update to ' .. tostring(result.tag) .. ' failed',
                tostring(result.message) .. '. The game you run is as it was.', function() self:Open() end)
        end
    end
    -- On a replay's own game files the version is the replay's, on purpose.
    if rawget(_G, 'FafOnline_ReturnInit') and FafOnline_ReturnInit() then
        return
    end
    local ok, info = pcall(function() return GetEngineInfo() end)
    local faf = FafGameVersion()
    local note = ok and VersionNote(info, faf)
    if note then
        LOG('LAUNCHER: updates: ' .. note)
        -- As a notice once per FAF game version and build: the same one each start would only be noise.
        local key = tostring(faf) .. ' ' .. tostring(info and info.Version)
        if Prefs.GetFromCurrentProfile('fafre_version_note') ~= key then
            Prefs.SetToCurrentProfile('fafre_version_note', key)
            self:Notify('Game version ' .. tostring(faf) .. ' not tested', note, function() self:Open() end)
        end
    end
end

function Create(launcher)
    local updates = setmetatable({ launcher = launcher }, Updates)
    updates:StartChecks()
    updates:Check()
    return updates
end
