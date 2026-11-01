#pragma once
#include <ll/api/mod/NativeMod.h>
#include <ll/api/reflection/Dispatcher.h>
#include <optional>

namespace ll::memory {
template <class... Ts>
class HookRegistrar;
}

namespace mif::disable_vanilla_anti_cheat {

class iDisableVanillaAntiCheat {
public:
    struct AfterMovementHook;
    struct PlayerActionHook;
    struct HandleTransactionHook;
    struct Config {
        template <typename... Hooks>
        struct Listener {
            using HookRegistrar = ll::memory::HookRegistrar<Hooks...>;
            Listener()          = default;
            ~Listener() { call(false); }
            void call(bool enable) { enable ? HookRegistrar::hook() : HookRegistrar::unhook(); }
        };
        template <std::default_initializable Listener, class Storage = bool, bool CallInit = false>
        using Dispatcher = ll::reflection::Dispatcher<Storage, Listener, CallInit>;
        template <typename... Hooks>
        using HookDispatcher = Dispatcher<Listener<Hooks...>>;
        struct DestroyListener {
            std::optional<bool> mOldValue{};
            DestroyListener() : mOldValue(std::nullopt) {};
            ~DestroyListener() { call(false); }
            void call(bool);
        };

        int                                   version{1};
        HookDispatcher<AfterMovementHook>     movement{false}; // 移动
        Dispatcher<DestroyListener>           destroy{false};  // 挖掘
        HookDispatcher<HandleTransactionHook> place{false};    // 挖掘
        HookDispatcher<PlayerActionHook>      sprint{false};   // 疾跑
        HookDispatcher<PlayerActionHook>      sneak{false};    // 潜行
        HookDispatcher<PlayerActionHook>      glide{false};    // 滑翔
        HookDispatcher<PlayerActionHook>      swim{false};     // 游泳
        HookDispatcher<PlayerActionHook>      teleport{false}; // 传送
        HookDispatcher<PlayerActionHook>      crawl{false};    // 爬行
        HookDispatcher<PlayerActionHook>      fly{false};      // 飞行
        HookDispatcher<PlayerActionHook>      sound{false};    // 同步音效
    };

public:
    static iDisableVanillaAntiCheat& getInstance();

    iDisableVanillaAntiCheat() : mSelf(*ll::mod::NativeMod::current()) {}

    [[nodiscard]] ll::mod::NativeMod& getSelf() const { return mSelf; }
    [[nodiscard]] Config&             getConfig() { return *mConfig; }

    bool load();
    bool enable();
    bool disable();
    bool unload();

private:
    ll::mod::NativeMod&   mSelf;
    std::optional<Config> mConfig;
};

} // namespace mif::disable_vanilla_anti_cheat
