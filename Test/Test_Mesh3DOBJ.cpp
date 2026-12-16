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

# include "Siv3DTest.hpp"
# include <sstream>

namespace
{
	[[nodiscard]]
	static std::string BlobToString(const Blob& blob)
	{
		return std::string{
			reinterpret_cast<const char*>(blob.data()),
			blob.size()
		};
	}

	[[nodiscard]]
	static Mesh3D MakeTriangleMesh()
	{
		return Mesh3D{
			{
				Vertex3D{
					.pos = Float3{ 1.5f, -2.0f, 3.25f },
					.normal = Float3{ 0.0f, 1.0f, 0.0f },
					.tex = Float2{ 0.25f, 0.75f },
					.tangent = Float4{ 1.0f, 0.0f, 0.0f, 1.0f }
				},
				Vertex3D{
					.pos = Float3{ 0.0f, 0.0f, 0.0f },
					.normal = Float3{ 0.0f, 0.0f, 1.0f },
					.tex = Float2{ 0.0f, 1.0f },
					.tangent = Float4{ 1.0f, 0.0f, 0.0f, -1.0f }
				},
				Vertex3D{
					.pos = Float3{ -1.0f, 2.0f, 4.0f },
					.normal = Float3{ -1.0f, 0.0f, 0.0f },
					.tex = Float2{ 1.0f, 0.0f },
					.tangent = Float4{ 0.0f, 0.0f, 1.0f, 1.0f }
				}
			},
			{ TriangleIndex32{ 0, 1, 2 } }
		};
	}

	class ShortWriter : public IWriter
	{
	public:

		[[nodiscard]]
		bool isOpen() const noexcept override
		{
			return true;
		}

		[[nodiscard]]
		int64 size() const override
		{
			return 0;
		}

		[[nodiscard]]
		int64 getPos() const override
		{
			return 0;
		}

		bool setPos(int64) override
		{
			return false;
		}

		int64 write(const void*, const int64 sizeBytes) override
		{
			return (sizeBytes - 1);
		}
	};

	constexpr std::string_view ExpectedOBJ =
		"v 1.5 -2 -3.25\n"
		"v 0 0 0\n"
		"v -1 2 -4\n"
		"vt 0.25 0.25\n"
		"vt 0 0\n"
		"vt 1 1\n"
		"vn 0 1 0\n"
		"vn 0 0 -1\n"
		"vn -1 0 0\n"
		"f 1/1/1 3/3/3 2/2/2\n";
}

TEST_CASE("Mesh3D::encodeOBJ")
{
	const Mesh3D mesh = MakeTriangleMesh();

	MemoryWriter writer;
	REQUIRE(mesh.encodeOBJ(writer));
	CHECK((BlobToString(writer.getBlob())) == (ExpectedOBJ));

	const Blob blob = mesh.encodeOBJ();
	CHECK((BlobToString(blob)) == (ExpectedOBJ));
}

TEST_CASE("Mesh3D::encodeOBJ converts Siv3D V coordinates to OBJ V coordinates")
{
	const Mesh3D sphere = Mesh3D::Sphere(1.0, 4, 2);
	const std::string obj = BlobToString(sphere.encodeOBJ());

	CHECK((obj.find("vt 0.125 1\n")) != (std::string::npos)); // North pole: Siv3D V = 0, OBJ V = 1
	CHECK((obj.find("vt 0 0.5\n")) != (std::string::npos));   // Equator
	CHECK((obj.find("vt 0.125 0\n")) != (std::string::npos)); // South pole: Siv3D V = 1, OBJ V = 0
}

TEST_CASE("Mesh3D::saveOBJ")
{
	const FilePath path{ Test::OutputPath(U"mesh3d.obj") };
	const Mesh3D mesh = MakeTriangleMesh();

	FileSystem::Remove(path);
	REQUIRE(mesh.saveOBJ(path));
	CHECK((BlobToString(Blob{ path })) == (ExpectedOBJ));
	FileSystem::Remove(path);
}

