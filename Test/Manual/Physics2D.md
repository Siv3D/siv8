# Physics2D — moving platforms, compound bodies and joints

A fixed-step simulation with an orange player, two platforms, a one-sided
ramp and a collection of balls, frames and hammers. Use a motor to drive a
pendulum and drag objects by their edges. The player uses a separate collision
layer so a pile of objects cannot obstruct the drop.

The 800 × 600 scene uses one pixel per centimeter. Cursor positions, collision
shapes and drawing coordinates share the same scale without a camera transform.

## Run

1. Use the program below as `Main.cpp` in a separate Siv3D application.
2. Wait for the player to settle on the upper platform. Use **Left** and
   **Right** to move a short distance and release to coast to a stop.
   Press **R** to reset, wait for landing and press **Up** to jump,
   then press it again in midair. After landing, watch both counters as you
   press **Down** and let the player land on the lower platform.
   Press **R** to reset the player. Try dropping again while still in the air.
3. Left-click above a platform and then near the right edge of the window.
   Watch the second ball fall out of view. Right-click to clear the first.
   Press **P** near (640, 430), just above the right end of the lower platform,
   to drop a hollow frame. When it settles, left-click inside the hole.
   Press **K** above the upper platform to drop a hammer. Note the selected
   part ID, then right-click to clear the objects. Drop a ball from the same
   spot as the hammer and compare the rings and part IDs.
4. Toggle upper platform motion with **M**. Clear the objects and press **R**.
   With **D** enabled, watch the player's contact point as the platform moves.
   Jump while the platform rises, then while it descends.
   Stop the upper platform with **M**. Press **T** to raise the empty lower
   platform. Drop a ball near (645, 330) so it clears the upper platform
   even at its rightmost position. After it settles, press **T** again to
   lower the platform. Wait for the ball to land again, then start and stop
   the conveyor with **C**.
5. With the **D** overlay visible, drop a ball above the ramp on the left.
   Drop a frame above the upper platform. Move the cursor above the resting
   frame and across the edge of its hole.
6. Press **J** to add a pendulum. Press **Space** to start the motor and again
   to let the pendulum coast. Press **V** to reverse the target speed, then
   **Space** to restart the motor. Press **J** again to release the ball.
7. Hold **Shift** and drag a spawned object with the left mouse button.
   Try dragging from the center of the empty frame's hole. Drop a hammer
   with **K**, grab its head, then click just outside its handle.
   Right-click while holding an object.
8. Drop a hammer and a ball. Hold **W** near them to lift them in a circular
   updraft. Move the cursor away or release **W** to let them fall. Hold
   **A** to attract objects and tap **E** between two objects to push them apart.
9. Repeat with `frequency = 120` and `.workerCount = 4` in the world settings.

## Expected results

- The player's outline turns aquamarine on contact with the upper platform and
  stays that color during sleep. **Down** lets it fall through that platform
  and restores the gold outline. Impacts above 200 cm/s briefly draw a ring.
  A larger normal impulse produces a wider ring, up to a fixed maximum.
  Resting objects produce no further rings.
- **Up** only launches the player from a supporting surface. The jump adds
  420 cm/s of upward speed relative to the platform. In debug mode a lime
  dot marks the support point. Its line shows the platform's velocity at that
  point, scaled to a quarter second. Both disappear during the jump.
- Horizontal input accelerates the player in either direction without
  canceling a jump. On release, friction slows the player on the platform.
- The belt count rises from zero to one when the player lands below. Each body
  touching the belt counts once, even if several parts touch it. A ball touching
  only the ramp leaves the count unchanged.
- The landings counter increases by one each time the player lands on the
  belt. It stays unchanged while the player rests, when **R** resets the
  player and when other objects hit the belt.
- A ball appears under the cursor. Its hue comes from `body.localID()` and stays
  the same as the array grows or shrinks. A white outline marks the first part
  of the newest object. A dark blue radius shows the selected ball rolling.
  Balls, frames and hammers collide with one another and both platforms. They pass through the player.
- The selected part label shows the world and the part's local number. For
  example, `S1:7` identifies part 7 in world 1. After clearing the objects,
  the new ball's part has a higher number in the same world.
- The hammer's rounded head and capsule handle share a color and rotate together.
  Selecting the handle changes the displayed part ID, moves the outline off the
  head and highlights the handle's center line. One hammer adds one body to the count.
