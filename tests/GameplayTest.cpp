#include "Game.hpp"
#include "../src/terminal/GameView.hpp"

#include <ftxui/component/mouse.hpp>
#include <ftxui/screen/screen.hpp>
#include <gtest/gtest.h>
#include <cmath>

namespace
{
    class DamageTarget : public Core::Destructible
    {
        public:
            using Destructible::Destructible;
            int deaths = 0;
        private:
            void onDeath() override { ++deaths; }
    };

    ftxui::Mouse mouse(ftxui::Mouse::Button button, ftxui::Mouse::Motion motion,
                       int x = 17, int y = 12)
    {
        ftxui::Mouse value;
        value.button = button;
        value.motion = motion;
        value.x = x;
        value.y = y;
        return value;
    }
}

TEST(Gameplay, DamageUsesResistanceAndNotifiesDeathOnce)
{
    DamageTarget target{100};
    target.setResistance(Core::Damage::Fire, 50);
    target.onTakingDamage({40, Core::Damage::Fire});
    EXPECT_FLOAT_EQ(target.getLife(), 80);
    target.onTakingDamage({-50, Core::Damage::Normal});
    EXPECT_FLOAT_EQ(target.getLife(), 80);
    target.onTakingDamage({200, Core::Damage::Normal});
    EXPECT_FLOAT_EQ(target.getLife(), 0);
    target.onTakingDamage({20, Core::Damage::Normal});
    EXPECT_EQ(target.deaths, 1);
}

TEST(Gameplay, MonsterMovesTowardMonolithAtSameSpeedAcrossFrameRates)
{
    Core::Monolithe monolithe{{50, 6}};
    Core::Monster oneFrame{monolithe};
    Core::Monster manyFrames{monolithe};
    oneFrame.onUpdate(2);
    for (int i = 0; i < 120; ++i)
        manyFrames.onUpdate(1.f / 60.f);
    EXPECT_EQ(oneFrame.getPosition().x, 13);
    EXPECT_EQ(manyFrames.getPosition().x, oneFrame.getPosition().x);
    EXPECT_EQ(oneFrame.getPosition().y, 6);
    EXPECT_FLOAT_EQ(monolithe.getLife(), 100);
}

TEST(Gameplay, MonsterApproachesFromBothAxesAndDoesNotOvershoot)
{
    Core::Monolithe monolithe{{10, 10}};
    Core::Monster monster{monolithe, {0, 0}};
    monster.onUpdate(1);
    EXPECT_GT(monster.getPosition().x, 0);
    EXPECT_GT(monster.getPosition().y, 0);
    monster.onUpdate(10);
    EXPECT_LT(monster.getPosition().x, 10);
    EXPECT_LT(monster.getPosition().y, 10);
    EXPECT_LT(monolithe.getLife(), 100);
}

TEST(Gameplay, ContactAttackRespectsCooldownAndTravelTime)
{
    Core::Monolithe monolithe{{10, 0}};
    Core::Monster monster{monolithe, {0, 0}};
    monster.onUpdate(1); // Still travelling.
    EXPECT_FLOAT_EQ(monolithe.getLife(), 100);
    monster.onUpdate(1); // First hit on arrival, at x=6.
    EXPECT_EQ(monster.getPosition().x, 6);
    EXPECT_FLOAT_EQ(monolithe.getLife(), 90);
    monster.onUpdate(0.5f);
    EXPECT_FLOAT_EQ(monolithe.getLife(), 90);
    monster.onUpdate(0.5f);
    EXPECT_FLOAT_EQ(monolithe.getLife(), 80);
}

TEST(Gameplay, DeadMonsterCannotMoveAttackOrReceiveAnotherCast)
{
    Core::Monolithe monolithe;
    Core::Monster monster{monolithe};
    Core::Player player;
    for (int i = 0; i < 3; ++i)
        EXPECT_TRUE(player.castBasicSpell(monster));
    EXPECT_FALSE(monster.isAlive());
    const auto position = monster.getPosition();
    monster.onUpdate(100);
    EXPECT_EQ(monster.getPosition().x, position.x);
    EXPECT_FLOAT_EQ(monolithe.getLife(), 100);
    EXPECT_FALSE(player.castBasicSpell(monster));
}

TEST(Gameplay, BasicSpellDamagesOnlySelectedMonsterAndUsesResistance)
{
    Core::Game game;
    auto& first = *game.getMonsters().front();
    auto& second = game.spawnMonster({20, 9});
    EXPECT_FALSE(game.castBasicSpell());
    second.setResistance(Core::Damage::Normal, 50);
    game.selectMonster(&second);
    EXPECT_TRUE(game.castBasicSpell());
    EXPECT_FLOAT_EQ(first.getLife(), 20);
    EXPECT_FLOAT_EQ(second.getLife(), 50);
    EXPECT_FLOAT_EQ(game.getMonolithe().getLife(), 100);
    EXPECT_FLOAT_EQ(game.getPlayer().getMana(), 0);
}

TEST(Gameplay, DeadSelectionClearsAndSceneCanRestart)
{
    Core::Game game;
    game.selectMonster(game.getMonsters().front().get());
    EXPECT_TRUE(game.castBasicSpell());
    EXPECT_EQ(game.getSelectedMonster(), nullptr);
    EXPECT_FALSE(game.isWaveCleared()); // Three other monsters are still alive.
    EXPECT_FALSE(game.castBasicSpell());
    game.reset();
    EXPECT_FALSE(game.isWaveCleared());
    EXPECT_FALSE(game.isLost());
    EXPECT_EQ(game.getSelectedMonster(), nullptr);
    EXPECT_FLOAT_EQ(game.getMonsters().front()->getLife(), 20);
    EXPECT_FLOAT_EQ(game.getMonolithe().getLife(), 100);
}

