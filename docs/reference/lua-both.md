<!-- Made by tools/docs/lua_api.py from the source and data/lua-api.json: run its `render`, don't edit. -->

# Lua functions: both

Both: available in the simulation and in the interface. 70 functions, 0 of them added by this engine ([only those](lua-added.md)). The text beside a function is the engine's own help line, the one the console command `LUADOC` prints, without the call it starts with. The small line under it has the arguments and what the function returns, with types where they are known: for the game's functions from FAF's annotated engine Lua, for the others from the help line's call or the notes kept for them. A method is called on its object (`unit:GetArmy()`), which is not listed as an argument. The name of a function this engine added or changed leads to its own section: its call with types, each argument and return value, and an example where one is written.

## Global functions

| Function | Help | Added |
|---|---|---|
| `AITarget` | Create a target object |  |
| `Basename` | Return the last component of a path<br><sub>Arguments: `fullPath: FileName`, `stripExtension: boolean` (optional) · Returns: `FileName`</sub> |  |
| `BeginLoggingStats` | Begin logging stats |  |
| `BlueprintLoaderUpdateProgress` |  |  |
| `CreatePrefetchSet` | Create an empty prefetch set<br><sub>Returns: `moho.CPrefetchSet`</sub> |  |
| `CurrentThread` | Get a handle to the running thread for later use with ResumeThread() or KillThread()<br><sub>Returns: `thread?`</sub> |  |
| `Dirname` | Return a path with trailing filename removed<br><sub>Arguments: `fullPath: FileName` · Returns: `string`</sub> |  |
| `DiskFindFiles` | Returns a list of files in a directory<br><sub>Arguments: `directory: FileName`, `pattern: string` · Returns: `FileName[]`</sub> |  |
| `DiskGetFileInfo` | Returns a table describing the given file, or false if the file doesn't exist. info.IsFolder -- true if the filename refers to a folder info.IsReadOnly -- true if file is read-only info.SizeBytes -- size of file in bytes info.LastWriteTime -- timestamp of last write to file<br><sub>Arguments: `filename: FileName` · Returns: `table \| false`</sub> |  |
| `DiskToLocal` | Converts a system path to a local path. Leaves path alone if already local.<br><sub>Arguments: `SysOrLocalPath: FileName` · Returns: `FileName`</sub> |  |
| `doscript` | Run another script. The environment table, if given, will be used for the script's global variables.<br><sub>Arguments: `script: FileName`, `env: table` (optional)</sub> |  |
| `EndLoggingStats` | End logging stats and optionally exit app<br><sub>Arguments: `exit: boolean`</sub> |  |
| `EntityCategoryEmpty` | Test for an empty category<br><sub>Arguments: `category: EntityCategory` · Returns: `boolean`</sub> |  |
| `EntityCategoryGetUnitList` | Get a list of units blueprint names from a category<br><sub>Arguments: `category: EntityCategory` · Returns: `UnitId[]`</sub> |  |
| `EnumColorNames` | Returns a table containing strings of all the color names<br><sub>Returns: `EnumColor[]`</sub> |  |
| `EulerToQuaternion` | Converts euler angles to a quaternion<br><sub>Arguments: `roll: number`, `pitch: number`, `yaw: number` · Returns: `Quaternion`</sub> |  |
| `exists` | &gt; bool -- returns true if the given resource file exists<br><sub>Arguments: `name: FileName`</sub> |  |
| `FileCollapsePath` | Collapse out any intermediate /./ or /../ directory names from a path<br><sub>Arguments: `fullPath: FileName` · Returns: `FileName`</sub> |  |
| `ForkThread` | Spawns a new thread running the given function with the given args.<br><sub>Arguments: `callback: function`, `...: any` · Returns: `thread`</sub> |  |
| `GetCueBank` | Arguments: `sound: SoundHandle` · Returns: `cue: string`, `bank: string` |  |
| `GetMovieDuration` | Arguments: `localFileName: FileName` · Returns: `number` |  |
| `GetVersion` | &gt; string<br><sub>Returns: `VERSION`</sub> |  |
| `IsDestroyed` | Has the c++ object been destroyed?<br><sub>Arguments: `entity: Destroyable` (optional) · Returns: `boolean`</sub> |  |
| `KillThread` | Destroy a thread started with ForkThread()<br><sub>Arguments: `thread: thread`</sub> |  |
| `LOG` | Print a log message |  |
| `MinLerp` | Returns minimal lerp between L and R<br><sub>Arguments: `alpha: number`, `L: Quaternion`, `R: Quaternion` · Returns: `Quaternion`</sub> |  |
| `MinSlerp` | Returns minimal slerp between L and R<br><sub>Arguments: `alpha: number`, `L: Quaternion`, `R: Quaternion` · Returns: `Quaternion`</sub> |  |
| `OrientFromDir` | Arguments: `vector: Vector` · Returns: `Quaternion` |  |
| `PointVector` | Create a point vector(px,py,pz, vx,vy,vz)<br><sub>Arguments: `px: number`, `py: number`, `pz: number`, `vx: number`, `vy: number`, `vz: number` · Returns: `position: Vector`, `velocity: Vector`</sub> |  |
| `Rect` | Create a 2d Rectangle (x0,y0,x1,y1)<br><sub>Arguments: `x0: number`, `y0: number`, `x1: number`, `y1: number` · Returns: `Rectangle`</sub> |  |
| `RegisterBeamBlueprint` | BeamBlueprint { spec } - define a beam effect<br><sub>Arguments: `spec: BeamBlueprint`</sub> |  |
| `RegisterEmitterBlueprint` | EmitterBlueprint { spec } - define a particle emitter<br><sub>Arguments: `spec: EmitterBlueprint`</sub> |  |
| `RegisterMeshBlueprint` | MeshBlueprint { spec } - define mesh properties<br><sub>Arguments: `spec: MeshBlueprint`</sub> |  |
| `RegisterProjectileBlueprint` | ProjectileBlueprint { spec } - define a type of projectile<br><sub>Arguments: `spec: ProjectileBlueprint`</sub> |  |
| `RegisterPropBlueprint` | PropBlueprint { spec } - define a type of prop<br><sub>Arguments: `spec: PropBlueprint`</sub> |  |
| `RegisterTrailEmitterBlueprint` | TrailEmitterBlueprint { spec } - define a polytrail emitter<br><sub>Arguments: `spec: TrailBlueprint`</sub> |  |
| `RegisterUnitBlueprint` | UnitBlueprint { spec } - define a type of unit<br><sub>Arguments: `spec: UnitBlueprint`</sub> |  |
| `ResumeThread` | Resume a thread that had been suspended with SuspendCurrentThread(). Does nothing if the thread was never paused.<br><sub>Arguments: `thread: thread`</sub> |  |
| `RPCSound` | Make a sound parameters object<br><sub>Arguments: `sound: {cue: string, bank: string, cutoff: number}`</sub> |  |
| `SecondsPerTick` | Return how many seconds in a tick<br><sub>Returns: `number`</sub> |  |
| `Sound` | Make a sound parameters object<br><sub>Arguments: `sound: SoundBlueprint` · Returns: `SoundHandle`</sub> |  |
| `SpecFootprints` | Define the footprint types for pathfinding<br><sub>Arguments: `specs: FootprintSpec[]`</sub> |  |
| `SPEW` | Spew to log<br><sub>Arguments: `out: any`, `...: any`</sub> |  |
| `SuspendCurrentThread` | Suspend this thread indefinitely. Some external event must eventually call ResumeThread() to resume it. |  |
| `Trace` | Turns on debug tracing Trace(false) -- turns it off again<br><sub>Arguments: `enable: boolean`</sub> |  |
| `VAdd` | Addition of two vectors<br><sub>Arguments: `a: Vector`, `b: Vector` · Returns: `Vector`</sub> |  |
| `VDiff` | Difference of two vectors<br><sub>Arguments: `a: Vector`, `b: Vector` · Returns: `Vector`</sub> |  |
| `VDist2` | Distance between two 2d points (x1,y1,x2,y2)<br><sub>Arguments: `x1: number`, `y1: number`, `x2: number`, `y2: number` · Returns: `number`</sub> |  |
| `VDist2Sq` | Square of Distance between two 2d points (x1,y1,x2,y2)<br><sub>Arguments: `x1: number`, `y1: number`, `x2: number`, `y2: number` · Returns: `number`</sub> |  |
| `VDist3` | Distance between two 3d points (v1,v2)<br><sub>Arguments: `a: Vector`, `b: Vector` · Returns: `number`</sub> |  |
| `VDist3Sq` | Square of Distance between two 3d points (v1,v2)<br><sub>Arguments: `a: Vector`, `b: Vector` · Returns: `number`</sub> |  |
| `VDot` | Dot product of two vectors<br><sub>Arguments: `a: Vector`, `b: Vector` · Returns: `number`</sub> |  |
| `Vector` | Create a vector (x,y,z)<br><sub>Arguments: `x: number`, `y: number`, `z: number` · Returns: `Vector`</sub> |  |
| `Vector2` | Create a vector (x,y)<br><sub>Arguments: `x: number`, `y: number` · Returns: `Vector2`</sub> |  |
| `VMult` | Multiplication of vector with scalar<br><sub>Arguments: `v: Vector`, `s: number` · Returns: `Vector`</sub> |  |
| `VPerpDot` | Perp dot product of two vectors<br><sub>Arguments: `a: Vector`, `b: Vector` · Returns: `number`</sub> |  |
| `WaitFor` | Suspend this thread until the event is set<br><sub>Arguments: `manipulator: GoalObject`</sub> |  |
| `WARN` | Pop up a warning dialog<br><sub>Arguments: `out: any`, `...: any`</sub> |  |

