# iDisableVanillaAntiCheat

[English README](README.md)

一个给 LeviLamina 服务端用的、用来禁用原版反作弊功能的模组。

## 简介

`iDisableVanillaAntiCheat` 可以按需关闭 MC 原版服务端的反作弊校验，包括移动校正、挖掘、疾跑、潜行、滑翔、游泳、传送、爬行、飞行和挥击音效等。

每个校验都由配置文件里的独立开关控制，想关哪个就关哪个，其余校验保持原样。

## 功能

- 关闭服务端移动校正，直接信任客户端位置
- 关闭服务端挖掘验证
- 疾跑、潜行、滑翔、游泳、爬行、飞行改由客户端自行判定
- 接受客户端的传送确认
- 处理客户端的挥击动作并播放同步音效
- 所有开关都在同一个配置文件里，互不影响
- 目前仅支持服务端，适配 LeviLamina `26.10.x`

## 用法

### 配置

配置文件位于：

```text
plugins/iDisableVanillaAntiCheat/config/config.json
```

配置文件不存在时，插件会在服务端启动时自动生成默认配置。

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

### 配置说明

- `version` 是配置文件版本号，不建议手动修改
- `movement` 关闭服务端移动校正系统，直接采用客户端上报的位置
- `destroy` 关闭服务端挖掘验证（`ServerAuthBlockBreaking`）
- `sprint` 疾跑的开启和停止改由客户端判定
- `sneak` 潜行的开启和停止改由客户端判定
- `glide` 滑翔的开启和停止改由客户端判定
- `swim` 游泳的开启和停止改由客户端判定
- `teleport` 接受客户端的传送确认，并处理积压的排队更新
- `crawl` 爬行的开启和停止改由客户端判定
- `fly` 飞行的开启和停止改由客户端判定
- `sound` 处理客户端的空挥（`MissedSwing`）动作并播放同步音效

## 文件位置

配置文件存放在：

```text
plugins/iDisableVanillaAntiCheat/config/config.json
```

## 安装

> [!CAUTION]
> 以下安装说明仅供参考，请以你的实际服务端环境和发布包为准。

### 服务端

#### 使用 Lip（推荐）

1. 进入你的 Minecraft 服务端目录
2. 执行以下命令：
   ```bash
   lip install github.com/MiracleForest/iDisableVanillaAntiCheat
   ```

#### 手动安装

1. 从 [Releases 页面](https://github.com/MiracleForest/iDisableVanillaAntiCheat/releases) 下载最新发布包
2. 把压缩包内容解压到服务端的 `./plugins` 目录
