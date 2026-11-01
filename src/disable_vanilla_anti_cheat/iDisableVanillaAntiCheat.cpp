#include "disable_vanilla_anti_cheat/iDisableVanillaAntiCheat.h"
#include <ll/api/Config.h>
#include <ll/api/memory/Hook.h>
#include <ll/api/mod/RegisterHelper.h>
#include <ll/api/service/Bedrock.h>
#include <ll/api/utils/ErrorUtils.h>
#include <mc/deps/vanilla_components/ActorDataDirtyFlagsComponent.h>
#include <mc/deps/vanilla_components/ActorDataFlagComponent.h>
#include <mc/entity/components/DepenetrationComponent.h>
#include <mc/entity/components/IPlayerTickPolicy.h>
#include <mc/entity/components/MoveInputComponent.h>
#include <mc/entity/components/ReplayStateComponent.h>
#include <mc/entity/components/ServerPlayerInventoryTransactionComponent.h>
#include <mc/entity/components/ServerPlayerMovementComponent.h>
#include <mc/entity/components/ShouldUpdateBoundingBoxRequestComponent.h>
#include <mc/entity/systems/ServerPlayerInputSystem.h>
#include <mc/entity/systems/ServerPlayerInventoryTransactionSystem.h>
#include <mc/entity/systems/ServerPlayerMovementCorrectionSystem.h>
#include <mc/network/ServerNetworkController.h>
#include <mc/network/ServerNetworkHandler.h>
#include <mc/network/packet/PlayerActionPacket.h>
#include <mc/network/packet/PlayerAuthInputPacket.h>
#include <mc/server/ServerPlayer.h>
#include <mc/world/actor/player/LayeredAbilities.h>
#include <mc/world/actor/player/PlayerMovementSettings.h>
#include <mc/world/actor/provider/SynchedActorDataAccess.h>
#include <mc/world/inventory/transaction/IItemUseTransactionSubject.h>
#include <mc/world/inventory/transaction/ItemUseInventoryTransaction.h>
#include <mc/world/level/Level.h>
#include <optional>

