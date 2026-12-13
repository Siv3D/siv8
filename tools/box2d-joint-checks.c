//-----------------------------------------------
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//-----------------------------------------------

// Standalone comparison for Box2D upgrades. See docs/physics2d/box2d-behavior.md.
# include <box2d/box2d.h>
# include <stdio.h>

static const float TimeStep = (1.0f / 60.0f);

static b2WorldId MakeWorld(void)
{
	b2WorldDef def = b2DefaultWorldDef();
	def.gravity = b2Vec2_zero;
	return b2CreateWorld(&def);
}

static b2BodyId MakeBody(b2WorldId world, b2BodyType type)
{
	b2BodyDef def = b2DefaultBodyDef();
	def.type = type;
	const b2BodyId body = b2CreateBody(world, &def);
	if (type == b2_dynamicBody)
	{
		// 1 kg, 100 cm square. Only joint forces should act on the body.
		b2ShapeDef shape = b2DefaultShapeDef();
		shape.filter.maskBits = 0;
		shape.density = 0.0001f;
		const b2Polygon box = b2MakeBox(50, 50);
		b2CreatePolygonShape(body, &shape, &box);
	}
	return body;
}

static void FixRotation(b2BodyId body, bool fixed)
{
# if (B2_VERSION_MAJOR == 3) && (B2_VERSION_MINOR == 2)
	b2Body_SetMotionLocks(body, (b2MotionLocks){ .angularZ = fixed });
# else
	b2Body_SetFixedRotation(body, fixed);
# endif
	b2Body_SetAwake(body, true);
}

static void StepMotor(b2WorldId world, b2BodyId body, b2JointId joint, bool wheel, const char* stage)
{
	b2World_Step(world, TimeStep, 4);
	const float torque = (wheel ? b2WheelJoint_GetCurrentMotorTorque(joint) : b2RevoluteJoint_GetCurrentMotorTorque(joint));
	printf("%s %-16s motor=%g reaction=%g rad/s=%g\n", wheel ? "wheel" : "pivot", stage,
		torque, b2Joint_GetConstraintTorque(joint), b2Body_GetAngularVelocity(body));
}

static void CheckMotor(bool wheel)
{
	const b2WorldId world = MakeWorld();
	const b2BodyId a = MakeBody(world, b2_staticBody);
	const b2BodyId b = MakeBody(world, b2_dynamicBody);
	b2JointId joint;
	if (wheel)
	{
		b2WheelJointDef def = b2DefaultWheelJointDef();
		def.base.bodyIdA = a;
		def.base.bodyIdB = b;
		def.enableMotor = true;
		def.maxMotorTorque = 3000;
		def.motorSpeed = 10;
		joint = b2CreateWheelJoint(world, &def);
	}
	else
	{
		b2RevoluteJointDef def = b2DefaultRevoluteJointDef();
		def.base.bodyIdA = a;
		def.base.bodyIdB = b;
		def.enableMotor = true;
		def.maxMotorTorque = 3000;
		def.motorSpeed = 10;
		joint = b2CreateRevoluteJoint(world, &def);
	}

	StepMotor(world, b, joint, wheel, "driving");
	FixRotation(b, true);
	StepMotor(world, b, joint, wheel, "fixed");
	if (wheel)
	{
		b2WheelJoint_SetTargetMotorSpeed(joint, -10);
		b2WheelJoint_SetMaxMotorTorque(joint, 10);
	}
	else
	{
		b2RevoluteJoint_SetTargetMotorSpeed(joint, -10);
		b2RevoluteJoint_SetMaxMotorTorque(joint, 10);
	}
	StepMotor(world, b, joint, wheel, "fixed (limit 10)");
	FixRotation(b, false);
	StepMotor(world, b, joint, wheel, "released");
	b2DestroyWorld(world);
}

static void CheckSpring(bool pivot)
{
	const b2WorldId world = MakeWorld();
	const b2BodyId a = MakeBody(world, b2_staticBody);
	const b2BodyId b = MakeBody(world, b2_dynamicBody);
	b2JointId joint;
	if (pivot)
	{
		b2RevoluteJointDef def = b2DefaultRevoluteJointDef();
		def.base.bodyIdA = a;
		def.base.bodyIdB = b;
		def.base.torqueThreshold = 100; // 0.01 N m
		def.enableSpring = true;
		def.hertz = 3;
		def.dampingRatio = 0.7f;
		def.targetAngle = 0.5f;
		joint = b2CreateRevoluteJoint(world, &def);
	}
	else
	{
		b2PrismaticJointDef def = b2DefaultPrismaticJointDef();
		def.base.bodyIdA = a;
		def.base.bodyIdB = b;
		def.base.forceThreshold = 1; // 0.01 N
		def.enableSpring = true;
		def.hertz = 3;
		def.dampingRatio = 0.7f;
		def.targetTranslation = 50;
		joint = b2CreatePrismaticJoint(world, &def);
	}
	b2World_Step(world, TimeStep, 4);
	const b2MassData mass = b2Body_GetMassData(b);
	const float impulse = (pivot ? mass.rotationalInertia * b2Body_GetAngularVelocity(b) : mass.mass * b2Body_GetLinearVelocity(b).x);
	const float result = (pivot ? b2Joint_GetConstraintTorque(joint) : b2Joint_GetConstraintForce(joint).x);
	const float scale = (pivot ? 10000.0f : 100.0f);
	printf("%s spring mean=%g reported=%g events=%d\n", pivot ? "pivot (N m)" : "slider (N)",
		impulse / TimeStep / scale, result / scale, b2World_GetJointEvents(world).count);
	b2DestroyWorld(world);
}

enum { MaxJoints = 40 };

static void CheckThreshold(int count, bool transient)
{
	const b2WorldId world = MakeWorld();
	b2MotorJointDef def = b2DefaultMotorJointDef();
	def.base.bodyIdA = MakeBody(world, transient ? b2_staticBody : b2_dynamicBody);
	def.linearVelocity.x = (transient ? 2 : 10000);
	def.maxVelocityForce = (transient ? 10000 : 600);
	def.base.forceThreshold = (transient ? 400 : 500);
	b2JointId joints[MaxJoints];
	for (int i = 0; i < count; ++i)
	{
		def.base.bodyIdB = MakeBody(world, b2_dynamicBody);
		joints[i] = b2CreateMotorJoint(world, &def);
	}
	b2World_Step(world, TimeStep, 4);
	int above = 0;
	for (int i = 0; i < count; ++i)
	{
		above += (b2Joint_GetConstraintForce(joints[i]).x >= def.base.forceThreshold);
	}
	printf("%s joints=%d aboveAtEnd=%d events=%d overflow=%d\n", transient ? "transient" : "shared body",
		count, above, b2World_GetJointEvents(world).count, b2World_GetCounters(world).colorCounts[B2_GRAPH_COLOR_COUNT - 1]);
	b2DestroyWorld(world);
}

int main(void)
{
	b2SetLengthUnitsPerMeter(100);
	CheckMotor(false);
	CheckMotor(true);
	CheckSpring(true);
	CheckSpring(false);
	CheckThreshold(8, false);
	CheckThreshold(MaxJoints, false);
	CheckThreshold(1, true);
}
