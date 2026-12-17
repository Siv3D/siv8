# JSON

[JSON.hpp](../../Siv3D/include/Siv3D/JSON.hpp) defines the public contract.
The class provides a DOM for configuration files and API payloads: objects,
arrays, strings, booleans, null, signed/unsigned 64-bit integers and double
precision numbers. It supports editing, iteration, text formatting, file I/O,
and BSON, CBOR and MessagePack conversion. Engine types use
[JSONSerialization.hpp](../../Siv3D/include/Siv3D/JSONSerialization.hpp).

[JSONSchema.hpp](../../Siv3D/include/Siv3D/JSONSchema.hpp) provides reusable
schema validation. See [JSON Schema](schema-validation.md) for the jsoncons
integration, known limits and performance measurements.

## GeoJSON

[GeoJSON.hpp](../../Siv3D/include/Siv3D/GeoJSON.hpp) exposes read-only access to
features and geometries. The implementation credits torin (yurkth) for the
original v0.6 feature. The [map example](../../Test/Manual/GeoJSON.md) loads the
bundled Natural Earth maps and stores the converted shapes for drawing and picking.

- `LoadResult`, `ParseResult` and `FromJSONResult` read the JSON DOM once. They
  retain independent attributes, IDs and packed positions with ranges for lines
  and rings. Position arrays include the closing point. The input DOM can be
  released. Geometry collection recursion is limited to 64 levels after parsing.
- `toMultiPolygon` applies the requested origin and scale, normalizes winding
  and removes duplicate closing and consecutive points. It checks topology and
  optionally simplifies the rings before triangulation. Simplification checks
  each polygon independently. Keep it disabled for matching shared borders.
  The caller must split shapes that cross the antimeridian before conversion.
- A single filled polygon can use 65,535 vertices including holes. The same
  limit protects 16-bit Earcut indices in ordinary contour-based polygon
  construction. GeoJSON also checks the D3D11 limit of 262,144 indices per
  request. Outline drawing has separate line geometry limits. An error identifies
  the affected component and discards the entire conversion result. The source
  coordinates remain available for another attempt.

Run `./macOS/run-tests.sh '--test-case=GeoJSON.*,Polygon.*'` for the
[reader and conversion tests](../../Test/Test_GeoJSON.cpp) and
[polygon tests](../../Test/Test_Polygon.cpp). When profiling, measure loading,
shape preparation and repeated drawing separately. Drawing with borders also
builds line geometry on each frame.

## Reading application data

The [application guide](../../app-dev/guides/json.md) covers parse failures,
optional keys, array iteration, editing, JSON Pointer and retaining independent values.

