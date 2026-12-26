# GeoJSON atlas

Explore Japan and the world with the two maps in `example/geojson/`. The program
converts each feature once and keeps its name, bounds and geometry. Both
drawing and picking use the same camera transform. The maps use a linear
longitude and latitude scale, with north at the top.

## Execution

1. Run `python3 app-dev/run.py Test/Manual/GeoJSON.md` on macOS or
   `python app-dev/run.py Test/Manual/GeoJSON.md` in a VS x64 developer shell
   on Windows. Append `-- --japan` to start with Japan.
2. Zoom with the wheel or Up and Down. Pan with WASD or hold the right
   mouse button and move the pointer away from the press position.
3. Hover over a region, click it, then move over water. Click water to clear
   the selection. Press B to compare the fills with and without borders.
4. Press Space to switch maps. Try Hokkaido and the islands of Kagoshima
   in Japan, then Lesotho, Okinawa and Fiji on the world map. Press R to reset the view and clear the selection.

## Expected results

- The world map shows 242 countries and regions. The Japan map shows 47
  prefectures. Switching maps resets the camera and selection.
- Hovering turns the whole feature white and displays its Japanese and
  English names. A clicked feature stays coral when the pointer moves away.
  Picking any island in a feature highlights its other islands too.
- Lesotho can be selected inside the hole in South Africa. Fiji has parts
  at both edges of the map, with no strip of land across the Pacific.
- Borders stay about one pixel wide as you zoom. Panning off the map and
  back restores the shapes and preserves the selection.

## Complete Main.cpp

