# Physics2D — moving platforms, hollow shapes and collision queries

A fixed-step simulation with an orange player, two platforms and a removable
collection of balls and hollow frames. The player uses a separate collision
layer so a pile of objects cannot obstruct the drop.

## Run

1. Use the program below as `Main.cpp` in a separate Siv3D application.
2. Wait for the player to settle on the upper platform, then press **Down**.
   Press **R** to reset the player. Try dropping again while still in the air.
3. Left-click above a platform and then near the left or right edge of the window.
   Press **P** above the lower platform to drop a hollow frame. When it settles,
   left-click inside the hole. Right-click to remove all balls and frames.
4. Toggle upper platform motion with **M**. Let a ball settle on the lower
   platform, then toggle its conveyor with **C**. **T** moves the lower
   platform instantly between two heights.
5. Repeat with `frequency = 120` and `.workerCount = 4` in the world settings.

## Expected results

- The player falls through only the upper platform and lands on the lower one,
  even after going to sleep. Strong impacts briefly draw an expanding ring.
- A blue ball appears under the cursor. The newest object has a white outline.
  Balls and frames collide with one another and both platforms. They pass through the player.
- A rotating frame has a transparent hole with a continuous outline around it.
  There are no diagonal lines across the corners. A ball placed in the hole
  rests on its lower inside edge.
- When an object falls off the screen, the body count decreases. Its outline disappears
  even though the program keeps the selected ID. Right-click returns the count to
  three. Changing the update rate keeps the fall duration approximately the same.
- The cursor previews a straight downward sweep of a blue ball through the
  current scene. It turns red when already overlapping a solid. The outline
  marks the ball center at the first hit, ignoring the orange player.
- The moving platform stops when **M** is toggled off. The lower conveyor
  carries balls to the right, including ones that were asleep. Moving the
  lower platform down releases any resting balls.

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
    constexpr int32 frequency = 60;
    P2World world{ P2WorldSettings{ .frequency = frequency, .workerCount = 1 } };
    auto clock = world.makeClock();
    auto upper = world.createKinematic(RectF{ 2.5, 3.9, 3, 0.2 });
    auto lower = world.createStatic(RectF{ 1, 5.5, 6, 0.2 });
    bool moving = false;
    bool conveyor = false;
    bool raised = false;
    double phase = 0;
    auto player = world.createBody(
        { .type = P2Dynamic, .pos = { 4, 1.5 }, .useContactRule = true },
        Circle{ 0, 0, 0.18 },
        { .filter = { .category = 2, .mask = 1 }, .events = P2Event::Hit });

    world.setContactRule([&dropping, floorID = upper.id(), playerID = player.id()]
        (const P2ContactContext& c) noexcept
    {
        return !(dropping && c.isPair(playerID, floorID));
    });

    const auto hollow = P2PreparedShape::Prepare(Polygon{
        { { -0.6, -0.6 }, { 0.6, -0.6 }, { 0.6, 0.6 }, { -0.6, 0.6 } },
        Array<Array<Vec2>>{ { { -0.4, -0.4 }, { -0.4, 0.4 }, { 0.4, 0.4 }, { 0.4, -0.4 } } }
    });
    if (!hollow) { throw Error{ hollow.error().message() }; }
    Array<P2Body> objects;
    P2BodyID selected;
    constexpr P2QueryFilter preview{ .category = 4, .mask = (1 | 4), .target = P2QueryTarget::Solids };
    Array<P2ShapeInfo> overlaps;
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
        if (KeyM.down())
        {
            moving = !moving;
            if (!moving) { upper.stopTarget(); }
        }
        if (KeyC.down())
        {
            conveyor = !conveyor;
            lower.shape().setSurface({ .tangentSpeed = conveyor ? -1.25 : 0.0 });
        }
        if (KeyT.down())
        {
            raised = !raised;
            lower.setPos({ 4, raised ? 5.1 : 5.6 });
        }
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
            const Circle probe{ Cursor::PosF(), 0.14 };
            if (KeyP.down())
            {
                objects << world.createBody(
                    { .type = P2Dynamic, .pos = probe.center, .angularVelocity = 1.5 }, *hollow,
                    { .filter = { .category = 4, .mask = (1 | 4) }, .events = P2Event::Hit });
                selected = objects.back().id();
            }
            else if (MouseL.down())
            {
                objects << world.createDynamic(probe,
                    { .surface = { .restitution = 0.55 },
                      .filter = { .category = 4, .mask = (1 | 4) },
                      .events = P2Event::Hit });
                selected = objects.back().id();
            }
            if (MouseR.down()) { objects.clear(); }

            const auto frame = clock.advance(dt);
            for (int32 i = 0; i < frame.count; ++i)
            {
                if (moving)
                {
                    phase += (1.5 / frequency);
                    upper.setTargetTransform({ 4 + 0.65 * Math::Sin(phase), 4 }, 0);
                }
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
                objects.erase_all_if([](const P2Body& body) { return (body.getPos().y > 6.9); });
            }

            upper.draw(ColorF{ 0.34, 0.79, 0.65, dropping ? 0.3 : 1.0 });
            lower.draw(conveyor ? ColorF{ 0.94, 0.72, 0.31 } : ColorF{ 0.55, 0.61, 0.72 });
            for (const auto& body : objects) { body.draw(Palette::Skyblue); }
            if (auto body = world.findBody(selected)) { body->drawFrame(0.025); }
            player.draw(Palette::Orange);
            for (const auto& hit : impacts)
            {
                Circle{ hit.point, (0.06 + hit.age) }.drawFrame(0.02, ColorF{ 1.0, 1.0 - hit.age * 4 });
            }

            world.overlapShape(probe, overlaps, preview);
            probe.drawFrame(0.015, overlaps.isEmpty() ? Palette::Skyblue : Palette::Red);
            if (overlaps.isEmpty())
            {
                const Vec2 delta{ 0, 6 };
                if (const auto hit = world.shapeCast(probe, delta, preview))
                {
                    const Vec2 end = probe.center + delta * hit->fraction;
                    Line{ probe.center, end }.draw(0.01, ColorF{ 1.0, 0.4 });
                    Circle{ end, probe.r }.drawFrame(0.015, Palette::Skyblue);
                }
            }
        }

        font(U"Down to drop    R to reset    Left click for ball    P for frame    Right click to clear").draw(20, 15);
        font(U"M to move    C for conveyor    T to teleport    Bodies  ", world.numBodies()).draw(20, 42);
    }
}
```
