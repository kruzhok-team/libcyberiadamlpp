# The Cyberiada State Machine C++ Library API

The API is the installed header `cyberiada/cyberiadamlpp.h`, namespace `Cyberiada`; its
comments are the reference of every call. This document gives the class model, the regions of
a state and the architecture documents.

## The class model

```
 Element                       type, id, name, formal name, parent; geometry, copy, dump
 ├── Comment                   informal, formal (CGML_META, CGML_COMPONENT); its subjects
 ├── Vertex                    a point, a color
 │   ├── Pseudostate
 │   │   ├── InitialPseudostate, TerminatePseudostate
 │   │   ├── ChoicePseudostate                  a rect
 │   │   ├── HistoryPseudostate                 shallow, deep
 │   │   └── ConnectionPoint                    entry, exit
 │   ├── FinalState
 │   ├── Port                  a port of an ArchElement
 │   └── Junction
 ├── ElementCollection         the children
 │   ├── State                 the actions; the children or the regions
 │   │   └── SubmachineState
 │   ├── Region                one of several regions of a state
 │   ├── StateMachine          the transitions, the isomorphism check, the diff
 │   ├── Architecture          the implicit root of an architecture
 │   ├── ArchElement           an element: records, ports
 │   ├── Level                 a level: records, elements, junctions
 │   └── Document              metainformation, the factory, read/write, the checks
 │       └── LocalDocument     a file: open, save, save_as
 ├── Transition                source, target, action, the edge geometry
 └── Connection                port|junction to port|junction, records

 Exception
 ├── FileException
 ├── FormatException
 │   ├── XMLException
 │   ├── CybMLException
 │   │   └── ActionException
 │   ├── MetainformationException
 │   ├── FAException
 │   └── ArchException
 ├── ParametersException
 │   ├── NotFoundException
 │   └── AmbiguousReferenceException
 ├── AssertException
 └── NotImplementedException
```

`Document` wraps the C `CyberiadaDocument` of libcyberiadaml: every read, write, check and
diff goes through the C library.

## Regions

A state with one region has no `Region`: its children are the children of the `State`, the
region rect is `State::get_region_geometry_rect()`. A state with several (orthogonal) regions
holds the `Region` elements only, and they hold the children:

```
 one region                         several regions
 State p0  (region rect)            State p0
 ├── InitialPseudostate             ├── Region p0-0:  (rect)
 └── State                          │   ├── InitialPseudostate
                                    │   └── State
                                    └── Region p0-1:  (rect)
                                        └── State
```

```cpp
class Region: public ElementCollection;            // elementRegion; an id and a rect, no name

bool                        State::has_regions() const;
std::vector<const Region*>  State::get_regions() const;   // and the non-const one
Region* Document::new_region(State* state, const Rect& r = Rect());
Region* Document::new_region(State* state, const ID& id, const Rect& r = Rect());
```

- The children of a state are either regions or other elements, never both: a new element of a
  state with regions takes a `Region` as the parent, otherwise `ParametersException`.
- `new_region` of a state with children first moves them, with the region rect, into a region
  of their own. The generated id is `<state id>-<number>:`. A submachine state takes no regions.
- A state left with one `Region` is written as a state with one region and is read again
  without the `Region`; the region id is kept only for several regions.
- The rect of a region is relative to the state, the children are relative to the region, or to
  the state when the region has no rect. For several regions the region rect of the `State` is
  not used.
- A region has no name and no color. The qualified name skips it, so two states of different
  regions may have the same qualified name; the id tells them apart.
- A region is not an end of a transition and not a subject of a comment.
- `find_element_by_id`, `find_elements_by_type(s)`, `get_substates`, `get_vertexes`, `diff` and
  the isomorphism check look inside the regions. A program that walks `get_children()` meets
  `elementRegion` there.

## Checks