## CPrefetchSet

| Function | Help | Added |
|---|---|---|
| `CPrefetchSet:Reset` | Takes no arguments |  |
| `CPrefetchSet:Update` | Arguments: `data: {d3d_textures: string[], batch_textures: string[], models: string[], anims: string[]}` |  |

## EntityCategory

| Function | Help | Added |
|---|---|---|
| `EntityCategory:__add` | Generate a category list that is the sum of both categories<br><sub>Arguments: `augend: moho.EntityCategory`, `addend: moho.EntityCategory` · Returns: `moho.EntityCategory`</sub> |  |
| `EntityCategory:__mul` | Generate a category list that is an intersection of cat1 and cat2<br><sub>Arguments: `multiplier: moho.EntityCategory`, `multiplicand: moho.EntityCategory` · Returns: `moho.EntityCategory`</sub> |  |
| `EntityCategory:__sub` | Generate a category list of units that is of cat1 but not of cat2<br><sub>Arguments: `minuend: moho.EntityCategory`, `subtrahend: moho.EntityCategory` · Returns: `moho.EntityCategory`</sub> |  |

## `MATH_` functions

| Function | Help | Added |
|---|---|---|
| `MATH_IRound` | Round a number to the nearest integer<br><sub>Arguments: `number: number` · Returns: `integer`</sub> |  |
| `MATH_Lerp` | Or MATH_Lerp(s, sMin, sMax, a, b) -&gt; number -- linear interpolation from a (at s=0 or s=sMin) to b (at s=1 or s=sMax)<br><sub>Arguments: `s: number`, `a: number`, `b: number` · Returns: `number`</sub> |  |

## `STR_` functions

| Function | Help | Added |
|---|---|---|
| `STR_GetTokens` | Arguments: `string: string`, `delimiter: string` · Returns: `string[]` |  |
| `STR_itox` | Converts an integer into a hexidecimal string<br><sub>Arguments: `int: number` · Returns: `string`</sub> |  |
| `STR_Utf8Len` | Return the number of characters in a UTF-8 string<br><sub>Arguments: `string: string` · Returns: `number`</sub> |  |
| `STR_Utf8SubString` | Return a substring from start to count<br><sub>Arguments: `string: string`, `start: number`, `count: number` · Returns: `string`</sub> |  |
| `STR_xtoi` | Converts a hexidecimal string to an integer<br><sub>Arguments: `string: string` · Returns: `number`</sub> |  |