TEST_CASE("Mesh3D::saveOBJ with Material")
{
	const FilePath objPath{ Test::OutputPath(U"mesh3d_material.obj") };
	const FilePath mtlPath{ Test::OutputPath(U"mesh3d_material.mtl") };
	const Mesh3D mesh = MakeTriangleMesh();
	const Material material{
		.name = U"Example Material",
		.baseColor = ColorF{ 0.5, 0.25, 0.75, 0.5 },
		.roughness = 0.5,
		.emissive = ColorF{ 0.1, 0.2, 0.3 },
		.alphaMode = MaterialAlphaMode::Blend,
		.baseColorTexture = MaterialTextureSource{ U"example.jpg" },
		.normalTexture = MaterialTextureSource{ U"normal.png" },
		.emissiveTexture = MaterialTextureSource{ U"emissive.png" },
	};

	FileSystem::Remove(objPath);
	FileSystem::Remove(mtlPath);
	REQUIRE(mesh.saveOBJ(objPath, material));

	const std::string expectedOBJ =
		"mtllib mesh3d_material.mtl\n"
		+ std::string{ ExpectedOBJ }.replace(ExpectedOBJ.find("f "), 0, "usemtl Example Material\n");
	CHECK((BlobToString(Blob{ objPath })) == (expectedOBJ));

	constexpr std::string_view ExpectedMTL =
		"newmtl Example Material\n"
		"Kd 0.5 0.25 0.75\n"
		"Ks 0.04 0.04 0.04\n"
		"Ke 0.1 0.2 0.3\n"
		"Ns 6\n"
		"d 0.5\n"
		"Pm 0\n"
		"Pr 0.5\n"
		"illum 2\n"
		"map_Kd example.jpg\n"
		"norm normal.png\n"
		"map_Ke emissive.png\n";
	CHECK((BlobToString(Blob{ mtlPath })) == (ExpectedMTL));

	FileSystem::Remove(objPath);
	FileSystem::Remove(mtlPath);
}

TEST_CASE("Mesh3D OBJ material conversion preserves base color across metallic endpoints")
{
	struct Case
	{
		double metallic, roughness;
		Vec3 diffuse, specular;
		double exponent;
	};
	for (const auto& c : {
		Case{ 0, 0, { 0.5, 0.25, 0.75 }, { 0.04, 0.04, 0.04 }, 1000 },
		Case{ 0.5, 0.5, { 0.25, 0.125, 0.375 }, { 0.27, 0.145, 0.395 }, 6 },
		Case{ 1, 1, { 0, 0, 0 }, { 0.5, 0.25, 0.75 }, 0 },
		Case{ -2, -1, { 0.5, 0.25, 0.75 }, { 0.04, 0.04, 0.04 }, 1000 },
		Case{ 2, 2, { 0, 0, 0 }, { 0.5, 0.25, 0.75 }, 0 } })
	{
		Mesh3DAssembly assembly;
		const auto mesh = assembly.addMesh(MakeTriangleMesh()).value();
		const auto material = assembly.addMaterial(Material{ .baseColor = ColorF{ 0.5, 0.25, 0.75 },
			.metallic = c.metallic, .roughness = c.roughness });
		REQUIRE(assembly.addPart({ .mesh = mesh, .material = material }));
		MemoryWriter obj, mtl;
		REQUIRE(assembly.bake().value().encodeOBJ(obj, mtl, U"material.mtl"));
		const auto text = BlobToString(mtl.getBlob());
		const auto read = [&](const std::string& key, const size_t count)
		{
			const size_t offset = text.find("\n" + key + " ");
			REQUIRE((offset) != (std::string::npos));
			std::istringstream stream{ text.substr(offset + key.size() + 2) };
			Array<double> values(count);
			for (auto& value : values)
			{
				REQUIRE(static_cast<bool>(stream >> value));
			}
			return values;
		};
		const auto kd = read("Kd", 3), ks = read("Ks", 3);
		CHECK(Vec3{ kd[0], kd[1], kd[2] }.epsilonEquals(c.diffuse, 1e-12));
		CHECK(Vec3{ ks[0], ks[1], ks[2] }.epsilonEquals(c.specular, 1e-12));
		CHECK(read("Ns", 1)[0] == Test::Approx(c.exponent));
		CHECK(read("Pm", 1)[0] == Test::Approx(Clamp(c.metallic, 0.0, 1.0)));
		CHECK(read("Pr", 1)[0] == Test::Approx(Clamp(c.roughness, 0.0, 1.0)));
	}
}

TEST_CASE("Mesh3D::saveOBJ with Material rejects invalid input")
{
	const FilePath objPath{ Test::OutputPath(U"mesh3d_invalid_material.obj") };
	const FilePath mtlPath{ Test::OutputPath(U"mesh3d_invalid_material.mtl") };
	const Mesh3D mesh = MakeTriangleMesh();

	FileSystem::Remove(objPath);
	FileSystem::Remove(mtlPath);

	SECTION("non-finite value")
	{
		Material material;
		material.roughness = std::numeric_limits<double>::quiet_NaN();
		CHECK_FALSE(mesh.saveOBJ(objPath, material));
	}

	SECTION("invalid material name")
	{
		Material material;
		material.name = U"First\nSecond";
		CHECK_FALSE(mesh.saveOBJ(objPath, material));
	}

	SECTION("unsupported UV set")
	{
		Material material;
		material.baseColorTexture = MaterialTextureSource{ U"example.jpg", 1 };
		CHECK_FALSE(mesh.saveOBJ(objPath, material));
	}

	SECTION("OBJ path collides with MTL path")
	{
		const FilePath collisionPath{ Test::OutputPath(U"mesh3d_invalid_material.MTL") };
		FileSystem::Remove(collisionPath);
		CHECK_FALSE(mesh.saveOBJ(collisionPath, Material{}));
		CHECK_FALSE(FileSystem::Exists(collisionPath));
	}

	CHECK_FALSE(FileSystem::Exists(objPath));
	CHECK_FALSE(FileSystem::Exists(mtlPath));
}