- A rotating frame has a transparent hole with a continuous outline around it.
  There are no diagonal lines across the corners. A ball placed in the hole
  rests on its lower inside edge.
- When an object falls off the screen, the body count decreases. Its outline disappears
  even though the program keeps the selected ID. Right-click returns the count to
  three. Changing the update rate keeps the fall duration approximately the same.
- The cursor previews a straight downward sweep of a ball through the
  current scene. It turns red when already overlapping a solid. The outline
  marks the ball center at the first hit, ignoring the orange player.
- The moving platform stops when **M** is toggled off. The lower conveyor
  carries balls to the right, including ones that were asleep. Moving the
  lower platform down releases any resting balls. Raising it teleports it
  through resting objects, which can then fall off the screen. Use **R** to
  recover the player.
- The overlay reveals the frame's convex pieces and contact normals. The ramp
  normals point up and to the right. A yellow dot marks where a thin downward
  ray hits the surface. Near an edge the ball preview can hit an obstacle
  the ray misses.
- The pendulum swings around a fixed point, then turns clockwise under motor
  power. Reversing the target while coasting leaves the pivot white. Restarting
  the motor turns the pivot gold and drives the pendulum counterclockwise.
  Releasing the ball removes the pivot and leaves the ball moving freely.
- A click within 12 cm of an object grabs its nearest point. A click in
  the middle of an empty frame misses. A gold link connects the grabbed
  point to the cursor. The hammer can rotate
  around its handle. Dragging adds one joint and leaves the body count unchanged.
  Clearing the objects releases all joints.
- The teal circle shows the updraft and the violet circle shows the pull.
  **E** adds 450 cm/s away from the cursor once per press. A free hammer
  responds once even if both parts overlap the circle. These controls ignore
  the player and the platforms. An object centered on the cursor has no
  radial direction and gets no push or pull.

