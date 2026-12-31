# libcyberiadamlpp project changelog

## Version 1.3.1 (unreleased)

Added:
- the text notation CyberiadaML-Text, experimental (libcyberiadaml 1.3.1 required):
  `Document::encode_text`, `Document::find_element_by_reference`, `Document::reference_to_element`,
  `AmbiguousReferenceException`.

## Version 1.3.0

Added:
- several regions of a state: `Region` (`elementRegion`), `State::has_regions`, `get_regions`,
  `Document::new_region`; a state with one region is as before (docs/API.md, Regions).
- the do activity `actionDo`.
- the check of the PNST 984 constraints `Document::check_sm` (libcyberiadaml 1.3.0).

Fixed:
- a read state machine keeps its formal name.
- a copied state keeps its formal name and the collapsed flag.

## Version 1.2.2

Added:
- the architecture documents (`Cyberiada-GraphML-Architecture-1.0`, EXT-ARCH, libcyberiadaml
  1.2.1): `Architecture`, `ArchElement`, `Port`, `Junction`, `Level`, `Connection` and their
  records, the `architecture` overloads of `open` and `decode`, the factory,
  `Document::check_arch`, `ArchException`, the diff flag `diffRecords` and the kind
  `diffKindConnection`.
- `reset_architecture` takes an empty platform: an architecture of other systems.

Fixed:
- a new element of an architecture is kept before the connections in its collection, as the
  writer serialises nodes then edges, so adding a block no longer reorders the document across a
  save-reopen (`add_element` treated only a transition as an edge, not a connection).
- a failed layout call frees its C document.
- installed outside the system folders, the library loads the libcyberiadaml of its prefix, not
  an older system copy (an install RUNPATH).
- the document bounds under the Qt geometry: an overhang the C bound misses (a stored polyline,
  a label) no longer doubles the bounding rect, and a document read again into the same object
  forgets the origin of the one it replaces (test 78).

## Version 1.2.1

Fixed:
- Windows: `LocalDocument::open`, `save` and `save_as` take a non-ASCII
  (UTF-8) path; the file is read in the binary mode.

## Version 1.2.0

Added:
- The new revision diff API of two revisions of a document (libcyberiadaml
  1.2).

## Version 1.1.0

Added:
- `Document::arrange_geometry`: the layout anew, seeded by the existing
  geometry;
- `DocumentMetainformation::regions_stored` / `set_regions_stored`;
- the routing of the layout: `LayoutRouting` (`layoutRoutingPolyline`, as the
  one-argument calls, or `layoutRoutingOrthogonal`);
- the EXT-FA extension: `FAException` for the `CYBERIADA_FA_ERROR`;
- `Comment::update_subject_geometry`, `Comment::update_subject` and
  `Document::update_comment_subject`.

## Version 1.0.8

Added:
- `Document::update_geometry`: the geometry update keeping the drawn elements
  (libhtgeom 1.2); the packages require libcyberiadaml 1.0.8 and libhtreegeom 1.2;
- the test of the wide transition labels inside the reconstructed machine
  border (the point-sourced label rect of libhtgeom 1.1.1).
- `State::set_actions`, `State::clear_actions` and `State::remove_action`: the
  actions of a state replaced, cleared or removed one by one;
- `formatLapki`: the Lapki IDE dialect of Cyberiada 1.0 written for lapki-client and
  lapki-compiler (read as Cyberiada 1.0).

Fixed:
- the detected Arena and Lapki documents are Cyberiada, not legacy yEd.
- `Document::reset` clears the document name together with the metainformation (a
  document opened after a named one kept the old name).

## Version 1.0.7

Changed:
- the full geometry reconstruction follows the libhtgeom 1.1 layered layout.

Fixed:
- minor fixes.

## Version 1.0.6

The version compatible with `libcyberiadaml` 1.0.6 and the CyberiadaML-GraphML 1.0
(PNST_1044-2025) standard.

Added:
- the strict standard checks support;
- the export options and the yEd dialects on saving;
- the event propagation keywords in actions;
- the comment subjects on transitions;
- the declared geometry format of the document (`none` / `short` / `full`);
- the ctest-based test suite with the valgrind checks.

Fixed:
- the geometry reconstruction and the bounding rect calculation;
- the CMake package configuration is installed into its own directory;
- minor fixes.

## Version 1.0

Stable version of the C++ binding library for the `libcyberiadaml` project.

Known issues:
- limited standard API;
- bounding rect issues.

