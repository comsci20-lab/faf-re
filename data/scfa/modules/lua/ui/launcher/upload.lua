-- Uploading a map or mod of the vault to FAF's vault (FafLibrary_Upload), over the launcher: what goes up and under
-- whose name, a map's ranked flag, then the upload with its outcome (FAF's own words when it refuses).

local Theme = import('/scfa/modules/lua/ui/launcher/theme.lua')
local T = import('/scfa/modules/lua/ui/launcher/lang.lua').T
EngineSays = import('/scfa/modules/lua/ui/launcher/lang.lua').EngineSays
local Widgets = import('/scfa/modules/lua/ui/launcher/widgets.lua')
local UI = import('/scfa/modules/lua/ui/core/ui.lua')
local C = Theme.Colors
local Scale = Theme.Scale

local current = false

--- Opens the upload of `subject` = {kind = 'map' or 'mod', folder = its folder in the vault, name}.
function Open(launcher, subject)
    if current then
        current.cover:Destroy()
        current = false
    end
    local canUpdate = subject.kind == 'mod' and subject.uid and rawget(_G, 'FafLibrary_PreviewModUpdate')
    local view = { subject = subject }
    current = view
    local x = 26
    local children = {
        { 'title', id = 'title', text = T("Upload to FAF's vault"), size = 18,
            at = { left = x + (subject.icon and 36 or 0), top = 22 } },
    }
    if subject.icon then
        table.insert(children, { 'custom', make = function(panel)
            local icon = Widgets.Thumbnail(panel, 28, function() return panel.Left() + Scale(x) end,
                function() return panel.Top() + Scale(19) end)
            icon:ShowPath(subject.icon)
        end })
    end
    local name, folder = tostring(subject.name or subject.folder), tostring(subject.folder)
    table.insert(children, { 'paragraph', id = 'text', style = 'muted',
        at = { alignLeft = 'title', right = x, below = 'title', gap = 14 } })
    if subject.kind == 'map' then
        table.insert(children, { 'custom', id = 'ranked', make = function(panel)
            return Theme.Checkbox(panel, T('Ranked: games on it count for the ratings'), function() end)
        end, at = { alignLeft = 'title', below = 'text', gap = 14 } })
    end
    table.insert(children, { 'paragraph', id = 'status', size = 12, color = C.subtle, maxLines = canUpdate and 4 or 3,
        at = { alignLeft = 'title', right = x, topFromBottom = canUpdate and 136 or 118 } })
    table.insert(children, { 'button', id = 'upload', label = T('Upload'), kind = 'primary', icon = 'upload', width = 160,
        at = { right = x, bottom = 18 }, onClick = function() view:Upload() end })
    table.insert(children, { 'button', id = 'close', label = T('Cancel'), kind = 'secondary', width = 130,
        at = { leftOf = 'upload', gap = 10, alignTop = 'upload' }, onClick = function() view:Close() end })
    if canUpdate then
        table.insert(children, { 'button', id = 'update', label = T('Upload New Version'), kind = 'secondary', width = 238,
            at = { left = x, alignTop = 'upload' }, onClick = function() view:Preview() end })
    end
    local cover, dialog = UI.Dialog(launcher.root, { width = 620, height = canUpdate and 380 or 320, children = children })
    view.cover = cover
    cover.Close = function() view:Close() end
    local n = dialog.nodes
    view.ranked, view.status, view.upload, view.close, view.update = n.ranked, n.status, n.upload, n.close, n.update
    if view.ranked then
        view.ranked:SetOn(true)
    end

    local function Describe(account)
        local login = account.login and account.login ~= '' and account.login or ''
        if view.plan then
            local plan = view.plan
            n.text:SetText(T('%s  -  Version %s  ->  %s\nFolder: %s  (local version %s)\nNew UID: %s\n\n' ..
                'FAF will publish this update under %s. Only the uploaded ZIP gets these changes. ' ..
                'Your local mod stays unchanged.', plan.name, plan.published, plan.version, folder, subject.version,
                plan.uid, plan.uploader), C.muted)
        elseif subject.kind == 'mod' then
            local version = subject.version and T('  -  Version %s', subject.version) or ''
            n.text:SetText(T('%s%s\nFolder: %s\n\nFAF will publish this mod under %s if accepted. ' ..
                'Check that the folder contains only files you want to share with everyone.',
                name, version, folder, login ~= '' and login or T('your FAF account')), C.muted)
        else
            n.text:SetText(T('The map %s (folder %s) goes up under your FAF name%s, for every FAF ' ..
                'player to download. FAF checks it first and may refuse it, saying why.', name, folder,
                login ~= '' and (', ' .. login) or ''), C.muted)
        end
    end
    Describe(launcher.lastStatus or {})

    function view:Preview()
        local account = launcher.lastStatus or {}
        if self.job or self.done or account.lobby ~= 'signedin' then return end
        if self.plan then
            self.plan, self.statusText = nil, nil
            Describe(account)
        else
            self.server = account.server
            local id, why = FafLibrary_PreviewModUpdate({ uid = subject.uid, version = subject.version })
            self.job, self.checking = id, id
            self.failed = not id
            self.statusText = id and T('Checking the published mod and its latest version...') or T('Not ready: %s', tostring(why))
        end
        self:Paint()
    end

    function view:Upload()
        if self.existing and not self.plan then return end
        if self.job or self.done or (launcher.lastStatus or {}).lobby ~= 'signedin' then return end
        if not rawget(_G, 'FafLibrary_Upload') then
            self.statusText = T("This build can't upload.")
            self.failed = true
        else
            local request = { kind = subject.kind, folder = subject.folder,
                ranked = self.ranked and self.ranked.on or false }
            if self.plan then
                local account = launcher.lastStatus
                if account.login ~= self.login or account.server ~= self.server then return end
                request.sourceUid, request.sourceVersion = subject.uid, subject.version
                request.publishedName, request.newUid, request.newVersion = self.plan.name, self.plan.uid, self.plan.version
            end
            local id, why = FafLibrary_Upload(request)
            self.failed = not id
            if id then
                self.job = id
                self.statusText = T('Uploading...')
                LOG('LAUNCHER: uploading the ' .. subject.kind .. ' ' .. subject.folder)
            else
                self.statusText = T('Not uploaded: %s', EngineSays(why))
            end
        end
        self:Paint()
    end

    function view:Poll()
        if not self.job then
            local account = launcher.lastStatus or {}
            if account.lobby ~= self.lobby or account.login ~= self.login or account.server ~= self.server then
                self.server = account.server
                if not self.done then self.plan, self.statusText = nil, nil end
                Describe(account)
                self:Paint()
            end
            return
        end
        local state = FafLibrary_Job(self.job)
        if self.checking then
            if state and state.state == 'working' then return end
            self.job, self.checking = nil, nil
            local account = launcher.lastStatus or {}
            local data = state and state.state == 'done' and state.data
            local plan = self.pendingPlan or data
            local matched = plan and plan.uploader == account.login
            local changed = account.lobby ~= 'signedin' or account.login ~= self.login or account.server ~= self.server
            -- A lobby login can differ from the name returned by the vault. Verify the
            -- uploader relationship for this UID against the authenticated API account.
            if plan and not changed and not matched and rawget(_G, 'FafLibrary_Api') then
                if not self.pendingPlan then
                    self.pendingPlan = plan
                    self.job = FafLibrary_Api('/me')
                elseif not self.playerId then
                    local me = data and data.data
                    self.playerId = me and (me.id or (me.attributes and me.attributes.userId))
                    if self.playerId and string.find(subject.uid, '^[%w%-_]+$') then
                        self.job = FafLibrary_Api('/data/modVersion', { filter = 'uid=="' .. subject.uid .. '"',
                            include = 'mod,mod.uploader', ['page[size]'] = '1' })
                    end
                else
                    local source = data and data.data and data.data[1]
                    local mod = source and source.attributes and source.attributes.uid == subject.uid and
                        source.relationships and source.relationships.mod and source.relationships.mod.data
                    if mod then
                        for _, row in (data.included or {}) do
                            if row.type == mod.type and row.id == mod.id then
                                local owner = row.relationships and row.relationships.uploader
                                local id = owner and owner.data and owner.data.id
                                matched = id and tostring(id) == tostring(self.playerId)
                            end
                        end
                    end
                end
                if self.job then
                    self.checking = self.job
                    return
                end
            end
            self.pendingPlan, self.playerId = nil, nil
            if not plan then
                self.statusText = T('Not ready: %s', tostring(state and state.message or T('no answer')))
            elseif changed then
                self.statusText = T('Not ready: sign in as the original uploader to update this mod.')
            elseif not matched then
                self.statusText = T('Could not verify ownership of %s. Vault uploader: %s. Signed in: %s.',
                    tostring(plan.name), tostring(plan.uploader), tostring(account.login))
            else
                self.plan = plan
                self.statusText = T('Review the changes above, then confirm to publish.')
            end
            self.failed = not self.plan
            Describe(account)
        elseif state and state.state == 'working' then
            if state.total and state.total > 0 then
                self.statusText = T('Uploading %.1f MB...', state.total / 1048576)
            end
        else
            self.job = nil
            self.done = state and state.state == 'done'
            local name = self.plan and (self.plan.name .. ' v' .. self.plan.version) or subject.name
            self.statusText = self.done and T("Uploaded: FAF's vault has %s now.", tostring(name or subject.folder))
                or T('Not uploaded: %s', EngineSays(state and state.message or T('no answer')))
            if self.done and subject.kind == 'mod' then
                self.statusText = T('Submitted. Check the vault status in Installed.')
                -- The preferences file is a Lua chunk. Only identifier-safe names can
                -- be top-level assignments. Keep arbitrary logins and UIDs inside a table.
                if subject.uid and self.login and rawget(_G, 'SetPreference') and rawget(_G, 'GetPreference') then
                    local submissions = GetPreference('scfa_vault_submissions') or {}
                    submissions[self.login .. ':' .. subject.uid] = self.plan and self.plan.version or subject.version
                    SetPreference('scfa_vault_submissions', submissions)
                end
                if launcher.modsView and launcher.modsView.vaultCheck then
                    launcher.modsView.vaultCheck.expires = 0
                end
            elseif self.update and not self.plan and state and state.message and
                string.find(state.message, '422', 1, true) and string.find(state.message, 'already exists', 1, true) then
                self.existing = true
                self:Preview()
                return
            end
            self.failed = not self.done
            LOG('LAUNCHER: upload of ' .. subject.folder .. ': ' .. self.statusText)
        end
        self:Paint()
    end

    function view:Paint()
        local account = launcher.lastStatus or {}
        self.lobby, self.login = account.lobby, account.login
        local signedIn = self.lobby == 'signedin'
        local hint = self.update and T('Already published? Upload New Version checks the vault before you confirm.') or ''
        self.status:SetText(self.statusText or (signedIn and hint or T('Connect to FAF to upload.')),
            (self.statusText and self.failed) and C.bad or
            (self.done and C.good or C.subtle))
        local ready = signedIn and not self.job and not self.done
        self.upload:SetEnabled(ready and (not self.existing or self.plan ~= nil) and (not self.plan or (self.login == account.login and self.server == account.server)))
        if self.update then
            self.update:SetEnabled(ready)
            self.update:SetLabel(self.plan and T('Back') or T('Upload New Version'))
            self.upload:SetLabel(self.plan and T('Confirm') or T('Upload'))
        end
        self.close:SetLabel(self.done and T('Close') or T('Cancel'))
    end

    function view:Close()
        if current == view then
            current = false
        end
        cover:Destroy()
    end

    cover:SetNeedsFrameUpdate(true)
    cover.OnFrame = function(self, delta)
        view:Poll()
    end
    view:Paint()
    local check = launcher.modsView and launcher.modsView.vaultCheck
    if canUpdate and check and check.exists and check.uid == subject.uid and check.login == view.login then
        view.existing = true
        view:Preview()
    end
    return view
end

function Current()
    return current
end