```cpp
# include <Siv3D.hpp>

void Main()
{
    Window::Resize(800, 600);
    Scene::SetBackground(ColorF{ 0.07, 0.10, 0.16 });
    const Font font{ 18 };

    bool dropping = false;
    bool requestDrop = false;
    bool requestJump = false;
    int32 landings = 0;
    constexpr int32 frequency = 60;
    P2World world{ P2WorldSettings{ .frequency = frequency, .workerCount = 1, .hitEventThreshold = 200 } };
    auto clock = world.makeClock();
    auto upper = world.createKinematicRect(RectF{ 250, 390, 300, 20 });
    auto lower = world.createStaticRoundRect(RoundRect{ 100, 550, 600, 20, 6 })
        .addChain(P2Chain::OneSided({ { -390, -90 }, { -345, -42 }, { -290, -10 } }));
    auto belt = lower.shape(0);
    const auto ramp = lower.shape(1);
    bool moving = false;
    bool conveyor = false;
    bool raised = false;
    bool debug = false;
    double phase = 0;
    auto player = world.createBody(
        { .type = P2Dynamic, .pos = { 400, 150 }, .lockRotation = true, .useContactRule = true },
        Circle{ 0, 0, 18 },
        { .filter = { .category = 2, .mask = 1 }, .events = P2Event::Contact | P2Event::Hit });

    world.setContactRule([&dropping, floorID = upper.id(), playerID = player.id()]
        (const P2ContactContext& c) noexcept
    {
        return !(dropping && c.isPair(playerID, floorID));
    });

    const auto hollow = P2PreparedShape::Prepare(Polygon{
        { { -60, -60 }, { 60, -60 }, { 60, 60 }, { -60, 60 } },
        Array<Array<Vec2>>{ { { -40, -40 }, { -40, 40 }, { 40, 40 }, { 40, -40 } } }
    });
    if (!hollow) { throw Error{ hollow.error().message() }; }
    constexpr P2ShapeDef solid{ .filter = { .category = 4, .mask = (1 | 4) }, .events = P2Event::Hit };
    constexpr auto ball = solid.withSurface({ .restitution = 0.55 });
    const Array<P2BodyPart> hammer{
        { RoundRect{ -50, -60, 100, 32, 6 }, solid.withDensity(3) },
        { P2Capsule{ Line{ 0, -20, 0, 45 }, 8 }, solid }
    };
    Array<P2Body> objects;
    P2ShapeID selected;
    P2PivotJoint pivot;
    P2DragJoint drag;
    constexpr P2QueryFilter preview{ .category = 4, .mask = (1 | 4), .target = P2QueryTarget::Solids };
    constexpr P2QueryFilter spawned{ .category = 4, .mask = 4 };
    Array<P2BodyRef> affected;
    Array<P2BodyID> beltContacts;
    struct Impact
    {
        Vec2 point;
        double strength;
        double age = 0;
    };
    Array<Impact> impacts;

    while (System::Update())
    {
        const double dt = Scene::DeltaTime();
        for (auto& impact : impacts) { impact.age += dt; }
        impacts.erase_all_if([](const Impact& hit) { return (hit.age >= 0.25); });

        requestDrop |= KeyDown.down();
        requestJump |= KeyUp.down();
        const int32 direction = (int32{ KeyRight.pressed() } - int32{ KeyLeft.pressed() });
        if (KeyD.down()) { debug = !debug; }
        if (KeyM.down())
        {
            moving = !moving;
            if (!moving) { upper.stopTarget(); }
        }
        if (KeyC.down())
        {
            conveyor = !conveyor;
            belt.setSurface({ .tangentSpeed = conveyor ? -125.0 : 0.0 });
        }
        if (KeyT.down())
        {
            requestJump = false;
            raised = !raised;
            lower.setPos({ 400, raised ? 510.0 : 560.0 });
        }
        if (KeyR.down())
        {
            requestDrop = false;
            requestJump = false;
            dropping = false;
            player.setPos(400, 150).setVelocity({ 0, 0 }).setAngularVelocity(0);
        }

        const Circle probe{ Cursor::PosF(), 14 };
        if (KeyJ.down())
        {
            if (pivot) { pivot.reset(); }
            else
            {
                const Vec2 pin = lower.getPos() + Vec2{ -260, -340 };
                objects << world.createDynamicCircle(pin + Vec2{ 90, 0 }, 18, solid);
                pivot = world.createPivotJoint(lower, objects.back(), pin)
                    .setMotor(3.0, 40'000).setMotorEnabled(false);
                selected = objects.back().shape().id();
            }
        }
        if (KeySpace.down() && pivot)
        {
            pivot.setMotorEnabled(!pivot.isMotorEnabled());
        }
        if (KeyV.down() && pivot)
        {
            pivot.setMotorSpeed(-pivot.getMotorSpeed());
        }
        if (KeyK.down())
        {
            objects << world.createBody(
                { .type = P2Dynamic, .pos = probe.center, .angularVelocity = 2.0 }, hammer);
            selected = objects.back().shape().id();
        }
        else if (KeyP.down())
        {
            objects << world.createBody(
                { .type = P2Dynamic, .pos = probe.center, .angularVelocity = 1.5 }, *hollow, solid);
            selected = objects.back().shape().id();
        }
        else if (MouseL.down() && KeyShift.pressed())
        {
            if (const auto hit = world.findNearest(probe.center, 12, spawned))
            {
                selected = hit->shape;
                drag = world.createDragJoint(hit->body, hit->point);
            }
        }
        else if (MouseL.down())
        {
            objects << world.createDynamicCircle(probe, ball);
            selected = objects.back().shape().id();
        }
        if (MouseR.down()) { objects.clear(); }
        if (!MouseL.pressed()) { drag.reset(); }
        else if (drag) { drag.setTarget(probe.center); }

        const Circle area{ probe.center, 100 };
        const bool blowing = KeyW.pressed();
        const bool pulling = KeyA.pressed();
        if (KeyE.down())
        {
            for (auto& body : world.overlapBodies(area, affected, spawned))
            {
                body.applyVelocityChange((body.getWorldCenter() - area.center).withLength(450));
            }
        }

        const auto frame = clock.advance(dt);
        for (int32 i = 0; i < frame.count; ++i)
        {
            if (moving)
            {
                phase += (1.5 / frequency);
                const double offset = Math::Sin(phase);
                upper.setTargetTransform({ 400 + 65 * offset, 400 + 24 * offset }, 0);
            }
            const double y = player.getPos().y;
            const double clearY = (upper.getPos().y + 10 + 18 + 2); // Half-height, radius, speculative margin
            if (std::exchange(requestDrop, false) && (y <= clearY))
            {
                dropping = true;
                player.setAwake(true);
            }
            if (y > clearY) { dropping = false; }
            if (direction)
            {
                player.approachVelocityX(direction * 240.0, 1'500);
            }
            if (std::exchange(requestJump, false) && !dropping)
            {
                if (const auto ground = player.getGroundContact())
                {
                    player.setVelocityY(ground->velocity.y - 420);
                }
            }

            if (blowing || pulling)
            {
                for (auto& body : world.overlapBodies(area, affected, spawned))
                {
                    if (blowing) { body.applyAcceleration({ 0, -2'000 }); }
                    if (pulling) { body.applyAcceleration((area.center - body.getWorldCenter()).withLength(2'000)); }
                }
            }
            const auto events = world.step();
            if (events.contactBegins(player, belt)) { ++landings; }
            for (const auto& hit : events.hits())
            {
                impacts << Impact{ hit.point, Math::Saturate(hit.totalNormalImpulse / 200.0) };
            }
            objects.erase_all_if([](const P2Body& body) { return (body.getPos().y > 690); });
        }

        if (blowing || pulling)
        {
            const ColorF color = pulling ? ColorF{ 0.8, 0.5, 1.0 } : ColorF{ 0.2, 0.9, 0.8 };
            area.draw(ColorF{ color, 0.12 }).drawFrame(1.5, color);
        }
        upper.draw(ColorF{ 0.34, 0.79, 0.65, dropping ? 0.3 : 1.0 });
        belt.draw(conveyor ? ColorF{ 0.94, 0.72, 0.31 } : ColorF{ 0.55, 0.61, 0.72 });
        ramp.drawFrame(3, Palette::Aquamarine);
        if (pivot)
        {
            const auto bob = world.findBody(pivot.getBodyB());
            Line{ pivot.getAnchorA(), bob->getPos() }.draw(3.5, Palette::Skyblue);
            pivot.draw(3.25, pivot.isMotorEnabled() ? Palette::Gold : Palette::White);
        }
        for (const auto& body : objects) { body.draw(HSV{ (body.localID() * 137.5), 0.5, 1.0 }); }
        const auto part = world.findShape(selected);
        if (part)
        {
            part->drawWireframe(2.5, Palette::White, Palette::Navy);
            if (part->getType() == P2ShapeType::Capsule)
            {
                part->getCapsule().line.draw(3, Palette::Navy);
            }
        }
        if (drag) { drag.draw(2, Palette::Gold); }
        player.draw(Palette::Orange).drawFrame(2, player.isTouching(upper) ? Palette::Aquamarine : Palette::Gold);
        if (debug)
        {
            world.drawDebug({ .drawJoints = true, .drawContactNormals = true, .drawChainNormals = true, .drawCenters = true });
            if (const auto ground = player.getGroundContact())
            {
                Line{ ground->point, ground->point + ground->velocity * 0.25 }.draw(2, Palette::Lime);
                Circle{ ground->point, 4 }.draw(Palette::Lime);
            }
            if (const auto hit = world.raycast(Ray2D{ probe.center, { 0, 1 } }, 600, preview))
            {
                Circle{ hit->point, 4 }.draw(Palette::Yellow);
            }
        }
        for (const auto& hit : impacts)
        {
            const double t = (hit.age / 0.25);
            const double radius = (6 + (12 + 40 * hit.strength) * t);
            Circle{ hit.point, radius }.drawFrame(2, ColorF{ 1.0, 1.0 - t });
        }

        const bool blocked = world.hasOverlap(probe, preview);
        probe.drawFrame(1.5, blocked ? Palette::Red : Palette::Skyblue);
        if (!blocked)
        {
            const Vec2 delta{ 0, 600 };
            if (const auto hit = world.shapeCast(probe, delta, preview))
            {
                const Vec2 end = probe.center + delta * hit->fraction;
                Line{ probe.center, end }.draw(1, ColorF{ 1.0, 0.4 });
                Circle{ end, probe.r }.drawFrame(1.5, Palette::Skyblue);
            }
        }

        font(U"Left/Right move   Up jump   Down drop   R reset   Click ball   P frame   K hammer").draw(20, 15);
        font(U"M to move    C for conveyor    T to teleport    D for debug    Right click to clear").draw(20, 42);
        font(U"J pendulum    Space motor    V reverse    Shift+drag    Bodies  ", world.numBodies(),
             U"    Joints  ", world.numJoints()).draw(20, 69);
        font(U"W updraft    A pull    E push").draw(20, 96);
        if (part) { font(U"Part  ", selected).draw(315, 96); }
        font(U"On belt  ", belt.getContactBodyIDs(beltContacts).size(), U"    Landings  ", landings).draw(500, 96);
    }
}
```