| Call | Rules | Exception with `strict` |
|---|---|---|
| `check_sm()` | the constraints of ПНСТ 984 | none, the findings only |
| `check_fa()` | EXT-FA | `FAException` |
| `check_arch()` | EXT-ARCH | `ArchException` |

```cpp
struct SMFinding {
    String clause;        // the clause of the standard, "7.6.5"
    ID     element;       // the node or the transition, empty for the document
    String message;
};
typedef std::vector<SMFinding> SMFindingList;

SMFindingList Document::check_sm() const;   // empty without findings and for an architecture
```

## Text notation (experimental)

```cpp
String         Document::encode_text(bool skip_meta = false) const;
const Element* Document::find_element_by_reference(const String& reference) const;
Element*       Document::find_element_by_reference(const String& reference);
String         Document::reference_to_element(const Element* element) const;
```

CyberiadaML-Text, the text of a diagram for a reader or a language model; the notation and the
references are those of libcyberiadaml (its `docs/API.md`, Text notation). `skip_meta` leaves
out the `format:` line and the metainformation.

| `find_element_by_reference` | |
|---|---|
| nothing found | `NotFoundException` |
| several elements | `AmbiguousReferenceException`, the message is the reference |
| a bad syntax | `ParametersException` |
| an architecture, all the calls | `NotImplementedException` |

Each call converts the document to the C model.

## Architecture documents

A document of the dialect `Cyberiada-GraphML-Architecture-1.0` (compat-tests
`docs/ARCH-extension.md`, the EXT-ARCH profile), on the C model of libcyberiadaml (its
`docs/API.md`, Architecture documents). The classes map one to one onto the C nodes and edges:

| Dialect | Class (`ElementType`) | C | Like |
|---|---|---|---|
| the root graph | `Architecture` (`elementArchitecture`) | `cybNodeArchitecture` | `StateMachine` |
| element: `dName` = id, the body | `ArchElement` (`elementArchElement`) | `cybNodeElement` | `State` |
| port (`dVertex port`) | `Port` (`elementPort`) | `cybNodePort` | `ConnectionPoint` |
| junction (`dVertex junction`) | `Junction` (`elementJunction`) | `cybNodeJunction` | `ChoicePseudostate` |
| level: `level/`, `time/` | `Level` (`elementLevel`) | `cybNodeLevel` | `State` |
| connection (`label/`) | `Connection` (`elementConnection`) | `cybEdgeConnection` | `Transition` |
| comments, comment links | `Comment`, `CommentSubject` | as now | |

The element types are appended to `ElementType`, so the values of the others hold (the ABI).
`ArchElement` is not `Element`: the base class of every element keeps the name. `ArchElement`,
`Level` and `Connection` share the records of `RecordHolder`.

### Reading and writing

```cpp
void LocalDocument::open(const String& path, DocumentFormat f, DocumentGeometryFormat gf,
                         bool reconstruct, bool reconstruct_sm, bool skip_empty_events,
                         bool simplify_ids, bool skip_meta_format, bool strict,
                         bool architecture);
void Document::decode(const String& buffer, DocumentFormat& format, String& format_str,
                      DocumentGeometryFormat gf, bool reconstruct, bool reconstruct_sm,
                      bool skip_empty_events, bool simplify_ids, bool skip_meta_format,
                      bool strict, bool architecture);
bool Document::is_architecture() const;
Architecture* Document::get_architecture();   // NULL for a state machine document
```

The new last parameter asks for an architecture (`CYBERIADA_FLAG_ARCHITECTURE`); the old
signatures with their defaults stay as overloads for the ABI. Without it an architecture is a `FormatException`
naming it, so a program reading state machines never takes one for a machine; with it a state
machine document reads as before. `save` and `save_as` write an architecture with
`formatCyberiada10`; the yEd and the Lapki formats throw `ParametersException`. With `strict`
a violation of the rules ARCH-1..8 throws `ArchException`. The reconstruct, update and arrange
calls throw `NotImplementedException`; `convert_geometry` works as on a state machine.

