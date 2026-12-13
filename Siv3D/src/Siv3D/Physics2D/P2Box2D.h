//-----------------------------------------------
//
//	This file is part of the Siv3D Engine.
//
//	Copyright (c) 2008-2026 Ryo Suzuki
//	Copyright (c) 2016-2026 OpenSiv3D Project
//
//	Licensed under the MIT License.
//
//-----------------------------------------------

# pragma once
# include <box2d/id.h>
# include <stdbool.h>
# include <stddef.h>

# ifdef __cplusplus
extern "C" {
# endif

// Writes up to capacity entries and returns the required count.
size_t s3d_P2CollectWakeTargets(b2WorldId worldId, b2BodyId bodyId, b2BodyId* targets, size_t capacity);

// Match the first child directly. Only multi-child parts need a lookup for other children.
typedef struct
{
	b2ShapeId first;
	uint32_t index;
	const void* world;
	bool (*samePart)(b2ShapeId child, uint32_t index, const void* world);
} s3d_P2PartFilter;

void s3d_P2RefreshSurfaceContacts(const s3d_P2PartFilter* part);

// A null part includes the whole body. A null other ID matches any partner.
// With no output buffer, return 1 at the first match. Otherwise write one ID per touching contact.
int s3d_P2GetContactBodies(b2BodyId body, const s3d_P2PartFilter* part, b2BodyId other, b2BodyId* dst, int capacity);

# ifdef __cplusplus
}
# endif
