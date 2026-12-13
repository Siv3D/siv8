# Physics2D — moving platforms, compound bodies and joints

A fixed-step simulation with an orange player, two platforms, a one-sided
ramp and a collection of balls, frames and hammers. Use a motor to drive a
pendulum and drag objects by their edges. The player uses a separate collision
layer so a pile of objects cannot obstruct the drop.

## Run

1. Use the program below as `Main.cpp` in a separate Siv3D application.
2. Wait for the player to settle on the upper platform, then press **Down**.
   Press **R** to reset the player. Try dropping again while still in the air.
3. Left-click above a platform and then near the left or right edge of the window.
   Press **P** above the lower platform to drop a hollow frame. When it settles,
   left-click inside the hole. Press **K** above the right end of the lower
   platform to drop a hammer. Right-click to clear all three kinds of objects.
4. Toggle upper platform motion with **M**. Let a ball settle on the lower
   platform, then toggle its conveyor with **C**. **T** moves the lower
   platform instantly between two heights.
5. Press **D** to toggle the physics overlay. Drop a ball above the ramp on the
   left. Move the cursor above a resting frame and across the edge of its hole.
6. Press **J** to add a pendulum. Toggle its motor with **Space**. Press **J**
   again to release the ball.
7. Hold **Shift** and drag a blue object with the left mouse button. Try
   grabbing the handle of a hammer, then right-click while still holding it.
8. Repeat with `frequency = 120` and `.workerCount = 4` in the world settings.

## Expected results

- The player falls through only the upper platform and lands on the lower one,
  even after going to sleep. Strong impacts briefly draw an expanding ring.
- A blue ball appears under the cursor. The newest object has a white outline.
  Balls, frames and hammers collide with one another and both platforms. They pass through the player.
- The hammer's rounded head and capsule handle rotate together. Its center
  marker is inside the heavy head. One hammer adds one body to the count.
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
- The overlay reveals the frame's convex pieces and contact normals. The ramp
  normals point up and to the right. A yellow dot marks where a thin downward
  ray hits the surface. Near an edge the ball preview can hit an obstacle
  the ray misses.
- The pendulum swings around a fixed point, then turns clockwise under motor
  power. Disabling the motor allows it to coast. Releasing the ball removes the
  pivot and leaves the ball moving freely.
- A dragged object follows the cursor at the point you grabbed. The hammer can
  rotate around its handle. Dragging adds one joint and leaves the body count
  unchanged. Clearing the objects releases all joints.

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
    auto lower = world.createStatic(RoundRect{ 1, 5.5, 6, 0.2, 0.06 });
    lower.addShape(P2Chain::OneSided({ { -3.9, -0.9 }, { -3.45, -0.42 }, { -2.9, -0.1 } }));
    bool moving = false;
    bool conveyor = false;
    bool raised = false;
    bool debug = false;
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
    const P2ShapeDef solid{ .filter = { .category = 4, .mask = (1 | 4) }, .events = P2Event::Hit };
    auto head = solid;
    head.density = 3.0;
    const Array<P2BodyPart> hammer{
        { RoundRect{ -0.5, -0.6, 1, 0.32, 0.06 }, head },
        { P2Capsule{ Line{ 0, -0.2, 0, 0.45 }, 0.08 }, solid }
    };
    Array<P2Body> objects;
    P2BodyID selected;
    P2PivotJoint pivot;
    P2DragJoint drag;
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
        if (KeyD.down()) { debug = !debug; }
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
            if (KeyJ.down())
            {
                if (pivot.isValid()) { pivot.reset(); }
                else
                {
                    const Vec2 pin = lower.getPos() + Vec2{ -2.6, -3.4 };
                    objects << world.createDynamic(Circle{ pin + Vec2{ 0.9, 0 }, 0.18 }, solid);
                    pivot = world.createPivotJoint(lower, objects.back(), pin);
                    selected = objects.back().id();
                }
            }
            if (KeySpace.down() && pivot.isValid())
            {
                if (pivot.isMotorEnabled()) { pivot.disableMotor(); }
                else { pivot.setMotor(3.0, 4.0); }
            }
            if (KeyK.down())
            {
                objects << world.createBody(
                    { .type = P2Dynamic, .pos = probe.center, .angularVelocity = 2.0 }, hammer);
                selected = objects.back().id();
            }
            else if (KeyP.down())
            {
                objects << world.createBody(
                    { .type = P2Dynamic, .pos = probe.center, .angularVelocity = 1.5 }, *hollow, solid);
                selected = objects.back().id();
            }
            else if (MouseL.down() && KeyShift.pressed())
            {
                world.overlapPoint(probe.center, overlaps, { .category = 4, .mask = 4 });
                if (!overlaps.isEmpty())
                {
                    selected = overlaps.front().body;
                    drag = world.createDragJoint(*world.findBody(selected), probe.center);
                }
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
            if (!MouseL.pressed()) { drag.reset(); }
            else if (drag.isValid()) { drag.setTarget(probe.center); }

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
            if (pivot.isValid())
            {
                const auto bob = world.findBody(pivot.getBodyB());
                Line{ pivot.getAnchorA(), bob->getPos() }.draw(0.035, Palette::Skyblue);
                Circle{ pivot.getAnchorA(), 0.065 }.draw(pivot.isMotorEnabled() ? Palette::Gold : Palette::White);
            }
            for (const auto& body : objects) { body.draw(Palette::Skyblue); }
            if (drag.isValid()) { Line{ drag.getAnchorB(), drag.getTarget() }.draw(0.02, Palette::Gold); }
            if (auto body = world.findBody(selected)) { body->drawFrame(0.025); }
            player.draw(Palette::Orange);
            if (debug)
            {
                world.drawDebug({ .drawJoints = true, .drawContactNormals = true, .drawChainNormals = true, .drawCenters = true });
                if (const auto hit = world.raycast(Ray2D{ probe.center, { 0, 1 } }, 6, preview))
                {
                    Circle{ hit->point, 0.04 }.draw(Palette::Yellow);
                }
            }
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

        font(U"Down to drop    R to reset    Left click for ball    P for frame    K for hammer").draw(20, 15);
        font(U"M to move    C for conveyor    T to teleport    D for debug    Right click to clear").draw(20, 42);
        font(U"J pendulum    Space motor    Shift+drag    Bodies  ", world.numBodies(),
             U"    Joints  ", world.numJoints()).draw(20, 69);
    }
}
```
