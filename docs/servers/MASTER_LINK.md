# Working under a master server

The master server is where players meet: rooms, operators and trust levels. It is run privately and isn't part of this repository. An operator runs this repository's control service (`tools/cmd/control-service`) as their control plane. The plane follows the operator's game hosts, makes machines for them ([PROVISIONING.md](PROVISIONING.md)), and starts the games of the rooms the master gives it. This page is the plane's side of that link.

The plane only ever calls the master. The master needs no address of the plane's and no credential for it, so a plane can sit behind NAT.

## The operator's key

```
control-service keygen --out operator.key
```

This writes an Ed25519 private key (PKCS#8 PEM, mode 0600) and prints the public key as `ed25519:<base64>` together with its key id. The private key never leaves the plane. The master keeps only the public key. The master's operators read the operator's public key and grant it a trust level. A new operator gets no players until the master's admins accept them.

`control-service keygen --public --out operator.key` prints the public key of an existing file again.

## Configuration

```yaml
master:
  url: https://master.example.org
  name: eu-plane          # this plane's name at the master
  key_file: operator.key
  regions: [eu]           # the regions it serves; empty: its hosts' regions
  heartbeat_seconds: 15
```

## Signed requests

Every call carries

```
Authorization: Scfa-Sig key=<key id>,ts=<unix seconds>,nonce=<32 hex>,sig=<base64url>
```

`sig` is an Ed25519 signature of the text below, built with these values:

- `<path and query>`: the request's path, plus `?` and its query when it has one.
- `<ts>` and `<nonce>`: the same values the header carries.
- The last line: the hex SHA-256 of the request body.

```
scfa-sig-v1
<METHOD>
<path and query>
<ts>
<nonce>
<hex SHA-256 of the body>
```

The key id is the hex of the first 16 bytes of the SHA-256 of the raw public key. The master refuses a request whose time is more than two minutes from its own clock, and a nonce it has already seen in that window. [tools/opsig](../../tools/opsig) implements both sides.

## Calls

| Call | Body | Answer |
|---|---|---|
| `PUT /api/v1/planes/<name>`, every heartbeat | `{"version", "regions":[{"region","hosts","free_games","games","provisioning","max_hosts","can_provision","game_versions":[{"version","hosts","free_games"}],"provision_version"}]}` | `{"status","level","heartbeat_seconds"}` |
| `GET /api/v1/planes/<name>/work?wait=25`, a long poll | none | `{"launches":[{"room","region","name","map","game_version","seats":[{"uid","name","faction","team"}],"options"}], "demand":[{"region","game_version","rooms","seats"}]}` |
| `POST /api/v1/planes/<name>/rooms/<room>` | `{"state":"handed","host","request","join":{"<FAF id>":"/connectserver …"}}` or `{"state":"failed","error"}` | `{"ok":true}` |

In the heartbeat:

- `free_games` counts the games the region's reachable hosts can start now through their player-hosting pools.
- `provisioning` counts the machines being made in that region.
- `game_versions` says which FAF game version (such as 3841) those hosts and free games have. A host that doesn't say its version is counted in `hosts` and `free_games` only. `provision_version` is the version of the machines the plane makes ([PROVISIONING.md](PROVISIONING.md), `game_version`), and is absent when the configuration doesn't say.

In the work answer:

- `demand` is the rooms the master reserved on this plane, for each region and game version. The provisioner keeps capacity for them. When the master hasn't answered for 2 minutes, the last demand no longer counts, so a master that went away doesn't keep machines up.
- `game_version` is the game version the room's players have. The game's server and its players must have the same game data, or the game desyncs, so a room goes only to a host with that version.
- Each launch becomes a player's request on the region's host with the most free games, among the hosts with the room's game version. When the region has none, the launch fails with a reason that names the versions its hosts have. The plane waits for that request's lobby, then hands back every player's join line, keyed by FAF id. The master gives each player only their own line.

A launch the master sends again is followed, not made again: the plane keeps each room's request under `launch:<room>` in its store. A launch that fails cancels its request on the host and drops that record, so the master may send the room to this plane again.

The heartbeat answer's `status` is the operator's standing at the master. While it is `suspended` or `banned`, the plane makes no new machine (it still removes idle ones). The same holds while the master refuses the plane's calls: a revoked or unknown key (401), a ban (403), or a plane name or count it won't take (409). The overview then shows `refused`, and the work poll waits longer after each refusal, up to a minute.