Floating-point values are truncated toward zero for integer conversion.
Non-finite values and results outside the target range cause `get<T>()` to
throw `Error`, `getOpt<T>()` to return `none` and `getOr<T>()` to return the
fallback. The [conversion check](../development/third-party.md#json-for-modern-c)
also applies to array elements and integer fields decoded with `get_to`.
Narrowing an integer can still wrap. Validate application constraints before
using values as indices, sizes, identifiers, or counts.

The parser accepts C/C++ comments and retains the last value of a duplicate key.
It skips comment bytes without checking their UTF-8 encoding. Use a separate
validator when strict syntax or whole-input UTF-8 validation matters. The JSON
interchange baseline is [RFC 8259](https://www.rfc-editor.org/rfc/rfc8259).
Integer tokens beyond the stored integer ranges can become doubles, losing
precision. Extremely large exponents fail to parse.

The [built-in serializers](../../Siv3D/src/Siv3D/JSONSerialization/SivJSONSerialization.cpp)
use JSON strings for `BigInt` and `BigFloat`. Use the round-trip precision of
`BigFloat::to_string` here. Its default fixed notation rounds tiny values to
zero and can produce long strings for large exponents. A string that the target type
rejects follows the same `get`, `getOpt` and `getOr` failure rules as other
conversion errors, including inside arrays. Keep the conversion of numeric
parse errors local to these serializers so exceptions from user code can
still propagate.

## Ownership and editing

Copy construction preserves the source's ownership mode. Assignment writes to
the destination and copies the contents when either side borrows, since the
source and destination can overlap. Keep JSON operands out of the forwarding
assignment template, including the const temporaries returned by subscripting
and iteration. `swap()` exchanges the handles and their ownership state.

`arrayView()` uses the same borrowed element semantics as subscripting. It skips
the index strings produced by [key/value iteration](../../Siv3D/src/Siv3D/JSONIterator/SivJSONIterator.cpp).
Both `root["items"]` and `JSON::Parse("[1]")` are temporaries. The former borrows
from the root, so a view of it needs no allocation and the root must survive.
The latter owns its array, so the view takes over the elements and shares their
lifetime with copies of the view. Individual iterators and elements never extend
that lifetime. Scalar values have no key for the key/value loop interface.

`save()` and `saveMinified()` check the tree for Invalid before opening the file.
The underlying text formatter emits a diagnostic token for such nodes, including
failed parses assigned to a child. This check costs a traversal on file saves.

## JSON Pointer

[JSONPointer.hpp](../../Siv3D/include/Siv3D/JSONPointer.hpp) implements the
[RFC 6901](https://www.rfc-editor.org/rfc/rfc6901.html) string representation.
A pointer owns decoded UTF-8 tokens independently of the document.
The [resolver](../../Siv3D/src/Siv3D/JSONPointer/SivJSONPointer.cpp) treats a
token such as `01` as an ordinary object key. Only an array requires a canonical
unsigned decimal index. The empty pointer selects the node itself, including
an Invalid node reported by schema validation. The path `/` selects an empty key.

Share the checked traversal between `at`, `find` and `contains`. Avoid forwarding
to mutable `ordered_json::operator[](json_pointer)`, which can insert keys,
grow arrays and leave partial changes on failure. The underlying
`contains(json_pointer)` can throw on an empty or overflowing array index.
For a mutable handle that borrows a const node, check membership before detaching
so a failed lookup keeps the original reference. Use const access for read-only
work. Assigning between engaged `Optional<JSON>` results can write through the
previously borrowed JSON. Bind each search result to a fresh variable.

### Measuring lookup cost

Run `CONFIGURATION=Release ./macOS/run-tests.sh '--test-case=JSONPointer.benchmark'`
to compare parsing, subscripting, prepared lookup and schema location lookup.
Keep timing thresholds out of correctness tests.

On Apple M2 with Apple Clang 21 and macOS Release (`-Os`), a separate comparison
used the median of three runs of 31 timed batches. Successful value lookups
include conversion to `size_t`. The document and prepared paths were constructed
outside the timed region. The baseline for `findInstance()` parsed a nlohmann
pointer and caught lookup exceptions. Times are in nanoseconds per call.

| Operation | `/enemies/3/hp` | `/enemies/3/missing` |
|---|---:|---:|
| Parse only | 105 | 113 |
| Three subscripts | 57 | — |
| Prepared `at` | 58 | — |
| Prepared `find` | 54 | 32 |
| Prepared `contains` | 42 | 33 |
| `findInstance()` including parsing | 157 | 149 |
| Previous `findInstance()` | 258 | 5,772 |

In a separate allocation check, prepared const lookups (including misses for
`find` and `contains`) made no C++ `new` calls for these paths, an escaped Unicode
path, a 24-level path and a 512-key object. Searching the last of 512 keys
still took about 1.74 µs because object lookup is linear.

## Representation and limits

- Objects preserve insertion order. Equality is also sensitive to object key
  order because the storage is `nlohmann::ordered_json`.
- Non-finite numbers constructed in memory format as `null`. Binary data is an
  extension, not a JSON text type; use binary formats when preserving it.
- `flatten()` / `unflatten()` do not preserve empty arrays and empty objects:
  they become null. Numeric object keys can also be interpreted as array indices.
- BSON requires an object root. This bundled implementation represents integers
  above `INT64_MAX` using BSON type 0x11, which the
  [BSON specification](https://bsonspec.org/spec.html) defines as Timestamp.
  Siv3D can round-trip this extension, but other consumers see a timestamp,
  not a generic unsigned integer. BSON can also introduce binary subtype 0
  metadata, so compare `getBinary()` when checking the payload alone.
- JSON Patch, SAX/streaming parsing, and parser resource limits are not exposed
  by this wrapper. These are optional capabilities beyond ordinary DOM editing.
- The full document is held in memory. Object lookup uses the ordered container's
  linear search, so very wide objects and repeated lookups need workload-specific
  performance evaluation. There is no depth/size budget for untrusted input.

Pending changes that need contract or lower-layer design decisions are tracked
in [TODO.md](../../TODO.md), including strict input handling and preserving
existing files on write failure. The wrapper uses several exception families.
`Parse`/`Load`, `get`, checked array access and const object
access translate documented failures to `Error`, while other delegated
operations can throw `JSON::json_base::exception`. Custom serializers and custom
readers may propagate their own exceptions.

## Validation

[Core JSON tests](../../Test/Test_JSON.cpp) cover grammar, Unicode, escapes,
embedded NUL, numeric boundaries, invalid input, conversion templates, editing,
borrowed values, iterators, file/reader failures, text and binary round trips,
and generated nested/wide data. [Serialization tests](../../Test/Test_JSONSerialization.cpp)
cover multiprecision numbers and geometry types. [Pointer tests](../../Test/Test_JSONPointer.cpp)
cover path parsing, composition, checked traversal and borrowing. [Schema tests](../../Test/Test_JSONSchema.cpp)
exercise schema preparation, validation and diagnostic retrieval.
The [fixture notes](../../Test/data/json/README.md)
describe byte-sensitive file inputs.

Run the host's documented [test workflow](../development/README.md#build-and-test).
On macOS, `./macOS/run-tests.sh '--test-case=JSON*'` runs the focused checks;
`./macOS/run-tests.sh` runs the full suite. These tests do not establish unlimited
input depth/size support or power-loss-safe disk persistence.
