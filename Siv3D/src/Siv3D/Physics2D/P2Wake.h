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
# include <stddef.h>

# ifdef __cplusplus
extern "C" {
# endif

// Writes up to capacity entries and returns the required count.
size_t s3d_P2CollectWakeTargets(b2WorldId worldId, b2BodyId bodyId, b2BodyId* targets, size_t capacity);

// Wake the edited shape's touching islands and refresh their material on the next step.
void s3d_P2RefreshSurfaceContacts(b2ShapeId shapeId);

# ifdef __cplusplus
}
# endif
