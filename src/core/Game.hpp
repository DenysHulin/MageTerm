#pragma once

#include "monolithe/Monolithe.hpp"
#include "monsters/Monster.hpp"
#include "player/Player.hpp"

#include <memory>
#include <span>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace Core
{
    // Monsters target the owned monolith. Dead monsters are removed only between
    // waves, after clearing the selection, so selected pointers stay valid.
    class Game
    {
        public:
            explicit Game(float initialMana = 0.f);
            Game(const Game&) = delete;
            Game& operator=(const Game&) = delete;
            Game(Game&&) = delete;
            Game& operator=(Game&&) = delete;

            void reset();
            [[nodiscard]] std::size_t getCastAttempts() const { return m_castAttempts; }
            void onUpdate(float deltaTime);
            Monster& spawnMonster(Position position, const std::string& encounter = {});
            [[nodiscard]] bool hasDefeatedBoss(const std::string& encounter) const;
            [[nodiscard]] bool tracksBoss(const std::string& encounter) const { return m_bosses.contains(encounter); }
            void selectMonster(Monster* monster);
            [[nodiscard]] bool castBasicSpell();
            [[nodiscard]] std::size_t castAreaSpell(const Spell& spell, std::span<Destructible* const> targets);
            // Water Support (triangle): one attempt for the whole gesture. Each owned,
            // living candidate is frozen; only those not already frozen take the free
            // water hit. Duplicates, foreign or dead monsters count once or not at all.
            struct WaterSupport
            {
                std::vector<const Monster*> frozen;       // Every monster frozen, in game order.
                std::vector<const Monster*> firstTouches; // Those not frozen before the cast.
                std::size_t touched = 0;                  // First touches that took the hit.
            };
            static constexpr float waterSupportDamage = 10.f;
            [[nodiscard]] WaterSupport castWaterSupport(std::span<const Monster* const> candidates);
            [[nodiscard]] bool isWaveCleared() const;
            [[nodiscard]] std::size_t getLastClearedWave() const { return m_lastClearedWave; }
            [[nodiscard]] std::size_t getWaveNumber() const { return m_waveNumber; }
            [[nodiscard]] std::size_t getAliveMonsterCount() const;
            [[nodiscard]] float getNextWaveIn() const { return m_nextWaveIn; }
            static constexpr float waveDelay = 4.f;
            [[nodiscard]] bool isLost() const { return !m_monolithe.isAlive(); }
            [[nodiscard]] Monolithe& getMonolithe() { return m_monolithe; }
            [[nodiscard]] const Monolithe& getMonolithe() const { return m_monolithe; }
            [[nodiscard]] const Player& getPlayer() const { return m_player; }
            [[nodiscard]] const Monster* getSelectedMonster() const { return m_selectedMonster; }
            [[nodiscard]] const auto& getMonsters() const { return m_monsters; }
            // Display-only record of burn pulses since the last call, with the life each removed.
            struct BurnPulse { const Destructible* target; float damage; };
            [[nodiscard]] std::vector<BurnPulse> takeBurnPulses() { return std::exchange(m_burnPulses, {}); }

        private:
            void startNextWave();
            void beginIntermission();
            void resolveBurns(double elapsed);
            void finishCombatStep();
            Monolithe m_monolithe;
            std::vector<std::unique_ptr<Monster>> m_monsters;
            // A null pointer records a victory after simultaneous damage, across waves.
            std::unordered_map<std::string, const Monster*> m_bosses;
            float m_initialMana;
            Player m_player;
            std::size_t m_castAttempts = 0;
            Monster* m_selectedMonster = nullptr;
            std::size_t m_waveNumber = 0;
            std::size_t m_lastClearedWave = 0;
            double m_nextWaveIn = 0.f;
            bool m_waitingForWave = false;
            std::vector<BurnPulse> m_burnPulses;
    };
}