A draft keeps what the classes hold: the formal names, the pseudostates and the misplaced ports,
junctions and levels, the records as written (a nameless chunk under the empty name). A
`dCollapsed` or a `dSubmachineState` of an element and the rect of a junction are not kept.

### The model

```
 Document (is_architecture; get_state_machines() is empty)
   meta(): name, platform; no standard version
   Architecture          get_architecture(); children in the document order, get_comments(),
                         get_connections()
     Comment             CGML_META, informal comments
     ArchElement         get_name() = the id (ok), records, get_bound_rect, color, get_ports()
       Port              get_name() = the port name, the point on the element's border
     Junction            the point
     Level               get_name(), kind (level/), time (time/), records, rect
       ArchElement, Junction, Comment
   Connection            the edges of the Architecture: source, target, label, geometry
```

```cpp
struct Record { String name; String value; };
typedef std::vector<Record> Records;

// ArchElement, Level, Connection
const Records& get_records() const;
void           set_records(const Records& records);  // all of them, in order
bool           has_record(const String& name) const;
const String&  get_record(const String& name) const;  // NotFoundException
void           set_record(const String& name, const String& value);  // in place or appended
void           remove_record(const String& name);     // NotFoundException

// ArchElement: the reserved records, empty if absent
const String&  get_element_type() const;    // type/, the first record
const String&  get_title() const;           // name/, the human name
const String&  get_run() const;             // run/, the program allocated to a board
// Level: get_level_kind() (level/), get_time() (time/); Connection: get_label() (label/)
```

The records keep the document order and the text, the names no library knows included; the
editor types them from the element definition. The connection has the geometry of a
transition: `get_geometry_polyline`, `get_source_point`, `get_target_point`, the label point
and rect, `update(...)`, `update_label(...)`.

### The factory

```cpp
void          Document::reset_architecture(const Name& name, const String& platform);
ArchElement*  Document::new_arch_element(ElementCollection* parent, const Name& id,
                                         const String& type, const Rect& r = Rect(),
                                         const Color& color = Color());
Port*         Document::new_port(ArchElement* element, const Name& name,
                                 const Point& p = Point());
Junction*     Document::new_junction(ElementCollection* parent, const Point& p = Point());
Level*        Document::new_level(Architecture* arch, const Name& name, const String& kind,
                                  const Rect& r = Rect());
Connection*   Document::new_connection(Architecture* arch, Element* source, Element* target,
                                       const Polyline& pl = Polyline(),
                                       const Point& sp = Point(), const Point& tp = Point());
```

`reset_architecture` turns the document into an empty architecture (root `G`) with its
`CGML_META`; an empty platform leaves `platform/` out (an architecture of other systems). The parent of an element or a junction is the `Architecture` or a `Level`; the ends
of a connection are ports or junctions, otherwise `ParametersException`. The ids: the element
name, `<element id>:<port name>` for a port, `<source>-<target>` for a connection, generated
for a level and a junction. `new_state_machine` throws `ParametersException` on an
architecture. The comments and the
comment links are made by `new_comment` and `add_comment_to_element` with an
`Architecture` or a `Level` as the parent.

### The check and the diff

```cpp
struct ArchFinding {
    String requirement;   // the testing spec row, "CGML-ARCH-5.1-1"
    String rule;          // the dialect rule, "ARCH-5"
    ID     element;       // the node or the edge, empty for the document
    String message;
};
typedef std::vector<ArchFinding> ArchFindingList;

ArchFindingList Document::check_arch() const;
```

`check_arch` gives every EXT-ARCH violation whatever the strictness of the read, empty for a
compliant architecture and for a state machine document. `Document::diff` takes two
architectures, reported in `machines`: the elements, ports, junctions and levels as
`diffKindNode`, the connections as `diffKindConnection` (appended), a change of the records as
the flag `diffRecords` (`CYBERIADA_DIFF_FLAG_RECORDS`). The isomorphism check is a state
machine's only.
