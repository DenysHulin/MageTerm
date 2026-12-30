#include "Game.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>
#include <stdexcept>

namespace Core
{
    Game::Game(float initialMana) : m_initialMana(initialMana) { reset(); }

    void Game::reset()
    {
        m_selectedMonster = nullptr;
        m_monsters.clear();
        m_bosses.clear();
        m_monolithe = Monolithe{};
        m_player = Player{m_initialMana};
        m_castAttempts = 0;
        m_waveNumber = 0;
        m_lastClearedWave = 0;
        m_nextWaveIn = 0.f;
        m_waitingForWave = false;
        m_burnPulses.clear();
        startNextWave();
    }

    void Game::startNextWave()
    {
        m_selectedMonster = nullptr;
        // Pending pulses must not name a removed monster.
        std::erase_if(m_burnPulses, [this](const BurnPulse& pulse) { return pulse.target != &m_monolithe; });
        m_monsters.clear();
        m_waitingForWave = false;
        m_nextWaveIn = 0.f;
        ++m_waveNumber;
        const auto count = std::min<std::size_t>(3 + m_waveNumber, 12);
        const float life = 20.f + 5.f * float(m_waveNumber - 1);
        constexpr float speed = 2.7f;
        constexpr float pi = std::numbers::pi_v<float>;
        const float offset = -pi / 2.f + float((m_waveNumber - 1) % 16) * pi / 8.f;
        for (std::size_t i = 0; i < count; ++i)
        {
            const float angle = offset + 2.f * pi * float(i) / float(count);
            const Position position{Arena::center.x + int(std::lround(Arena::spawnRadius * std::cos(angle))),
                                    Arena::center.y + int(std::lround(Arena::spawnRadius * std::sin(angle)))};
            m_monsters.push_back(std::make_unique<Monster>(m_monolithe, position, life, speed));
        }
    }

    void Game::beginIntermission()
    {
        m_selectedMonster = nullptr;
        // All damage at this instant has resolved and the monolith survived.
        // Later pulses in the same frame cannot revoke this milestone.
        m_lastClearedWave = m_waveNumber;
        m_waitingForWave = true;
        m_nextWaveIn = waveDelay;
    }

    Monster& Game::spawnMonster(Position position, const std::string& encounter)
    {
        if (!encounter.empty() && tracksBoss(encounter))
            throw std::invalid_argument("Duplicate boss encounter");
        m_waitingForWave = false;
        m_nextWaveIn = 0.f;
        m_monsters.push_back(std::make_unique<Monster>(m_monolithe, position));
        if (!encounter.empty())
            m_bosses.emplace(encounter, m_monsters.back().get());
        return *m_monsters.back();
    }

    bool Game::hasDefeatedBoss(const std::string& encounter) const
    {
        const auto it = m_bosses.find(encounter);
        return it != m_bosses.end() && !it->second;
    }

    void Game::onUpdate(float deltaTime)
    {
        if (!std::isfinite(deltaTime) || deltaTime <= 0.f)
            return;
        if (isLost())
        {
            finishCombatStep();
            return;
        }

        double remaining = deltaTime;
        while (remaining > 0. && !isLost())
        {
            // Float frames that sum to waveDelay may stop a few float ulps of
            // the delay short of it, above the frame snap. Within one ulp, the
            // frame reaches the deadline so events due then resolve first.
            constexpr double intermissionTolerance = waveDelay * std::numeric_limits<float>::epsilon();
            if (m_waitingForWave && m_nextWaveIn <= remaining + intermissionTolerance)
                remaining = std::max(remaining, m_nextWaveIn);
            double nextEvent = m_waitingForWave ? m_nextWaveIn : std::numeric_limits<double>::infinity();
            if (m_monolithe.isBurning())
                nextEvent = std::min(nextEvent, m_monolithe.m_burn.next);
            for (const auto& monster : m_monsters)
            {
                if (monster->isAlive())
                    nextEvent = std::min(nextEvent, monster->timeToAttack());
                if (monster->isBurning())
                    nextEvent = std::min(nextEvent, monster->m_burn.next);
            }

            // Input deltas are floats. Snap only at the frame boundary so
            // 100 x 0.01f reaches the same instant as 1.f, including motion.
            const double step = nextEvent <= remaining + std::numeric_limits<float>::epsilon()
                ? nextEvent : remaining;
            // Contact at this boundary belongs to every monster alive on
            // entry, even if a simultaneous pulse kills it or the monolith.
            const bool intermission = m_waitingForWave;
            if (intermission)
                m_nextWaveIn -= step;
            else
            {
                m_monolithe.onUpdate(float(step));
                for (auto& monster : m_monsters)
                    if (monster->isAlive())
                        monster->advance(step);
            }
            resolveBurns(step);
            finishCombatStep();
            if (intermission && !isLost() && m_nextWaveIn <= 1e-9)
                startNextWave();
            remaining -= step;
        }
    }