TEST(Gameplay, CannotSelectForeignMonsterOrCastAfterMonolithDestruction)
{
    Core::Game game;
    Core::Monolithe otherMonolithe;
    Core::Monster otherMonster{otherMonolithe};
    game.selectMonster(&otherMonster);
    EXPECT_EQ(game.getSelectedMonster(), nullptr);
    game.selectMonster(game.getMonsters().front().get());
    game.onUpdate(60);
    EXPECT_TRUE(game.isLost());
    EXPECT_FALSE(game.isWaveCleared());
    EXPECT_FALSE(game.castBasicSpell());
    EXPECT_FLOAT_EQ(game.getMonolithe().getLife(), 0);
}

TEST(Gameplay, InvalidTimeStepsDoNotAdvanceSimulation)
{
    Core::Game game;
    game.onUpdate(-10);
    game.onUpdate(NAN);
    EXPECT_EQ(game.getMonsters().front()->getPosition().x, Core::Arena::center.x);
    EXPECT_EQ(game.getMonsters().front()->getPosition().y, 10);
    EXPECT_FLOAT_EQ(game.getMonolithe().getLife(), 100);
}

TEST(GameView, ClickCastsOnReleaseAndTinyJitterDoesNotDuplicateDamage)
{
    Core::Game game;
    Terminal::GameView view{game};
    auto screen = ftxui::Screen::Create(ftxui::Dimension::Fixed(80), ftxui::Dimension::Fixed(24));
    view.render(screen);
    auto& enemy = game.spawnMonster({60, 35});
    const auto target = view.monsterToScreen(enemy.getPosition());
    EXPECT_TRUE(view.onMouse(mouse(ftxui::Mouse::Left, ftxui::Mouse::Pressed, target.x, target.y)));
    EXPECT_EQ(game.getSelectedMonster(), nullptr);
    EXPECT_FLOAT_EQ(enemy.getLife(), 60);
    view.onMouse(mouse(ftxui::Mouse::Left, ftxui::Mouse::Pressed, target.x + 1, target.y));
    view.onMouse(mouse(ftxui::Mouse::Left, ftxui::Mouse::Released, target.x, target.y));
    ASSERT_NE(game.getSelectedMonster(), nullptr);
    EXPECT_FLOAT_EQ(game.getSelectedMonster()->getLife(), 40);
    EXPECT_FALSE(view.getLastRecognition());
    const auto empty = view.toScreen({0, 0});
    view.onMouse(mouse(ftxui::Mouse::Left, ftxui::Mouse::Pressed, empty.x, empty.y));
    view.onMouse(mouse(ftxui::Mouse::Left, ftxui::Mouse::Released, empty.x, empty.y));
    EXPECT_FLOAT_EQ(game.getSelectedMonster()->getLife(), 20);
}

TEST(GameView, RightButtonWheelAndClicksWithoutTargetDoNoDamage)
{
    Core::Game game;
    Terminal::GameView view{game};
    auto screen = ftxui::Screen::Create(ftxui::Dimension::Fixed(80), ftxui::Dimension::Fixed(24));
    view.render(screen);
    view.onMouse(mouse(ftxui::Mouse::Right, ftxui::Mouse::Pressed));
    view.onMouse(mouse(ftxui::Mouse::WheelUp, ftxui::Mouse::Pressed));
    view.onMouse(mouse(ftxui::Mouse::Left, ftxui::Mouse::Pressed, view.toScreen({0, 0}).x, view.toScreen({0, 0}).y));
    EXPECT_FLOAT_EQ(game.getMonsters().front()->getLife(), 20);
    EXPECT_EQ(game.getSelectedMonster(), nullptr);
}

TEST(GameView, SmallTerminalBlocksClicksAndRenderingShowsCurrentHealth)
{
    Core::Game game;
    Terminal::GameView view{game};
    auto small = ftxui::Screen::Create(ftxui::Dimension::Fixed(40), ftxui::Dimension::Fixed(10));
    view.render(small);
    EXPECT_FALSE(view.isReady());
    view.onMouse(mouse(ftxui::Mouse::Left, ftxui::Mouse::Pressed));
    EXPECT_FLOAT_EQ(game.getMonsters().front()->getLife(), 20);
    view.restart();
    auto screen = ftxui::Screen::Create(ftxui::Dimension::Fixed(80), ftxui::Dimension::Fixed(24));
    view.render(screen);
    auto& enemy = game.spawnMonster({60, 35});
    const auto target = view.monsterToScreen(enemy.getPosition());
    view.onMouse(mouse(ftxui::Mouse::Left, ftxui::Mouse::Pressed, target.x, target.y));
    view.onMouse(mouse(ftxui::Mouse::Left, ftxui::Mouse::Released, target.x, target.y));
    // The press on the small window was still held across the restart.
    EXPECT_FLOAT_EQ(enemy.getLife(), 60);
    view.onMouse(mouse(ftxui::Mouse::Left, ftxui::Mouse::Pressed, target.x, target.y));
    view.onMouse(mouse(ftxui::Mouse::Left, ftxui::Mouse::Released, target.x, target.y));
    screen.Clear();
    view.render(screen);
    EXPECT_NE(screen.ToString().find("40/60 PV"), std::string::npos);
}