TEST_CASE("Mesh3D::encodeOBJ converts handedness and ignores tangents")
{
	Mesh3D mesh = MakeTriangleMesh();
	mesh.indices.push_back(TriangleIndex32{ 2, 1, 0 });
	mesh.vertices[0].tangent = Float4{
		std::numeric_limits<float>::quiet_NaN(),
		std::numeric_limits<float>::quiet_NaN(),
		std::numeric_limits<float>::quiet_NaN(),
		std::numeric_limits<float>::quiet_NaN()
	};

	const std::string obj = BlobToString(mesh.encodeOBJ());
	CHECK(obj.starts_with(
		"v 1.5 -2 -3.25\n"
		"v 0 0 0\n"
		"v -1 2 -4\n"));
	CHECK(obj.find("vn 0 0 -1\n") != std::string::npos);
	CHECK(obj.ends_with("f 1/1/1 3/3/3 2/2/2\nf 3/3/3 1/1/1 2/2/2\n"));
}

TEST_CASE("Mesh3D::encodeOBJ accepts finite float boundary values")
{
	Mesh3D mesh = MakeTriangleMesh();
	mesh.vertices[0].pos = Float3{
		std::numeric_limits<float>::max(),
		std::numeric_limits<float>::lowest(),
		std::numeric_limits<float>::denorm_min()
	};
	mesh.vertices[0].tex = Float2{
		std::numeric_limits<float>::max(),
		std::numeric_limits<float>::lowest()
	};
	mesh.vertices[0].normal = Float3{
		std::numeric_limits<float>::denorm_min(),
		-std::numeric_limits<float>::denorm_min(),
		std::numeric_limits<float>::max()
	};

	const Blob blob = mesh.encodeOBJ();
	CHECK_FALSE(blob.isEmpty());

	const std::string obj = BlobToString(blob);
	CHECK((obj.find("inf")) == (std::string::npos));
	CHECK((obj.find("nan")) == (std::string::npos));
}

TEST_CASE("Mesh3D::encodeOBJ rejects invalid input")
{
	SECTION("empty mesh")
	{
		MemoryWriter writer;
		CHECK_FALSE(Mesh3D{}.encodeOBJ(writer));
		CHECK(writer.getBlob().isEmpty());
		CHECK(Mesh3D{}.encodeOBJ().isEmpty());
	}

	SECTION("vertices without triangles")
	{
		Mesh3D mesh = MakeTriangleMesh();
		mesh.indices.clear();
		CHECK(mesh.encodeOBJ().isEmpty());
	}

	SECTION("out-of-range index")
	{
		Mesh3D mesh = MakeTriangleMesh();
		mesh.indices[0].i2 = 3;
		CHECK(mesh.encodeOBJ().isEmpty());
	}

	SECTION("non-finite position")
	{
		Mesh3D mesh = MakeTriangleMesh();
		mesh.vertices[0].pos.x = std::numeric_limits<float>::infinity();
		CHECK(mesh.encodeOBJ().isEmpty());
	}

	SECTION("non-finite texture coordinate")
	{
		Mesh3D mesh = MakeTriangleMesh();
		mesh.vertices[0].tex.y = std::numeric_limits<float>::quiet_NaN();
		CHECK(mesh.encodeOBJ().isEmpty());
	}

	SECTION("non-finite normal")
	{
		Mesh3D mesh = MakeTriangleMesh();
		mesh.vertices[0].normal.z = -std::numeric_limits<float>::infinity();
		CHECK(mesh.encodeOBJ().isEmpty());
	}
}

TEST_CASE("Mesh3D::encodeOBJ reports writer failure")
{
	const Mesh3D mesh = MakeTriangleMesh();

	BinaryFileWriter closedWriter;
	CHECK_FALSE(mesh.encodeOBJ(closedWriter));

	ShortWriter shortWriter;
	CHECK_FALSE(mesh.encodeOBJ(shortWriter));
}

TEST_CASE("Mesh3D::saveOBJ preserves MTL when OBJ cannot be opened")
{
	const FilePath directory = FileSystem::UniqueFilePath(Test::OutputPath(U"mesh3d/"));
	REQUIRE(FileSystem::CreateDirectories(directory));
	const FilePath objPath = (directory + U"/blocked.obj");
	const FilePath mtlPath = (directory + U"/blocked.mtl");
	REQUIRE(FileSystem::CreateDirectories(objPath));
	{
		BinaryFileWriter writer{ mtlPath };
		REQUIRE(writer);
		REQUIRE((writer.write("keep", 4)) == (int64{ 4 }));
	}
	CHECK_FALSE(MakeTriangleMesh().saveOBJ(objPath, Material{}));
	CHECK((BlobToString(Blob{ mtlPath })) == ("keep"));
	FileSystem::Remove(directory);
}
