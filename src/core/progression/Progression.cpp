#include "Progression.hpp"
#include "../Game.hpp"

#include <stdexcept>
#include <utility>

namespace Core
{
    Progression::Progression(const SpellCatalog& catalog, std::optional<std::filesystem::path> path,
                             SpellRewards rewards)
        : m_catalog(catalog)
    {
        configureRewards(std::move(rewards));
        if (path)
        {
            m_store.emplace(std::move(*path), catalog);
            auto result = m_store->load();
            m_loadStatus = result.status;
            if (result.status == StoreStatus::Loaded)
                m_discoveries = std::move(result.discoveries);
        }
    }

    void Progression::configureRewards(SpellRewards rewards)
    {
        m_rejectedRewards.clear();
        const auto unknown = [this](const SpellId& id) {
            if (m_catalog.findSpell(id))
                return false;
            m_rejectedRewards.insert(id);
            return true;
        };
        if (rewards.firstWave && unknown(*rewards.firstWave))
            rewards.firstWave.reset();
        std::erase_if(rewards.bosses, [&](const auto& entry) { return unknown(entry.second); });
        m_rewards = std::move(rewards);
    }

    void Progression::beginRun(std::span<const SpellId> available)
    {
        for (const auto& id : available)
            if (!m_catalog.findSpell(id))
                throw std::invalid_argument("Unknown starting spell '" + id + "'");
        m_firstWaveClaimed = false;
        m_claimedBosses.clear();
        m_run.clear();
        for (const auto& id : available)
        {
            m_run.grant(m_catalog, id);
            m_dirty |= m_discoveries.discoverSpell(m_catalog, id);
        }
        if (m_dirty)
            (void)flush();
    }

    bool Progression::onWaveCleared(const Game& game)
    {
        if (!m_rewards.firstWave || m_firstWaveClaimed || game.getLastClearedWave() == 0)
            return false;
        m_firstWaveClaimed = true;
        return grantSpell(*m_rewards.firstWave);
    }

    bool Progression::onBossDefeated(const Game& game, const std::string& encounter)
    {
        const auto reward = m_rewards.bosses.find(encounter);
        // Untracked encounters are synchronous signals from the caller.
        const bool earned = game.tracksBoss(encounter) ? game.hasDefeatedBoss(encounter) : !game.isLost();
        if (!earned || reward == m_rewards.bosses.end() || !m_claimedBosses.insert(encounter).second)
            return false;
        return grantSpell(reward->second);
    }

    bool Progression::grantSpell(SpellId id)
    {
        const bool available = m_run.grant(m_catalog, id);
        m_dirty |= m_discoveries.discoverSpell(m_catalog, std::move(id));
        if (m_dirty)
            (void)flush();
        return available;
    }

    bool Progression::discoverRecipe(RecipeId id)
    {
        const bool discovered = m_discoveries.discoverRecipe(m_catalog, std::move(id));
        m_dirty |= discovered;
        if (m_dirty)
            (void)flush();
        return discovered;
    }

    bool Progression::flush()
    {
        if (!m_dirty)
            return true;
        if (!m_store)
            return false;
        const auto result = m_store->save(m_discoveries);
        m_saveStatus = result.status;
        if (result.status == StoreStatus::Saved)
            m_dirty = false;
        return !m_dirty;
    }
}