    void Game::resolveBurns(double elapsed)
    {
        std::vector<Destructible*> due;
        const auto advance = [&](Destructible& target) {
            if (!target.isBurning())
                return;
            target.m_burn.next -= elapsed;
            if (target.m_burn.next <= 1e-9)
                due.push_back(&target);
        };
        advance(m_monolithe);
        for (auto& monster : m_monsters)
            advance(*monster);

        // Spread before removing lethal sources. Newly ignited neighbors
        // cannot be due now, and other sources skip them in this same pass.
        for (const auto& source : m_monsters)
        {
            if (!source->m_burn.canSpread || source->m_burn.next > 1e-9)
                continue;
            for (auto& neighbor : m_monsters)
                if (neighbor->isAlive() && !neighbor->isBurning() &&
                    source->distanceTo(*neighbor) <= 2. + 1e-9)
                    neighbor->ignite(false);
        }
        for (auto* target : due)
        {
            auto& burn = target->m_burn;
            burn.canSpread = false;
            --burn.remaining;
            burn.next = 1.;
            const float before = target->getLife();
            target->onTakingDamage({2.f, Damage::Fire});
            m_burnPulses.push_back({target, before - target->getLife()});
        }
    }

    void Game::finishCombatStep()
    {
        if (isLost())
        {
            m_monolithe.m_burn = {};
            for (auto& monster : m_monsters)
                monster->m_burn = {};
            m_selectedMonster = nullptr;
            m_waitingForWave = false;
            m_nextWaveIn = 0.;
            return;
        }
        for (auto& [encounter, boss] : m_bosses)
            if (boss && !boss->isAlive())
                boss = nullptr;
        if (m_selectedMonster && !m_selectedMonster->isAlive())
            m_selectedMonster = nullptr;
        if (!m_waitingForWave && isWaveCleared())
            beginIntermission();
    }

    void Game::selectMonster(Monster* monster)
    {
        const bool owned = std::any_of(m_monsters.begin(), m_monsters.end(),
            [monster](const auto& candidate) { return candidate.get() == monster; });
        m_selectedMonster = owned && monster->isAlive() ? monster : nullptr;
    }

    bool Game::castBasicSpell()
    {
        ++m_castAttempts;
        if (isLost() || !m_selectedMonster)
            return false;
        const bool cast = m_player.castBasicSpell(*m_selectedMonster);
        finishCombatStep();
        return cast;
    }

    CastResult Game::castAreaSpell(const Spell& spell, std::span<Destructible* const> targets)
    {
        ++m_castAttempts;
        if (isLost())
            return {};
        std::vector<Destructible*> ownedTargets;
        for (const auto& monster : m_monsters)
            if (monster->isAlive() && std::find(targets.begin(), targets.end(), monster.get()) != targets.end())
                ownedTargets.push_back(monster.get());
        if (m_monolithe.isAlive() && std::find(targets.begin(), targets.end(), &m_monolithe) != targets.end())
            ownedTargets.push_back(&m_monolithe);
        const auto result = m_player.castSpell(spell, ownedTargets);
        finishCombatStep();
        return result;
    }

    Game::WaterSupport Game::castWaterSupport(std::span<const Monster* const> candidates)
    {
        ++m_castAttempts;
        WaterSupport result;
        if (isLost())
            return result;
        // Freeze every candidate before the hit, so a renewal never deals damage.
        std::vector<Destructible*> firstTouches;
        for (auto& monster : m_monsters)
        {
            if (!monster->isAlive() || std::find(candidates.begin(), candidates.end(), monster.get()) == candidates.end())
                continue;
            if (!monster->isSlowed())
            {
                firstTouches.push_back(monster.get());
                result.firstTouches.push_back(monster.get());
            }
            monster->applyWaterSlow();
            result.frozen.push_back(monster.get());
        }
        // Free water hit: no burn, no mana cost.
        result.touched = m_player.castSpell(Spell{{waterSupportDamage, Damage::Water}}, firstTouches).touched;
        finishCombatStep();
        return result;
    }

    std::size_t Game::getAliveMonsterCount() const
    {
        return std::count_if(m_monsters.begin(), m_monsters.end(),
            [](const auto& monster) { return monster->isAlive(); });
    }

    bool Game::isWaveCleared() const
    {
        return !isLost() && getAliveMonsterCount() == 0;
    }
}
