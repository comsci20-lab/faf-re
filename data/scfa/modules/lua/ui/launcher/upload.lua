-- Uploading a map or mod of the vault to FAF's vault (FafLibrary_Upload), over the launcher: what goes up and under
-- whose name, a map's ranked flag, then the upload with its outcome (FAF's own words when it refuses).

local LayoutHelpers = import('/lua/maui/layouthelpers.lua')
local Theme = import('/scfa/modules/lua/ui/launcher/theme.lua')
local Widgets = import('/scfa/modules/lua/ui/launcher/widgets.lua')
local C = Theme.Colors
local Scale = Theme.Scale

local current = false

--- Opens the upload of `subject` = {kind = 'map' or 'mod', folder = its folder in the vault, name}.
function Open(launcher, subject)
    if current then
        current.cover:Destroy()
        current = false
    end
    local status = launcher.lastStatus or {}
    local canUpdate = subject.kind == 'mod' and subject.uid and rawget(_G, 'FafLibrary_PreviewModUpdate')
    local cover = Widgets.Modal(launcher.root, 620, canUpdate and 380 or 320)
    local panel = cover.panel
    local view = { cover = cover, subject = subject }
    current = view
    cover.Close = function() view:Close() end
    local x = 26
    local title = Theme.Title(panel, 'Upload to FAF\'s vault', 18, C.text)
    LayoutHelpers.AtLeftTopIn(title, panel, x + (subject.icon and 36 or 0), 22)
    if subject.icon then
        local icon = Widgets.Thumbnail(panel, 28, function() return panel.Left() + Scale(x) end,
            function() return panel.Top() + Scale(19) end)
        icon:ShowPath(subject.icon)
    end
    local text = Theme.Paragraph(panel, 13, C.muted)
    text.Left:Set(title.Left)
    text.Right:Set(function() return panel.Right() - Scale(x) end)
    text.Top:Set(function() return title.Bottom() + Scale(14) end)
    local function Describe(account)
        local login = account.login and account.login ~= '' and account.login or 'your FAF account'
        if view.plan then
            local plan = view.plan
            text:SetText(plan.name .. '  -  Version ' .. plan.published .. '  ->  ' .. plan.version ..
                '\nFolder: ' .. subject.folder .. '  (local version ' .. subject.version .. ')' ..
                '\nNew UID: ' .. plan.uid .. '\n\nFAF will publish this update under ' .. plan.uploader ..
                '. Only the uploaded ZIP gets these changes. Your local mod stays unchanged.', C.muted)
        elseif subject.kind == 'mod' then
            text:SetText(tostring(subject.name or subject.folder) ..
                (subject.version and ('  -  Version ' .. tostring(subject.version)) or '') ..
                '\nFolder: ' .. subject.folder .. '\n\nFAF will publish this mod under ' .. login ..
                ' if accepted. Check that the folder contains only files you want to share with everyone.', C.muted)
        else
            text:SetText('The map ' .. tostring(subject.name or subject.folder) .. ' (folder ' .. tostring(subject.folder) ..
                ') goes up under your FAF name' .. (account.login and account.login ~= '' and (', ' .. account.login) or '') ..
                ', for every FAF player to download. FAF checks it first and may refuse it, saying why.', C.muted)
        end
    end
    Describe(status)
    if subject.kind == 'map' then
        view.ranked = Theme.Checkbox(panel, 'Ranked: games on it count for the ratings', function() end)
        view.ranked.Left:Set(title.Left)
        view.ranked.Top:Set(function() return text.Bottom() + Scale(14) end)
        view.ranked:SetOn(true)
    end
    view.status = Theme.Paragraph(panel, 12, C.subtle)
    view.status.maxLines = canUpdate and 4 or 3
    view.status.Left:Set(title.Left)
    view.status.Right:Set(function() return panel.Right() - Scale(x) end)
    view.status.Top:Set(function() return panel.Bottom() - Scale(canUpdate and 136 or 118) end)
    view.upload = Theme.Button(panel, 'Upload', function() view:Upload() end, 'primary', { icon = 'upload', width = 168 })
    LayoutHelpers.AtRightIn(view.upload, panel, x)
    LayoutHelpers.AtBottomIn(view.upload, panel, 18)
    view.close = Theme.Button(panel, 'Cancel', function() view:Close() end, 'secondary', { width = 130 })
    view.close.Right:Set(function() return view.upload.Left() - Scale(10) end)
    view.close.Top:Set(view.upload.Top)
    if canUpdate then
        view.update = Theme.Button(panel, 'Upload New Version', function() view:Preview() end, 'secondary', { width = 218 })
        view.update.Left:Set(function() return panel.Left() + Scale(x) end)
        view.update.Top:Set(view.upload.Top)
    end

    function view:Preview()
        local account = launcher.lastStatus or {}
        if self.job or self.done or account.lobby ~= 'signedin' then return end
        if self.plan then
            self.plan, self.statusText = nil, nil
            Describe(account)
        else
            local id, why = FafLibrary_PreviewModUpdate({ uid = subject.uid, version = subject.version })
            self.job, self.checking = id, id
            self.statusText = id and 'Checking the published mod and its latest version...' or tostring(why)
        end
        self:Paint()
    end

    function view:Upload()
        if self.job or self.done or (launcher.lastStatus or {}).lobby ~= 'signedin' then return end
        if not rawget(_G, 'FafLibrary_Upload') then
            self.statusText = 'This build can\'t upload.'
        else
            local request = { kind = subject.kind, folder = subject.folder,
                ranked = self.ranked and self.ranked.on or false }
            if self.plan then
                if (launcher.lastStatus or {}).login ~= self.plan.uploader then return end
                request.sourceUid, request.sourceVersion = subject.uid, subject.version
                request.publishedName, request.newUid, request.newVersion = self.plan.name, self.plan.uid, self.plan.version
            end
            local id, why = FafLibrary_Upload(request)
            if id then
                self.job = id
                self.statusText = 'Uploading...'
                LOG('LAUNCHER: uploading the ' .. subject.kind .. ' ' .. subject.folder)
            else
                self.statusText = 'Not uploaded: ' .. tostring(why)
            end
        end
        self:Paint()
    end

    function view:Poll()
        if not self.job then
            local account = launcher.lastStatus or {}
            if account.lobby ~= self.lobby or account.login ~= self.login then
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
            local plan = state and state.state == 'done' and state.data
            if not plan then
                self.statusText = 'Not ready: ' .. tostring(state and state.message or 'no answer')
            elseif account.lobby ~= 'signedin' or account.login ~= self.login or plan.uploader ~= account.login then
                self.statusText = 'Not ready: sign in as the original uploader to update this mod.'
            else
                self.plan = plan
                self.statusText = 'Review the changes above, then confirm to publish.'
            end
            Describe(account)
        elseif state and state.state == 'working' then
            if state.total and state.total > 0 then
                self.statusText = string.format('Uploading %.1f MB...', state.total / 1048576)
            end
        else
            self.job = nil
            self.done = state and state.state == 'done'
            local name = self.plan and (self.plan.name .. ' v' .. self.plan.version) or subject.name
            self.statusText = self.done and ('Uploaded: FAF\'s vault has ' .. tostring(name or subject.folder) ..
                ' now.') or ('Not uploaded: ' .. tostring(state and state.message or 'no answer'))
            LOG('LAUNCHER: upload of ' .. subject.folder .. ': ' .. self.statusText)
        end
        self:Paint()
    end

    function view:Paint()
        local account = launcher.lastStatus or {}
        self.lobby, self.login = account.lobby, account.login
        local signedIn = self.lobby == 'signedin'
        local hint = self.update and 'Already published? Upload New Version checks the vault before you confirm.' or ''
        self.status:SetText(self.statusText or (signedIn and hint or 'Connect to FAF to upload.'),
            (self.statusText and string.find(self.statusText, '^Not ')) and C.bad or
            (self.done and C.good or C.subtle))
        local ready = signedIn and not self.job and not self.done
        self.upload:SetEnabled(ready and (not self.plan or self.plan.uploader == account.login))
        if self.update then
            self.update:SetEnabled(ready)
            self.update:SetLabel(self.plan and 'Back' or 'Upload New Version')
            self.upload:SetLabel(self.plan and 'Confirm' or 'Upload')
        end
        self.close:SetLabel(self.done and 'Close' or 'Cancel')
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
    return view
end

function Current()
    return current
end
