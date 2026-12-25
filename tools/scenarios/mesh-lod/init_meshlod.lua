-- Init file for tools/scenarios/1p-meshlod-*.yaml: the local-vault mpemu init
-- (init_mpemu_localvault.lua, next to this file in C:\ProgramData\FAForever\bin, where mpemu
-- reads init files from) plus the benchmark's UI hook, tools/scenarios/mesh-lod/hook, mounted at
-- /meshlod. Copy this file into C:\ProgramData\FAForever\bin; adjust the path below if the
-- repository is elsewhere.
dofile(InitFileDir .. '/init_mpemu_localvault.lua')

table.insert(hook, '/meshlod')
table.insert(path, { dir = 'G:/projects/faf-main/tools/scenarios/mesh-lod/hook', mountpoint = '/meshlod' })
