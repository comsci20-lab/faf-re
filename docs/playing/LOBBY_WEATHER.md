# Weather and time of day for the whole game

The host of a lobby can pick the weather and the time of day that everyone in the game sees. It is only a look: sight, speed, damage and everything else the game works out stay the same, and lightning never hurts a unit.

## Picking it

In the lobby, click **Set weather and time** next to the map's picture; once something is picked, that line says what ("Thunderstorm, night"). The page has one row of choices for the weather and one for the time of day, and says in a sentence what the game will look like. Everyone can open it; only the host's clicks count. The same four choices are in the list of game options.

| Weather | What everyone sees |
|---|---|
| Each player's own | The weather of their own video options, as before. This is the default. |
| No weather | A clear sky all game, also for players who have weather on in their options. |
| Rain, Snow, Thunderstorm | That weather all game. |
| Changing | A clear sky takes turns with what **Takes turns** says: rain, storms, snow, rain and storms, or everything. Each spell is as long as **Changes every** says (2, 5, 10, 15 or 20 minutes). The game starts with a clear sky, and the next spell is always another one. |
| The map's own | What the map's author made for it; a clear sky on a map without any. |

| Time of day | What everyone sees |
|---|---|
| Each player's own | The light of their own video options, as before. This is the default. |
| Morning, Noon, Evening, Night | That light all game. Noon is the map's own sun. |
| Day and night | The sun rises and sets while you play. The game starts in the morning, and a whole day takes 10, 20, 30 or 60 minutes. |
| The map's own | The hours the map's author made for it; the map's own sun on a map without any. |

The weather goes by the game's clock, so it starts to rain for all players at the same moment, and again in the replay. Lightning strikes at places and moments that are the same for everyone too. Each picture shows only a few strikes, those near its camera, so one player can see a bolt that another's picture leaves out. Each game draws its own order, so two games on one map don't have the same weather.

## Keeping your own

**Options > Video > Host's weather and time** on Off shows your own **Weather** and **Day and night** instead, whatever the host picked. You can switch it during the game.

Weather needs Direct3D 9, Direct3D 12 or Vulkan. On Direct3D 11 the time of day shows and the weather doesn't; the host isn't told about that.

A strike lights the land in one soft rise and fall, and two strikes are at least 0.7 seconds apart. The console command `ren_Lightning 0` turns the lightning off and keeps the rain.

## Players without it

A player on FAF's own engine, or on an older version of this one, plays along and sees the map as always. Nobody is turned away and the game can start. The page lists these players for the host, and the chat names them when the host picks something.

## For developers

The choices are the game options `ScfaWeather`, `ScfaWeatherMinutes`, `ScfaTimeOfDay` and `ScfaDayMinutes`; the host's lobby adds `ScfaWeatherSeed`, a number drawn for the game. They reach every player with the launch and are in the replay. `src/moho/render/environment/LobbyEnvironment.h` reads them; no simulation code does. The lobby knows who shows them from the peer feature `LobbyWeather` ([PEER_FEATURES.md](../modding/PEER_FEATURES.md)). How they meet a map's environment file and scripts is in [MAP_ENVIRONMENT.md](../modding/MAP_ENVIRONMENT.md).
