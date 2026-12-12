# Physics2D — drop through a platform

A fixed-step simulation with an orange player, two platforms and a removable
collection of blue balls. The player and the balls use separate collision layers
so a pile of balls cannot obstruct the drop.

## Run

1. Use the program below as `Main.cpp` in a separate Siv3D application.
2. Wait for the player to settle on the upper platform, then press **Down**.
   Press **R** to reset the player. Try dropping again while still in the air.
3. Left-click above a platform and then near the left or right edge of the window.
   Right-click to remove the blue balls.
4. Repeat with `.frequency = 120` and `.workerCount = 4` in the world settings.

## Expected results

- The player falls through only the upper platform and lands on the lower one,
  even after going to sleep. Strong impacts briefly draw an expanding ring.
- A blue ball appears under the cursor. The newest ball has a white outline.
  Balls collide with one another and both platforms. They pass through the player.
- When a ball falls off the screen, the body count decreases. Its outline disappears
  even though the program keeps the selected ID. Right-click returns the count to
  three. Changing the update rate keeps the fall duration approximately the same.

```cpp
# include <Siv3D.hpp>

void Main()
{
    Window::Resize(800, 600);
    Scene::SetBackground(ColorF{ 0.07, 0.10, 0.16 });
    const Font font{ 18 };
    const BasicCamera2D camera{ { 4, 3 }, 100 };

    bool dropping = false;
    bool requestDrop = false;
    P2World world{ P2WorldSettings{ .frequency = 60, .workerCount = 1 } };
    auto clock = world.makeClock();
    const auto upper = world.createStatic(RectF{ 2.5, 3.9, 3, 0.2 });
    const auto lower = world.createStatic(RectF{ 1, 5.5, 6, 0.2 });
    auto player = world.createBody(
        { .type = P2Dynamic, .pos = { 4, 1.5 }, .useContactRule = true },
        Circle{ 0, 0, 0.18 },
        { .filter = { .category = 2, .mask = 1 }, .events = P2Event::Hit });

    world.setContactRule([&dropping, floorID = upper.id(), playerID = player.id()]
        (const P2ContactContext& c) noexcept
    {
        return !(dropping && c.isPair(playerID, floorID));
    });

    Array<P2Body> balls;
    P2BodyID selected;
    struct Impact
    {
        Vec2 point;
        double age = 0;
    };
    Array<Impact> impacts;

    while (System::Update())
    {
        const double dt = Scene::DeltaTime();
        for (auto& impact : impacts) { impact.age += dt; }
        impacts.erase_all_if([](const Impact& hit) { return (hit.age >= 0.25); });

        requestDrop |= KeyDown.down();
        if (KeyR.down())
        {
            requestDrop = false;
            dropping = false;
            player.setPos({ 4, 1.5 });
            player.setVelocity({ 0, 0 });
            player.setAngularVelocity(0);
        }

        {
            const auto transform = camera.createTransformer();
            if (MouseL.down())
            {
                balls << world.createDynamic(Circle{ Cursor::PosF(), 0.14 },
                    { .surface = { .restitution = 0.55 },
                      .filter = { .category = 4, .mask = (1 | 4) },
                      .events = P2Event::Hit });
                selected = balls.back().id();
            }
            if (MouseR.down()) { balls.clear(); }

            const auto frame = clock.advance(dt);
            for (int32 i = 0; i < frame.count; ++i)
            {
                const double y = player.getPos().y;
                if (std::exchange(requestDrop, false) && (y <= 4.28))
                {
                    dropping = true;
                    player.setAwake(true);
                }
                // Clear the rule once the entire circle is below the platform.
                if (y > 4.28) { dropping = false; }

                world.step().forEachHit([&](const P2HitEvent& hit)
                {
                    if (hit.approachSpeed > 2.0) { impacts << Impact{ hit.point }; }
                });
                balls.erase_all_if([](const P2Body& ball) { return (ball.getPos().y > 6.2); });
            }

            upper.draw(ColorF{ 0.34, 0.79, 0.65, dropping ? 0.3 : 1.0 });
            lower.draw(ColorF{ 0.55, 0.61, 0.72 });
            for (const auto& ball : balls) { ball.draw(Palette::Skyblue); }
            if (auto ball = world.findBody(selected)) { ball->drawFrame(0.025); }
            player.draw(Palette::Orange);
            for (const auto& hit : impacts)
            {
                Circle{ hit.point, (0.06 + hit.age) }.drawFrame(0.02, ColorF{ 1.0, 1.0 - hit.age * 4 });
            }
        }

        font(U"Down to drop    R to reset    Left click to add    Right click to clear").draw(20, 15);
        font(U"Bodies  ", world.numBodies()).draw(20, 42);
    }
}
```
