# iDisableVanillaAntiCheat

[简体中文说明](README.zh.md)

A LeviLamina server mod for disabling the vanilla anti-cheat on your Minecraft server.

## Description

`iDisableVanillaAntiCheat` lets you selectively disable the vanilla server-side anti-cheat checks, including movement correction, block breaking, sprinting, sneaking, gliding, swimming, teleporting, crawling, flying, and swing sounds.

Every check is controlled by an independent switch in the config file, so you only turn off what you need and keep the rest of the validation intact.

## Features

- Disable server-side movement correction and trust client positions
- Disable server-authenticated block breaking
- Let clients control sprinting, sneaking, gliding, swimming, crawling, and flying
- Accept client-side teleport confirmations
- Handle client swing actions and play synchronized sounds
- Independent per-feature switches in one config file
- Server-side only, targeting LeviLamina `26.10.x`

## Usage

### Configuration

The config file is located at:

```text
plugins/iDisableVanillaAntiCheat/config/config.json
```

If the config file does not exist, the plugin generates a default one automatically when the server starts.

```json
{
    "version": 1,
    "movement": false,
    "destroy": false,
    "sprint": false,
    "sneak": false,
    "glide": false,
    "swim": false,
    "teleport": false,
    "crawl": false,
    "fly": false,
    "sound": false
}
```

### Config Notes

- `version` is the config version and should not be changed manually
- `movement` disables the server-side movement correction system and accepts the client position directly
- `destroy` disables server-authenticated block breaking (`ServerAuthBlockBreaking`)
- `sprint` lets the client start and stop sprinting on its own
- `sneak` lets the client start and stop sneaking on its own
- `glide` lets the client start and stop gliding on its own
- `swim` lets the client start and stop swimming on its own
- `teleport` accepts client-side teleport confirmations and flushes queued updates
- `crawl` lets the client start and stop crawling on its own
- `fly` lets the client start and stop flying on its own
- `sound` handles client swing actions (`MissedSwing`) and plays synchronized sounds

## File Location

The config file is stored in:

```text
plugins/iDisableVanillaAntiCheat/config/config.json
```

## Installation

> [!CAUTION]
> This installation guide is for reference only. Please follow your actual server environment and package source.

### Server

#### Using Lip (Recommended)

1. Navigate to your Minecraft server directory
2. Execute the following command:
   ```bash
   lip install github.com/MiracleForest/iDisableVanillaAntiCheat
   ```

#### Manual Installation

1. Download the latest release package from the [Releases page](https://github.com/MiracleForest/iDisableVanillaAntiCheat/releases)
2. Extract the package into your server's `./plugins` directory