```cpp
# include <Siv3D.hpp>

namespace
{
	struct Region
	{
		String name;
		ColorF color;
		RectF bounds;
		MultiPolygon shape;
	};

	Array<Region> LoadRegions(FilePathView path, const GeoJSON2DOptions& options)
	{
		const auto map = GeoJSON::LoadResult(path);
		if (!map) { throw Error{ map.error().message() }; }

		constexpr std::array colors{
			ColorF{ U"#F6BF72" }, ColorF{ U"#49BDB4" }, ColorF{ U"#F39F8A" },
			ColorF{ U"#86B9E6" }, ColorF{ U"#ACDDAA" }, ColorF{ U"#BBAEE8" },
			ColorF{ U"#F5DDB0" }
		};
		const auto colorPath = U"/color"_jsonPointer;
		Array<Region> regions;
		regions.reserve(map->features().size());

		for (const auto& feature : map->features())
		{
			auto shape = feature.toMultiPolygon(options);
			if (!shape) { throw Error{ shape.error().message() }; }
			if (shape->isEmpty()) { continue; }

			const auto& properties = feature.properties();
			auto name = Format(properties[U"name_ja"].get<String>(), U"    ",
				properties[U"name_en"].get<String>());

			// The world map supplies color numbers from 1 to 7.
			// Japan's features are already in prefecture code order.
			const auto color = properties.find(colorPath);
			const size_t index = color ? (color->get<size_t>() - 1) : regions.size();
			regions.push_back({ std::move(name), colors[index % colors.size()],
				shape->boundingRect(), std::move(*shape) });
		}
		return regions;
	}
}

void Main()
{
	Window::Resize(1280, 800);
	const GeoJSON2DOptions worldView{ .origin = { 0, 0 }, .scale = { 3.3, -3.3 } };
	const GeoJSON2DOptions japanView{ .origin = { 135, 35 }, .scale = { 25, -28 } };
	const auto world = LoadRegions(U"example/geojson/countries.geojson", worldView);
	const auto japan = LoadRegions(U"example/geojson/japan.geojson", japanView);

	const Font title{ 30, Typeface::Heavy }, label{ 17, Typeface::Medium };
	const Font names{ 22, Typeface::CJK_Regular_JP };
	const ColorF ink{ U"#0C2138" }, sea{ U"#173E5C" }, mint{ U"#66E0C9" };
	const ColorF muted{ U"#ABC6DB" }, coral{ U"#FF6067" };
	const Rect viewport{ 0, 72, 1280, 656 };
	Camera2D camera{ Vec2::Zero(), 1.0, Camera2DControl::Default.minZoom(0.75).maxZoom(64) };
	bool showJapan = System::GetCommandLineArgs().contains(U"--japan");
	bool borders = true;
	const Region* selected = nullptr;

	while (System::Update())
	{
		const bool switching = KeySpace.down();
		if (switching || KeyR.down())
		{
			if (switching) { showJapan = !showJapan; }
			camera.jumpTo(Vec2::Zero(), 1.0);
			selected = nullptr;
		}
		if (KeyB.down()) { borders = !borders; }
		camera.update();

		const auto& regions = showJapan ? japan : world;
		const bool overMap = viewport.mouseOver();
		const Region* hovered = nullptr;
		viewport.draw(Arg::top = sea, Arg::bottom = ink);
		{
			const auto transform = camera.createTransformer();
			const double pixel = (1.0 / camera.getScale());
			const RectF view = camera.getRegion(viewport.size).stretched(pixel);
			const Vec2 grid = showJapan ? (japanView.scale * 5) : (worldView.scale * 30);
			for (int32 i = -6; i <= 6; ++i)
			{
				Line{ i * grid.x, view.y, i * grid.x, view.y + view.h }.draw(pixel, ColorF{ 1, 0.07 });
				Line{ view.x, i * grid.y, view.x + view.w, i * grid.y }.draw(pixel, ColorF{ 1, 0.07 });
			}

			if (overMap)
			{
				for (const auto& region : regions)
				{
					if (region.bounds.mouseOver() && region.shape.mouseOver())
					{
						hovered = &region;
						break;
					}
				}
				if (MouseL.down()) { selected = hovered; }
			}

			for (const auto& region : regions)
			{
				if (!view.intersects(region.bounds)) { continue; }
				const ColorF fill = (&region == selected) ? coral
					: ((&region == hovered) ? ColorF{ 1 } : region.color);
				region.shape.draw(fill);
				if (borders) { region.shape.drawFrame(pixel, ink); }
			}
		}
		camera.draw(mint);

		Rect{ 0, 0, 1280, 72 }.draw(ink);
		Circle{ 48, 36, 17 }.drawFrame(2, mint);
		Ellipse{ 48, 36, 8, 17 }.drawFrame(2, mint);
		Line{ 31, 36, 65, 36 }.draw(2, mint);
		title(showJapan ? U"Japan" : U"World").draw(Anchor::MiddleLeft, 82, 36);
		label(regions.size(), showJapan ? U" prefectures" : U" countries and regions")
			.draw(Anchor::MiddleLeft, 203, 37, muted);
		if (const Region* focus = hovered ? hovered : selected)
		{
			names(focus->name).draw(Anchor::MiddleRight, 1248, 36,
				(focus == selected) ? coral : ColorF{ 1 });
		}
		else
		{
			label(U"Made with Natural Earth").draw(Anchor::MiddleRight, 1248, 36, muted);
		}

		Rect{ 0, 728, 1280, 72 }.draw(ink);
		Line{ 32, 728, 1248, 728 }.draw(1, sea);
		const auto hint = [&](int32 x, StringView key, StringView action)
		{
			const RectF box = label(key).draw(Anchor::MiddleLeft, x, 764, mint);
			label(action).draw(Anchor::MiddleLeft, box.x + box.w + 10, 764, muted);
		};
		hint(32, U"Space", showJapan ? U"World map" : U"Japan map");
		hint(238, U"Wheel", U"Zoom");
		hint(410, U"WASD", U"Pan");
		hint(560, U"Click", U"Select");
		hint(720, U"B", U"Borders");
		hint(870, U"R", U"Reset");
		label(U"{:.1f}×"_fmt(camera.getScale())).draw(Anchor::MiddleRight, 1248, 764);
	}
}
```