namespace mif::disable_vanilla_anti_cheat {

iDisableVanillaAntiCheat& iDisableVanillaAntiCheat::getInstance() {
    static iDisableVanillaAntiCheat instance;
    return instance;
}

bool iDisableVanillaAntiCheat::load() { return true; }

bool iDisableVanillaAntiCheat::enable() {
    {
        auto path = getSelf().getConfigDir() / u8"config.json";
        try {
            mConfig.emplace();
            ll::config::loadConfig(*mConfig, path);
        } catch (...) {
            getSelf().getLogger().error("Failed to load config file");
            ll::error_utils::printCurrentException(getSelf().getLogger());
        }
        ll::config::saveConfig(*mConfig, path);
    }
    return true;
}

bool iDisableVanillaAntiCheat::disable() {
    mConfig.reset();
    return true;
}

bool iDisableVanillaAntiCheat::unload() { return true; }

LL_REGISTER_MOD(iDisableVanillaAntiCheat, iDisableVanillaAntiCheat::getInstance());

LL_STATIC_HOOK(
    iDisableVanillaAntiCheat::AfterMovementHook,
    HookPriority::Low,
    &ServerPlayerMovementCorrectionSystem::_afterMovementSimulation,
    void,
    UserEntityIdentifierComponent const& userIdentifier,
    Actor&                               actor,
    PlayerAuthInputPacket const&         packet,
    ReplayStateComponent&                replay,
    ActorRotationComponent const*        actorRotation,
    ServerPlayerMovementComponent&       serverPlayerMovement,
    StateVectorComponent&                stateVector,
    BoatMovementComponent const*         boat
) {
    serverPlayerMovement.mAcceptClientPosIfWithinDistanceSq->emplace(5.0f);
    origin(userIdentifier, actor, packet, replay, actorRotation, serverPlayerMovement, stateVector, boat);
}

LL_TYPE_INSTANCE_HOOK(
    iDisableVanillaAntiCheat::HandleTransactionHook,
    HookPriority::Normal,
    ItemUseInventoryTransaction,
    &ItemUseInventoryTransaction::handle,
    InventoryTransactionError,
    IItemUseTransactionSubject&       player,
    ILegacyItemUseTransactionSubject& legacy,
    bool                              isSenderAuthority
) {
    player.setSelectedSlot(mSlot, ContainerID::Inventory);
    mItem->mStackSize = player.getSelectedItem().mCount;
    return origin(player, legacy, isSenderAuthority);
}

void iDisableVanillaAntiCheat::Config::DestroyListener::call(bool enable) {
    auto setting = ll::service::getLevel()
                       .transform(&Level::getPlayerMovementSettings)
                       .transform(&PlayerMovementSettings::ServerAuthBlockBreaking);
    if (!setting.has_value()) return;

    if (enable && !mOldValue) {
        mOldValue                   = *setting;
        const_cast<bool&>(*setting) = false;
    } else if (!enable && mOldValue) {
        const_cast<bool&>(*setting) = *mOldValue;
        mOldValue.reset();
    }
}

LL_TYPE_INSTANCE_HOOK(
    iDisableVanillaAntiCheat::PlayerActionHook,
    HookPriority::Normal,
    ServerNetworkHandler,
    &ServerNetworkHandler::$handle,
    void,
    NetworkIdentifier const&  source,
    PlayerActionPacket const& packet
) {
    origin(source, packet);

    auto processClientAuthPlayerActions = [this](ServerPlayer& player, PlayerActionPacket const& packet) {
        auto& config = getInstance().getConfig();

        switch (packet.mAction) {
        case PlayerActionType::StartSprinting:
            if (config.sprint) {
                player.setSprinting(true);
                break;
            }
            return false;
        case PlayerActionType::StopSprinting:
            if (config.sprint) {
                player.setSprinting(false);
                break;
            }
            return false;
        case PlayerActionType::StartSneaking:
            if (config.sneak) {
                if (auto component = player.mEntityContext->tryGetComponent<MoveInputComponent>()) {
                    component->mFlagValues->set(static_cast<size_t>(MoveInputComponent::Flag::Sneaking), true);
                }
                player.setSneaking(true);
                break;
            }
            return false;
        case PlayerActionType::StopSneaking:
            if (config.sneak) {
                if (auto component = player.mEntityContext->tryGetComponent<MoveInputComponent>()) {
                    component->mFlagValues->set(static_cast<size_t>(MoveInputComponent::Flag::Sneaking), false);
                }
                player.setSneaking(false);
                break;
            }
            return false;
        case PlayerActionType::StartGliding:
            if (config.glide) {
                player.tryStartGliding();
                break;
            }
            return false;
        case PlayerActionType::StopGliding:
            if (config.glide) {
                player.stopGliding();
                break;
            }
            return false;
        case PlayerActionType::StartSwimming:
            if (config.swim) {
                player.startSwimming();
                break;
            }
            return false;
        case PlayerActionType::StopSwimming:
            if (config.swim) {
                player.stopSwimming();
                break;
            }
            return false;
        case PlayerActionType::HandledTeleport: // 完成传送
            if (config.teleport) {
                if (auto component = player.mEntityContext->tryGetComponent<ServerPlayerMovementComponent>();
                    component && component->mServerHasMovementAuthority->test(0)) {
                    if (!component->mQueuedUpdates->empty()) {
                        ServerPlayerInputSystem::transferInteractPackets(component, player.mEntityContext);
                        auto& comp =
                            player.mEntityContext->getOrAddComponent<ServerPlayerInventoryTransactionComponent>();

                        for (auto& movementPacket : *component->mQueuedUpdates) {
                            if (auto& source = movementPacket.mTransactions; !source->empty()) {
                                comp.mCurrentTransactions->insert(
                                    comp.mCurrentTransactions->end(),
                                    std::make_move_iterator(source->begin()),
                                    std::make_move_iterator(source->end())
                                );
                            }
                        }
                    }
                    component->mQueuedUpdates->clear();
                    component->mServerHasMovementAuthority->set(0, false);
                }
                break;
            }
            return false;
        case PlayerActionType::MissedSwing:
            if (config.sound) {
                auto& aabb = player.mBuiltInComponents->mAABBShapeComponent->mAABB;
                player.playSynchronizedSound(
                    SharedTypes::Legacy::LevelSoundEvent::Takeoff,
                    (aabb->max - aabb->min) * 0.5f + aabb->min,
                    -1,
                    false
                );
                break;
            }
            return false;
        case PlayerActionType::StartCrawling:
        case PlayerActionType::StopCrawling:
            if (config.crawl) {
                auto& flagComp  = player.mEntityContext->getOrAddComponent<ActorDataFlagComponent>();
                auto& dirtyComp = player.mEntityContext->getOrAddComponent<ActorDataDirtyFlagsComponent>();

                auto flag = static_cast<size_t>(ActorFlags::Crawling);
                auto value = packet.mAction == PlayerActionType::StartCrawling;

                if (flagComp.mValue.test(flag) != value) {
                    flagComp.mValue.set(flag, value);
                    dirtyComp.mDirtyFlags->set(92);
                }
                player.mEntityContext->tryGetComponent<ShouldUpdateBoundingBoxRequestComponent>()->mUpdate =
                    ShouldUpdateBoundingBoxRequestComponent::UpdateFromDefinition{};
                break;
            }
            return false;
        case PlayerActionType::StartFlying:
            if (config.fly) {
                if (thisFor<NetEventCallback>()->mServerNetworkController->canChangePermission(player)
                    || player.getPlayerGameType() == GameType::Creative
                    || player.getAbilities().getAbility(AbilitiesIndex::MayFly).mValue->mBoolVal) {
                    player.getAbilities().setAbility(AbilitiesIndex::Flying, true);
                }
                break;
            }
            return false;
        case PlayerActionType::StopFlying:
            if (config.fly) {
                player.getAbilities().setAbility(AbilitiesIndex::Flying, false);
                break;
            }
            return false;
        default:
            return false;
        }

        return const_cast<bool&>(packet.mIsHandled) = true;
    };

    if (auto* player = thisFor<NetEventCallback>()->_getServerPlayer(source, packet.mSenderSubId); player) {
        if (auto runtimeId = player->getRuntimeID(); runtimeId == packet.mRuntimeId) {
            if (!processClientAuthPlayerActions(*player, packet)) {
                thisFor<NetEventCallback>()->_processServerAuthPlayerActions(*player, source, packet);
            }
        }
    }
}

} // namespace mif::disable_vanilla_anti_cheat