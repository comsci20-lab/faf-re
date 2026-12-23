-- Added in our engine implementation (issue #729): options that take effect only at a start (Graphics API, the
-- graphics card, the second monitor) restart the game for the player instead of only quitting it: the engine starts
-- it again with the same command line, on the files it runs on (FafOnline_RestartGame). Not in a match, whose game it
-- would end, nor in a game FAF's client started (/gpgnet), whose link to the client a new start wouldn't have.

--- Whether the game can start again by itself here.
function Offered()
    local restart = rawget(_G, 'FafOnline_RestartGame')
    if not restart or HasCommandLineArg('/gpgnet') then
        return false
    end
    if import('/scfa/modules/lua/ui/language.lua').InMatch() then
        return false
    end
    local ok = restart(true)
    return ok and true or false
end

--- The restart button: proceed (the options screen's) saves the options and asks the game to quit; the new start comes
--- after, so it reads them. If it can't start, the game only quits, as the button used to.
function Restart(proceed)
    proceed()
    local ok, why = FafOnline_RestartGame()
    if not ok then
        WARN('Options: the game could not start again by itself: ' .. tostring(why))
    end
end

--- What an options screen's restart dialog offers: the first button's label and its callback. The label has to fit FAF's
--- dialog button, which doesn't grow with it.
function Button(proceed)
    if Offered() then
        return 'Restart now', function()
            Restart(proceed)
        end
    end
    return 'Quit now', proceed
end
