#include "Game.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace Core
{
    Game::Game() { reset(); }

    void Game::reset()
    {
        m_selectedMonster = nullptr;
        m_monsters.clear();
        m_monolithe = Monolithe{};
        m_player = Player{};
        m_castAttempts = 0;
        m_waveNumber = 0;
        m_nextWaveIn = 0.f;
        m_waitingForWave = false;
        startNextWave();
    }

    void Game::startNextWave()
    {
        m_selectedMonster = nullptr;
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
        m_waitingForWave = true;
        m_nextWaveIn = waveDelay;
    }

    Monster& Game::spawnMonster(Position position)
    {
        m_waitingForWave = false;
        m_nextWaveIn = 0.f;
        m_monsters.push_back(std::make_unique<Monster>(m_monolithe, position));
        return *m_monsters.back();
    }

    void Game::onUpdate(float deltaTime)
    {
        if (isLost() || !std::isfinite(deltaTime) || deltaTime <= 0.f)
            return;
        if (m_waitingForWave)
        {
            m_nextWaveIn = std::max(0.f, m_nextWaveIn - deltaTime);
            if (m_nextWaveIn == 0.f)
                startNextWave();
            return;
        }
        m_monolithe.onUpdate(deltaTime);
        for (auto& monster : m_monsters)
            monster->onUpdate(deltaTime);
        if (m_selectedMonster && !m_selectedMonster->isAlive())
            m_selectedMonster = nullptr;
        if (isWaveCleared())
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
        if (!m_selectedMonster->isAlive())
            m_selectedMonster = nullptr;
        if (isWaveCleared() && !m_waitingForWave)
            beginIntermission();
        return cast;
    }

    std::size_t Game::castAreaSpell(const Spell& spell, std::span<Destructible* const> targets)
    {
        ++m_castAttempts;
        if (isLost())
            return 0;
        std::vector<Destructible*> ownedTargets;
        for (const auto& monster : m_monsters)
            if (monster->isAlive() && std::find(targets.begin(), targets.end(), monster.get()) != targets.end())
                ownedTargets.push_back(monster.get());
        if (m_monolithe.isAlive() && std::find(targets.begin(), targets.end(), &m_monolithe) != targets.end())
            ownedTargets.push_back(&m_monolithe);
        const auto count = m_player.castSpell(spell, ownedTargets);
        if (isLost())
        {
            m_selectedMonster = nullptr;
            m_waitingForWave = false;
            m_nextWaveIn = 0.f;
            return count;
        }
        if (m_selectedMonster && !m_selectedMonster->isAlive())
            m_selectedMonster = nullptr;
        if (isWaveCleared() && !m_waitingForWave)
            beginIntermission();
        return count;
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
