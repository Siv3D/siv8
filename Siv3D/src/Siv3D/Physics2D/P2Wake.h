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

// A null predicate selects only shapeId. Otherwise include the other children of the same part.
typedef bool (*s3d_P2SamePart)(b2ShapeId candidate, const void* context);
void s3d_P2RefreshSurfaceContacts(b2ShapeId shapeId, s3d_P2SamePart samePart, const void* context);

# ifdef __cplusplus
}
# endif
