/* -----------------------------------------------------------------------------
 * The Cyberiada GraphML library implemention
 *
 * The C++ library header
 *
 * Copyright (C) 2024-2025 Alexey Fedoseev <aleksey@fedoseev.net>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 3 of the License, or (at your option) any later version.
 * 
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see https://www.gnu.org/licenses/
 *
 * ----------------------------------------------------------------------------- */

#ifndef __CYBERIADA_ML_CPP_H
#define __CYBERIADA_ML_CPP_H

/* The version of the library itself */

#define CYBERIADA_ML_CPP_LIB_VERSION_MAJOR 1
#define CYBERIADA_ML_CPP_LIB_VERSION_MINOR 3
#define CYBERIADA_ML_CPP_LIB_VERSION_PATCH 0

#include <string>
#include <vector>
#include <ostream>
#include <cyberiada/cyberiadaml.h>

// -----------------------------------------------------------------------------
// The Cyberiada GraphML classes
// -----------------------------------------------------------------------------

namespace Cyberiada {

// -----------------------------------------------------------------------------
// Base types
// -----------------------------------------------------------------------------
    // Cyberiada diagram element types:
	enum ElementType {
		elementRoot = 0,             // document (root namespace)
		elementSM,                   // state machine
		elementSimpleState,          // simple state
		elementCompositeState,       // composite state
		elementComment,              // informal (human-readable) comment node
		elementFormalComment,        // formal (machine-readable) comment node
		elementInitial,              // initial pseudostate
		elementFinal,                // final state
		elementChoice,               // choice pseudostate
		elementTerminate,            // terminate pseudostate
		elementTransition,           // transition
		// appended so the existing values keep their numbers (ABI)
		elementShallowHistory,       // shallow (local) history pseudostate
		elementDeepHistory,          // deep history pseudostate
		elementSubmachineState,      // state with a nested (referenced) machine
		elementEntryPoint,           // entry point pseudostate
		elementExitPoint,            // exit point pseudostate
		// the architecture documents (EXT-ARCH)
		elementArchitecture,         // the implicit root of an architecture
		elementArchElement,          // an element of an architecture
		elementPort,                 // a port of an element
		elementJunction,             // a junction of the connections
		elementLevel,                // a level of an architecture
		elementConnection,           // a connection of ports and junctions
		elementRegion                // one of several regions of a state
	};

	enum TransitionType {
		transitionExternal = 0,      // external transition
		transitionLocal              // local transition
	};

	typedef std::string String;
	typedef String ID;
	typedef String Name;
	typedef String QualifiedName;
	typedef String Color;

	const String QUALIFIED_NAME_SEPARATOR = "::";
	const String ACTION_ENTRY_TRIGGER = "entry";
	const String ACTION_EXIT_TRIGGER = "exit";
	const String ACTION_DO_TRIGGER = "do";
	const String REGION_NAME_SUFFIX = ":";

	enum DocumentFormat {
		formatCyberiada10 = 0,                      // Cyberiada 1.0 format
		formatLegacyYED = 1,                        // Legacy YED-based Berloga/Ostranna format:
		                                            // the dialect is detected while reading, the Ostranna one is written
		formatLegacyYEDOstranna = 2,                // Write the YED Ostranna dialect
		formatLegacyYEDBerloga16 = 3,               // Write the YED Berloga 1.6 dialect
		formatLapki = 4,                            // Write the Lapki IDE dialect of Cyberiada 1.0 (lapki-client,
		                                            // lapki-compiler); read as Cyberiada 1.0
		formatDetect = 99                           // Format is not specified and will be detected while loading
	};

	// Is the format one of the YED dialects?
	bool is_legacy_yed_format(DocumentFormat f);

	enum DocumentGeometryFormat {
		geometryFormatNone,                         // No geometry
		geometryFormatLegacyYED,                    // Legacy YED geometry: absolute coordinates, edges with local center source/target poins 
		geometryFormatCyberiada10,                  // Cyberiada 1.0 geometry: local left-top coordinates, edges based on local border points
		geometryFormatQt,                           // Qt geometry: local centered coordinates, edges based on local border points
	};

	enum LayoutRouting {
		layoutRoutingPolyline,                      // the straight segments through the bends of the layers
		layoutRoutingOrthogonal,                    // the runs along and across the flow
	};

	class Document;
	
// -----------------------------------------------------------------------------
// Geometry
// -----------------------------------------------------------------------------	
	struct Point {
		Point(): valid(false) {}
		Point(double _x, double _y):
			valid(true), x(_x), y(_y) {}
		Point(CyberiadaPoint* p);

		CyberiadaPoint* c_point() const;
		void  round();
		Point round() const;
		String to_str() const;

		bool   valid;
		double x, y;
	};

	class Polyline: public std::vector<Point> {
	public:
		Polyline(): std::vector<Point>() {}
		Polyline(const std::vector<Point>& v): std::vector<Point>(v) {}

		CyberiadaPolyline* c_polyline() const;
		void round();
		String to_str();
	};

	struct Rect {
		Rect(): valid(false), x(0.0), y(0.0), width(0.0), height(0.0) {}
		Rect(double _x, double _y, double _width, double _height):
			valid(true), x(_x), y(_y), width(_width), height(_height) {}
		Rect(CyberiadaRect* r);

		void expand(const Point& p, const Document& d);
		void expand(const Rect& r, const Document& d);
		void expand(const Polyline& pl, const Document& d);
		void round();
		Rect round() const;		
		CyberiadaRect* c_rect() const;
		String to_str() const;

		bool operator==(const Rect& r) const;
		bool operator!=(const Rect& r) const;
		bool almost_equal(const Rect& r) const;
		
		bool   valid;
		double x, y;
		double width, height;
	};
	
	std::ostream& operator<<(std::ostream& os, const Point& p);
	std::ostream& operator<<(std::ostream& os, const Rect& r);
	std::ostream& operator<<(std::ostream& os, const Polyline& pl);
	
// -----------------------------------------------------------------------------
// Base Element
// -----------------------------------------------------------------------------
	class Element {
	public:
		Element(): type(elementRoot), name_is_set(false), parent(NULL) {}
		Element(Element* parent, ElementType type, const ID& id);
		Element(Element* parent, ElementType type, const ID& id, const Name& name);
		Element(const Element& e);
		virtual ~Element() {}

		ElementType            get_type() const { return type; }

		const ID&              get_id() const { return id; }
		void                   set_id(const ID& id);

		bool                   has_name() const { return name_is_set; }
		const Name&            get_name() const { return name; }
		virtual void           set_name(const Name& name);
		bool                   has_qualified_name() const;
		QualifiedName          qualified_name() const;
		QualifiedName          full_qualified_name() const;
		bool                   has_formal_name() const { return formal_name_is_set; }
		const Name&            get_formal_name() const { return formal_name; }
		virtual void           set_formal_name(const Name& formal_name);

		bool                   is_root() const { return !parent; }
		const Element*         get_parent() const { return parent; }
		Element*               get_parent() { return parent; }
		void                   update_parent(Element* p) { parent = p; }
		virtual bool           has_children() const { return false; }
		virtual size_t         children_count() const { return 0; }
		virtual size_t         elements_count() const { return 1; }
		int                    index() const;

		virtual bool           has_geometry() const = 0;
		virtual bool           has_point_geometry() const = 0;
		virtual bool           has_rect_geometry() const = 0;
		virtual Rect           get_bound_rect(const Document& d) const = 0;
		virtual void           clean_geometry() = 0;
		virtual void           round_geometry() = 0;

		friend std::ostream&   operator<<(std::ostream& os, const Element& e);
		virtual CyberiadaNode* to_node() const;

		std::string            dump_to_str() const;
		virtual Element*       copy(Element* parent) const = 0;

	protected:		
		Element*               find_root();
		void                   set_type(ElementType t) { type = t; };
		virtual std::ostream&  dump(std::ostream& os) const;
		void                   check_cyberiada_error(int res, const String& msg = "") const;

	private:		
		ElementType            type;
		ID                     id;
		Name	               name;
		bool                   name_is_set;
		Name                   formal_name;
		bool                   formal_name_is_set;
		Element*               parent;
	};

	std::ostream& operator<<(std::ostream& os, const Element& e);
	
// -----------------------------------------------------------------------------
// Comment
// -----------------------------------------------------------------------------
	enum CommentSubjectType {
		commentSubjectElement = 0,
		commentSubjectName,
		commentSubjectData
	};
	
	class ElementCollection;

	class CommentSubject {
	public:
		CommentSubject(const ID& id, Element* element,
					   const Point& source = Point(), const Point& target = Point(), const Polyline& pl = Polyline());
		CommentSubject(const ID& id, Element* element, CommentSubjectType type, const String& fragment,
					   const Point& source = Point(), const Point& target = Point(), const Polyline& pl = Polyline());
		CommentSubject(const CommentSubject& cs);
		
		CommentSubject&        operator=(const CommentSubject& cs);

		const ID&              get_id() const { return id; }
		CommentSubjectType     get_type() const { return type; }
		const Element*         get_element() const { return element; }
		Element*               get_element() { return element; }

		bool                   has_fragment() const { return has_frag; }
		const String&          get_fragment() const { return fragment; }
		
		bool                   has_geometry() const { return source_point.valid || target_point.valid || has_polyline(); }
		bool                   has_geometry_source_point() const { return source_point.valid; }
		bool                   has_geometry_target_point() const { return target_point.valid; }
		bool                   has_polyline() const { return !polyline.empty(); }
		const Point&           get_geometry_source_point() const { return source_point; }
		const Point&           get_geometry_target_point() const { return target_point; }
		const Polyline&        get_geometry_polyline() const { return polyline; }
        Rect                   get_bound_rect(const Document& d) const;
		void                   clean_geometry();
		void                   round_geometry();
		String                 to_str() const;

	protected:
		std::ostream&          dump(std::ostream& os) const;
		friend std::ostream&   operator<<(std::ostream& os, const CommentSubject& cs);
		// the target pointer is re-bound by the owning comment after a copy
		friend class Comment;
		
	private:
		CommentSubjectType     type;
		ID                     id;
		Element*               element;
		bool                   has_frag;
		String                 fragment;
		Point                  source_point;
		Point                  target_point;
		Polyline               polyline;
	};

	std::ostream& operator<<(std::ostream& os, const CommentSubject& cs);

	class Comment: public Element {
	public:
		Comment(Element* parent, const ID& id, const String& body, bool human_readable = true,
				const String& markup = String(), const Rect& rect = Rect(), const Color& color = Color());
		Comment(Element* parent, const ID& id, const String& body, const Name& name, bool human_readable,
				const String& markup = String(), const Rect& rect = Rect(), const Color& color = Color());
		Comment(const Comment& c);

		bool                             is_human_readable() const { return human_readable; }
		bool                             is_machine_readable() const { return !human_readable; }

		bool                             has_body() const { return !body.empty(); }
		const String&                    get_body() const { return body; }
		void                             set_body(const String& b) { body = b; }
		
		bool                             has_subjects() const { return !subjects.empty(); }
		const std::vector<CommentSubject>& get_subjects() const { return subjects; }
	    const CommentSubject&            add_subject(const CommentSubject& s);
		void                             remove_subject(CommentSubjectType type, const String& fragment);
		void                             remove_subject(size_t index);
		// replace subject index in place, unchecked like add_subject
		const CommentSubject&            update_subject(size_t index, const CommentSubject& s);
		// the geometry of subject index; a fragment subject keeps no target point (PNST 1044 9.1.1)
		void                             update_subject_geometry(size_t index, const Point& source,
																 const Point& target = Point(),
																 const Polyline& pl = Polyline());
		// point the subjects whose target lives under root at that copy of it
		void                             rebind_subjects(ElementCollection& root);

		bool                             has_geometry() const override { return geometry_rect.valid; }
		bool                             has_point_geometry() const override { return false; }
		bool                             has_rect_geometry() const override { return true; }
		const Rect&                      get_geometry_rect() const { return geometry_rect; }
		Rect                             get_bound_rect(const Document& d) const override;
		void                             update_geometry(const Rect& rect) { geometry_rect = rect; }
		void                             clean_geometry() override;
		void                             round_geometry() override;
		
		bool                             has_children() const override { return false; }

        bool                             has_color() const { return !color.empty(); }
		const Color&                     get_color() const { return color; }
		void                             set_color(const Color& c) { color = c; }

		bool                             has_markup() const { return !markup.empty(); }
		const String&                    get_markup() const { return markup; }

		CyberiadaNode*                   to_node() const override;
		CyberiadaEdge*                   subjects_to_edges() const;
		Element*                         copy(Element* parent) const override;

	protected:
	    std::ostream&                    dump(std::ostream& os) const override;
	
	private:
		void                             update_comment_type();

		String                           body;
		String                           markup;
		bool                             human_readable;
		Rect                             geometry_rect;
		std::vector<CommentSubject>      subjects;
		Color                            color;
	};

// -----------------------------------------------------------------------------
// Vertex
// -----------------------------------------------------------------------------
	class Vertex: public Element {
	public:
		Vertex(Element* parent, ElementType type, const ID& id, const Point& pos = Point(),
			   const Color& color = Color());
		Vertex(Element* parent, ElementType type, const ID& id, const Name& name,
			   const Point& pos = Point(), const Color& color = Color());
		Vertex(const Vertex& v);

		bool                   has_geometry() const override { return geometry_point.valid; }
		bool                   has_point_geometry() const override { return true; }
		bool                   has_rect_geometry() const override { return false; }
		const Point&           get_geometry_point() const { return geometry_point; }
		Rect                   get_bound_rect(const Document& d) const override;
		void                   update_geometry(const Point& point) { geometry_point = point; }
		void                   clean_geometry() override;
		void                   round_geometry() override;

		bool                   has_children() const override { return false; }

		bool                   has_color() const { return !color.empty(); }
		const Color&           get_color() const { return color; }
		void                   set_color(const Color& c) { color = c; }

		CyberiadaNode*         to_node() const override;

	protected:
	    std::ostream&          dump(std::ostream& os) const override;

	private:
		Point                  geometry_point;
		Color                  color;
	};

// -----------------------------------------------------------------------------
// Collection of Elements
// (the abstraction of Namespace and Region from the PRIMS standard)
// -----------------------------------------------------------------------------
	typedef std::vector<const Element*> ConstElementList;
	typedef std::vector<Element*>       ElementList;
	typedef std::vector<ElementType>    ElementTypes;
	
	class ElementCollection: public Element {
	public:
		ElementCollection(Element* parent, ElementType type, const ID& id,
						  const Name& name, const Rect& rect = Rect(), const Color& color = Color());
		// without a name
		ElementCollection(Element* parent, ElementType type, const ID& id, const Rect& rect);
		ElementCollection(const ElementCollection& ec);
		virtual ~ElementCollection();

		bool                     has_children() const override { return !children.empty(); } 
		size_t                   children_count() const override { return children.size(); }
		virtual size_t           elements_count() const override;
		ConstElementList         get_children() const;
		const ElementList&       get_children() { return children; };
		const Element*           first_element() const;
		Element*                 first_element();
		const Element*           get_element(int index) const;
		Element*                 get_element(int index);
		const Element*           find_element_by_id(const ID& id) const;
		Element*                 find_element_by_id(const ID& id);
		// re-bind the comment subjects below to the elements found under root
		void                     rebind_subjects(ElementCollection& root);
		ConstElementList         find_elements_by_type(ElementType type) const;
		ConstElementList         find_elements_by_types(const ElementTypes& types) const;
		ElementList              find_elements_by_type(ElementType type);
		ElementList              find_elements_by_types(const ElementTypes& types);
		bool                     has_initial() const;
		bool                     has_history(ElementType history_type) const;
		int                      element_index(const Element* e) const;

		virtual void             add_element(Element* e);
		void                     add_first_element(Element* e);
		virtual void             remove_element(const ID& id);
		void                     clear();

		std::vector<const Vertex*> get_vertexes() const;
		std::vector<Vertex*>       get_vertexes();

		bool                     has_geometry() const override { return geometry_rect.valid; }
		bool                     has_point_geometry() const override { return false; }
		bool                     has_rect_geometry() const override { return true; }
		const Rect&              get_geometry_rect() const { return geometry_rect; }
		Rect                     get_bound_rect(const Document& d) const override;
		// exclude_comments leaves comments out of the union (the SM-border fit),
		// so a comment may sit outside the border; the default keeps them (export)
		Rect                     get_bound_rect(const Document& d, bool exclude_comments) const;
		void                     update_geometry(const Rect& rect) { geometry_rect = rect; }
		void                     clean_geometry() override;
		void                     round_geometry() override;
		
        bool                     has_color() const { return !color.empty(); }
		const Color&             get_color() const { return color; }
		void                     set_color(const Color& c) { color = c; }

		CyberiadaNode*           to_node() const override;

	protected:
		void                     import_nodes_recursively(CyberiadaNode* nodes, Element** metainfo_element = NULL);

		std::ostream&            dump(std::ostream& os) const override;
		void                     copy_elements(const ElementCollection& source);

		ElementList              children;
		
	private:
		Rect                     geometry_rect;
		Color                    color;
	};

// -----------------------------------------------------------------------------
// Pseudostate
// -----------------------------------------------------------------------------
	class Pseudostate: public Vertex {
	public:
		Pseudostate(Element* parent, ElementType type, const ID& id, const Point& p = Point(),
					const Color& color = Color());
		Pseudostate(Element* parent, ElementType type, const ID& id, const Name& name,
					const Point& p = Point(), const Color& color = Color());
	};

// -----------------------------------------------------------------------------
// Initial pseudostate
// -----------------------------------------------------------------------------
	class InitialPseudostate: public Pseudostate {
	public:
		InitialPseudostate(Element* parent, const ID& id, const Point& p = Point(),
						   const Color& color = Color());
		InitialPseudostate(Element* parent, const ID& id, const Name& name, const Point& p = Point(),
						   const Color& color = Color());

		Element*       copy(Element* parent) const override;
	};

// -----------------------------------------------------------------------------
// Choice pseudostate
// -----------------------------------------------------------------------------
	class ChoicePseudostate: public Pseudostate {
	public:
		ChoicePseudostate(Element* parent, const ID& id,
						  const Rect& r = Rect(), const Color& color = Color());
		ChoicePseudostate(Element* parent, const ID& id, const Name& name,
						  const Rect& r = Rect(), const Color& color = Color());
		ChoicePseudostate(const ChoicePseudostate& cp);

		bool                   has_geometry() const override { return geometry_rect.valid; }
		bool                   has_point_geometry() const override { return false; }
		bool                   has_rect_geometry() const override { return true; }
		const Rect&            get_geometry_rect() const { return geometry_rect; }
		void                   update_geometry(const Rect& rect) { geometry_rect = rect; }
		Rect                   get_bound_rect(const Document& d) const override;
		void                   clean_geometry() override;
		void                   round_geometry() override;
		
        bool                   has_color() const { return !color.empty(); }
		const Color&           get_color() const { return color; }
		void                   set_color(const Color& c) { color = c; }

		CyberiadaNode*         to_node() const override;
		Element*               copy(Element* parent) const override;

	protected:
	    std::ostream&          dump(std::ostream& os) const override;

		Rect                   geometry_rect;
		Color                  color;
	};

// -----------------------------------------------------------------------------
// Initial pseudostate
// -----------------------------------------------------------------------------
	class TerminatePseudostate: public Pseudostate {
	public:
		TerminatePseudostate(Element* parent, const ID& id, const Point& p = Point(),
							 const Color& color = Color());
		TerminatePseudostate(Element* parent, const ID& id, const Name& name, const Point& p = Point(),
							 const Color& color = Color());

		Element*               copy(Element* parent) const override;
	};

// -----------------------------------------------------------------------------
// History pseudostate (shallow/local or deep)
// -----------------------------------------------------------------------------
	class HistoryPseudostate: public Pseudostate {
	public:
		// the type is elementShallowHistory or elementDeepHistory
		HistoryPseudostate(Element* parent, ElementType type, const ID& id, const Point& p = Point(),
						   const Color& color = Color());
		HistoryPseudostate(Element* parent, ElementType type, const ID& id, const Name& name,
						   const Point& p = Point(), const Color& color = Color());

		Element*               copy(Element* parent) const override;
	};

// -----------------------------------------------------------------------------
// Connection point (entry/exit point pseudostate)
// -----------------------------------------------------------------------------
	class ConnectionPoint: public Pseudostate {
	public:
		// the type is elementEntryPoint or elementExitPoint
		ConnectionPoint(Element* parent, ElementType type, const ID& id, const Point& p = Point(),
						const Color& color = Color());
		ConnectionPoint(Element* parent, ElementType type, const ID& id, const Name& name,
						const Point& p = Point(), const Color& color = Color());

		Element*               copy(Element* parent) const override;
	};

// -----------------------------------------------------------------------------
// Final state
// -----------------------------------------------------------------------------
	class FinalState: public Vertex {
	public:
		FinalState(Element* parent, const ID& id, const Point& point = Point(),
				   const Color& color = Color());
		FinalState(Element* parent, const ID& id, const Name& name, const Point& point = Point(),
				   const Color& color = Color());

		Element*       copy(Element* parent) const override;
	};

// -----------------------------------------------------------------------------
// Action
// -----------------------------------------------------------------------------	

	// Cyberiada action types:
	typedef enum {
		actionTransition = 0,
		actionEntry,
		actionExit,
		actionDo
	} ActionType;

	typedef String Event;
	typedef String Guard;
	typedef String Behavior;

	// the event handling keyword of a transition action
	typedef enum {
		eventPropagationNone = cybEventPropagationNone,
		eventPropagationBlock = cybEventPropagationBlock,
		eventPropagationPropagate = cybEventPropagationPropagate,
		eventPropagationDefer = cybEventPropagationDefer
	} EventPropagation;

	typedef enum {
		adiffArguments = CYBERIADA_ACTION_DIFF_BEHAVIOR_ARG,
		adiffOrder = CYBERIADA_ACTION_DIFF_BEHAVIOR_ORDER,
		adiffActions = CYBERIADA_ACTION_DIFF_BEHAVIOR_ACTION,
		adiffTypes = CYBERIADA_ACTION_DIFF_TYPES,
		adiffGuards = CYBERIADA_ACTION_DIFF_GUARDS,
		adiffNumber = CYBERIADA_ACTION_DIFF_NUMBER,
		adiffPropagation = CYBERIADA_ACTION_DIFF_PROPAGATION
	} ActionDiff;
	typedef int ActionsDiffFlags;
	
	class Action {
	public:
		Action(ActionType type, const Behavior& behavior = Behavior());
		Action(const Event& trigger = Event(), const Guard& guard = Guard(), const Behavior& behavior = Behavior(),
			   EventPropagation propagation = eventPropagationNone);

		bool                   is_empty_transition() const { return (type == actionTransition && !has_trigger() &&
																	 !has_guard() && !has_behavior()); }
		ActionType             get_type() const { return type; }
		bool                   has_trigger() const { return !trigger.empty(); }
		const Event&           get_trigger() const { return trigger; }
		bool                   has_guard() const { return !guard.empty(); }
		const Guard&           get_guard() const { return guard; }
		bool                   has_behavior() const { return !behavior.empty(); }
		const Behavior&        get_behavior() const { return behavior; }
		bool                   has_propagation() const { return propagation != eventPropagationNone; }
		EventPropagation       get_propagation() const { return propagation; }
		String                 to_str() const;

		void                   update(const Behavior& behavior);
		void                   update(const Event& trigger, const Guard& guard, const Behavior& behavior,
									  EventPropagation propagation = eventPropagationNone);
		void                   clear();

	protected:
		std::ostream&          dump(std::ostream& os) const;
		friend std::ostream&   operator<<(std::ostream& os, const Action& a);
		
	private:
		ActionType             type;
		Event                  trigger;
		Guard                  guard;
		Behavior               behavior;
		EventPropagation       propagation;
	};

	std::ostream& operator<<(std::ostream& os, const Action& a);
	
// -----------------------------------------------------------------------------
// Region (only a state with several regions has them)
// -----------------------------------------------------------------------------
	class Region: public ElementCollection {
	public:
		Region(Element* parent, const ID& id, const Rect& r = Rect());
		Region(const Region& r);

		Element*                   copy(Element* parent) const override;

	protected:
		std::ostream&              dump(std::ostream& os) const override;
	};

// -----------------------------------------------------------------------------
// State
// -----------------------------------------------------------------------------
	class State: public ElementCollection {
	public:
		State(Element* parent, const ID& id, const Name& name,
			  const Rect& r = Rect(), const Rect& region = Rect(), const Color& color = Color());
		State(const State& s);

		void                       add_element(Element* e) override;
		void                       remove_element(const ID& id) override;
		
		bool                       is_simple_state() const { return get_type() == elementSimpleState; }
		bool                       is_composite_state() const { return get_type() == elementCompositeState; }

		bool                       has_region_geometry() const { return region_rect.valid; }
		const Rect&                get_region_geometry_rect() const { return region_rect; }
		/* the only region: dropped when the last child leaves, not used with several regions */
		void                       update_region_geometry_rect(const Rect& r) { region_rect = r; }

		/* several regions: the children are the regions only, the elements are inside them */
		bool                       has_regions() const;
		std::vector<const Region*> get_regions() const;
		std::vector<Region*>       get_regions();
		/* move the children and the region rect into the new region */
		void                       move_to_region(Region* region);

		bool                       is_collapsed() const { return collapsed; }
		void                       set_collapsed(bool flag) { collapsed = flag; }

		std::vector<const State*>  get_substates() const;
		std::vector<State*>        get_substates();

		bool                       has_actions() const { return !actions.empty(); }
		const std::vector<Action>& get_actions() const { return actions; }
		std::vector<Action>&       get_actions() { return actions; }
		void                       add_action(const Action& a);
		/* replace the actions in order; every action is checked as by add_action
		   first, so a refused list changes nothing; two entry (exit, do) activities
		   are joined into one on encode */
		void                       set_actions(const std::vector<Action>& list);
		void                       clear_actions() { actions.clear(); }
		void                       remove_action(size_t index);
		ActionsDiffFlags           compare_actions(const State& s) const;
		
		void                       clean_geometry() override;

		CyberiadaNode*             to_node() const override;
		Element*                   copy(Element* parent) const override;
		
	protected:
		std::ostream&              dump(std::ostream& os) const override;
		void                       update_state_type();

		bool                       collapsed;
		Rect                       region_rect;
		std::vector<Action>        actions;
	};

// -----------------------------------------------------------------------------
// Submachine state (a state referencing a nested machine; 8.1)
// -----------------------------------------------------------------------------
	class SubmachineState: public State {
	public:
		SubmachineState(Element* parent, const ID& id, const Name& name, const ID& reference,
						const Rect& r = Rect(), const Color& color = Color());
		SubmachineState(const SubmachineState& ss);

		bool                       is_submachine_state() const { return true; }
		const ID&                  get_submachine_reference() const { return reference; }
		void                       set_submachine_reference(const ID& ref) { reference = ref; }

		// keep the submachine type: only entry/exit points nest, no reclassification
		void                       add_element(Element* e) override;
		void                       remove_element(const ID& id) override;

		CyberiadaNode*             to_node() const override;
		Element*                   copy(Element* parent) const override;

	protected:
		std::ostream&              dump(std::ostream& os) const override;

	private:
		ID                         reference;
	};

// -----------------------------------------------------------------------------
// Transition
// -----------------------------------------------------------------------------
	class Transition: public Element {
	public:
		Transition(Element* parent, TransitionType ttype,
				   const ID& id, const ID& source, const ID& target, const Action& action,
				   const Polyline& pl = Polyline(), const Point& sp = Point(), const Point& tp = Point(),
				   const Point& label_point = Point(), const Rect& label_rect = Rect(), const Color& color = Color());
		Transition(const Transition& t);

		TransitionType         get_transition_type() const { return transition_type; }
		
		const ID&              source_element_id() const { return source_id; }
		const ID&              target_element_id() const { return target_id; }

		bool                   has_action() const { return (action.has_trigger() ||
														   action.has_guard() ||
														   action.has_behavior()); }
		const Action&          get_action() const { return action; }
		Action&                get_action() { return action; }
		ActionsDiffFlags       compare_actions(const Transition& t) const;
		
		bool                   has_geometry() const override { return (source_point.valid ||
																	   target_point.valid ||
																	   label_point.valid ||
																	   label_rect.valid ||
																	   has_polyline()); }
		bool                   has_point_geometry() const override { return false; }
		bool                   has_rect_geometry() const override { return false; }
		bool                   has_polyline() const { return !polyline.empty(); }
		bool                   has_geometry_source_point() const { return source_point.valid; }
		bool                   has_geometry_target_point() const { return target_point.valid; }
		bool                   has_geometry_label_point() const { return label_point.valid; }
		bool                   has_geometry_label_rect() const { return label_rect.valid; }
		const Polyline&        get_geometry_polyline() const { return polyline; }
		const Point&           get_source_point() const { return source_point; }
		const Point&           get_target_point() const { return target_point; }
		const Point&           get_label_point() const { return label_point; }
		const Rect&            get_label_rect() const { return label_rect; }
		Rect                   get_bound_rect(const Document& d) const override;
        void                   update(const Point& source, const Point& target);
        void                   update(const Polyline& pl);
        void                   update(const ID& source, const ID& target);
        // the label position; an invalid point clears it (auto-placement)
        void                   update_label(const Point& label_point);
        // the label box; an invalid rect clears it (auto-placement)
        void                   update_label(const Rect& label_rect);
        void                   clean_geometry() override;
		void                   round_geometry() override;
		
		bool                   has_color() const { return !color.empty(); }
		const Color&           get_color() const { return color; }
		void                   set_color(const Color& c) { color = c; }

		virtual CyberiadaEdge* to_edge() const;
		Element*       copy(Element* parent) const override;
		
	protected:
		std::ostream&  dump(std::ostream& os) const override;

	private:
		TransitionType         transition_type;
		ID                     source_id;
		ID                     target_id;
		Action                 action;
		Point                  source_point;
		Point                  target_point;
		Point                  label_point;
		Rect                   label_rect;
		Polyline               polyline;
		Color                  color;
	};

// -----------------------------------------------------------------------------
// State Machine
// -----------------------------------------------------------------------------
	typedef enum {
		smiIdentical = CYBERIADA_ISOMORPH_FLAG_IDENTICAL,
		smiEqual = CYBERIADA_ISOMORPH_FLAG_EQUAL,
		smiIsomorphic = CYBERIADA_ISOMORPH_FLAG_ISOMORPHIC,
		smiDiffStates = CYBERIADA_ISOMORPH_FLAG_DIFF_STATES,
		smiDiffInitial = CYBERIADA_ISOMORPH_FLAG_DIFF_INITIAL,
		smiDiffEdges = CYBERIADA_ISOMORPH_FLAG_DIFF_EDGES
	} SMIsomorphismTypes;
	typedef unsigned int SMIsomorphismResult;

	typedef enum {
		smiNodeDiffFlagID = CYBERIADA_NODE_DIFF_ID,
		smiNodeDiffFlagType = CYBERIADA_NODE_DIFF_TYPE,
		smiNodeDiffFlagTitle = CYBERIADA_NODE_DIFF_TITLE,
		smiNodeDiffFlagActions = CYBERIADA_NODE_DIFF_ACTIONS,
		smiNodeDiffFlagSMLink = CYBERIADA_NODE_DIFF_SM_LINK,
		smiNodeDiffFlagChildren = CYBERIADA_NODE_DIFF_CHILDREN,
		smiNodeDiffFlagEdges = CYBERIADA_NODE_DIFF_EDGES,
		smiEdgeDiffFlagID = CYBERIADA_EDGE_DIFF_ID,
		smiEdgeDiffFlagAction = CYBERIADA_EDGE_DIFF_ACTION
	} SMIsomorphismFlags;
	typedef unsigned int SMIsomorphismFlagsResult;

	// the revision diff of two revisions of a document (cyberiadaml_diff.h):
	// the elements paired by their verified ids, the ids of each pair
	typedef enum {
		diffAdded = CYBERIADA_DIFF_FLAG_ADDED,
		diffRemoved = CYBERIADA_DIFF_FLAG_REMOVED,
		diffType = CYBERIADA_DIFF_FLAG_TYPE,
		diffTitle = CYBERIADA_DIFF_FLAG_TITLE,
		diffActions = CYBERIADA_DIFF_FLAG_ACTIONS,
		diffParent = CYBERIADA_DIFF_FLAG_PARENT,
		diffLink = CYBERIADA_DIFF_FLAG_LINK,
		diffComment = CYBERIADA_DIFF_FLAG_COMMENT,
		diffColor = CYBERIADA_DIFF_FLAG_COLOR,
		diffGeometry = CYBERIADA_DIFF_FLAG_GEOMETRY,
		diffCollapsed = CYBERIADA_DIFF_FLAG_COLLAPSED,
		diffSource = CYBERIADA_DIFF_FLAG_SOURCE,
		diffTarget = CYBERIADA_DIFF_FLAG_TARGET,
		diffTrigger = CYBERIADA_DIFF_FLAG_TRIGGER,
		diffGuard = CYBERIADA_DIFF_FLAG_GUARD,
		diffBehavior = CYBERIADA_DIFF_FLAG_BEHAVIOR,
		diffPropagation = CYBERIADA_DIFF_FLAG_PROPAGATION,
		diffSubject = CYBERIADA_DIFF_FLAG_SUBJECT,
		diffMeta = CYBERIADA_DIFF_FLAG_META,
		diffElements = CYBERIADA_DIFF_FLAG_ELEMENTS,
		diffRecords = CYBERIADA_DIFF_FLAG_RECORDS          // the records of an architecture element
	} DiffFlag;
	typedef unsigned int DiffFlags;

	typedef enum {
		diffKindNode = 0,                  // a state, a pseudostate, a region, a comment
		diffKindTransition,
		diffKindCommentLink,               // the link of a comment to its subject
		diffKindConnection                 // a connection of an architecture
	} DiffElementKind;

	struct DiffOptions {
		DiffOptions(): geometry(false), comments(true), tolerance(CYBERIADA_DIFF_GEOMETRY_TOLERANCE) {}
		bool   geometry;                   // compare the geometry and the collapsed flag
		bool   comments;                   // compare the comments and their links
		double tolerance;                  // the largest coordinate difference counted as none
	};

	// a pair of elements, an added or a removed one: the ids of its sides,
	// empty for the side it is missing from
	struct ElementDiff {
		DiffElementKind  kind;
		ID               first;
		ID               second;
		ID               first_comment;    // a comment link: its comment
		ID               second_comment;
		DiffFlags        flags;            // 0 for an unchanged pair
		ActionsDiffFlags actions;          // the node actions (adiff*)
		bool             added() const { return (flags & diffAdded) != 0; }
		bool             removed() const { return (flags & diffRemoved) != 0; }
	};
	typedef std::vector<ElementDiff> ElementDiffList;

	// the nodes in the order of the second SM, the removed ones after them,
	// then the edges likewise
	struct StateMachineDiff {
		ID               first;            // empty for an added SM
		ID               second;           // empty for a removed SM
		DiffFlags        flags;
		ElementDiffList  elements;
		bool             changed() const { return flags != 0; }
	};

	struct MetaDiff {
		String           name;
		String           first;
		String           second;
		bool             in_first;         // the first document has the parameter
		bool             in_second;
	};

	struct DocumentDiff {
		DiffFlags                      flags;   // 0: no differences
		std::vector<MetaDiff>          meta;
		std::vector<StateMachineDiff>  machines;
		bool                           changed() const { return flags != 0; }
	};

	class StateMachine: public ElementCollection {
	public:
		StateMachine(Element* parent, const ID& id, const Name& name = "", const Rect& r = Rect());
		StateMachine(const StateMachine& sm);

		std::vector<const Comment*>    get_comments() const;
		std::vector<Comment*>          get_comments();
		std::vector<const Transition*> get_transitions() const;
		std::vector<Transition*>       get_transitions();

		SMIsomorphismResult            check_isomorphism(const StateMachine& sm,
														 bool ignore_comments = true, bool require_initial = false) const;
		SMIsomorphismResult            check_isomorphism_details(const StateMachine& sm,
																 bool ignore_comments = true, bool require_initial = false,
																 ID* new_initial = NULL,
																 std::vector<ID>* diff_nodes_first = NULL,
																 std::vector<ID>* diff_nodes_second = NULL,
																 std::vector<SMIsomorphismFlagsResult>* diff_nodes_flags = NULL,
																 std::vector<ID>* new_nodes = NULL,
																 std::vector<ID>* missing_nodes = NULL,
																 std::vector<ID>* diff_edges_first = NULL,
																 std::vector<ID>* diff_edges_second = NULL,
																 std::vector<SMIsomorphismFlagsResult>* diff_edges_flags = NULL,
																 std::vector<ID>* new_edges = NULL,
																 std::vector<ID>* missing_edges = NULL) const;
		// the revision diff from this SM to `sm`; the geometry compared needs the
		// documents of the same geometry format
		StateMachineDiff               diff(const StateMachine& sm) const;
		StateMachineDiff               diff(const StateMachine& sm, const DiffOptions& options) const;

		virtual Rect                   get_bound_rect(const Document& d) const;

		void                           from_sm(const CyberiadaSM* sm, Element** metainfo_element = NULL);
		CyberiadaSM*                   to_sm() const;
		using ElementCollection::to_node;
		CyberiadaNode*                 to_node(const Point& center) const;
		
		Element*                       copy(Element* parent) const override;
		
	protected:
		void                           import_edges(CyberiadaEdge* edges);
		void                           import_edge(CyberiadaEdge* e);
		void                           export_edges(CyberiadaEdge** edges, const CyberiadaSM* new_sm) const;

		std::ostream&                dump(std::ostream& os) const override;
	};

	typedef std::vector<StateMachine*>       StateMachineList;
	typedef std::vector<const StateMachine*> ConstStateMachineList;	

// -----------------------------------------------------------------------------
// Architecture documents (EXT-ARCH, the Cyberiada-GraphML-Architecture-1.0 dialect)
// -----------------------------------------------------------------------------

	// a name/ value record of an element, a level or a connection; a nameless
	// chunk of a draft keeps the empty name
	struct Record {
		String name;
		String value;
	};
	typedef std::vector<Record> Records;

	// the records in the document order, the names no library knows included
	class RecordHolder {
	public:
		const Records&         get_records() const { return records; }
		void                   set_records(const Records& r) { records = r; }
		bool                   has_record(const String& name) const;
		// NotFoundException for a missing name
		const String&          get_record(const String& name) const;
		// the value in place, or a new record appended
		void                   set_record(const String& name, const String& value);
		// NotFoundException for a missing name
		void                   remove_record(const String& name);

	protected:
		// the value or an empty string
		const String&          record_value(const String& name) const;
		std::ostream&          dump_records(std::ostream& os) const;

		Records                records;
	};

	// a port of an element: a point on its border, named by its pin
	class Port: public Vertex {
	public:
		Port(Element* parent, const ID& id, const Point& p = Point(), const Color& color = Color());
		Port(Element* parent, const ID& id, const Name& name, const Point& p = Point(),
			 const Color& color = Color());

		Element*               copy(Element* parent) const override;
	};

	// a junction joining the connections into one net
	class Junction: public Vertex {
	public:
		Junction(Element* parent, const ID& id, const Point& p = Point(), const Color& color = Color());
		Junction(Element* parent, const ID& id, const Name& name, const Point& p = Point(),
				 const Color& color = Color());

		Element*               copy(Element* parent) const override;
	};

	// an element: the name is its id in the code, type/ is the first record
	class ArchElement: public ElementCollection, public RecordHolder {
	public:
		ArchElement(Element* parent, const ID& id, const Name& name,
					const Rect& r = Rect(), const Color& color = Color());
		ArchElement(const ArchElement& e);

		// type/, name/ (the human name) and run/ (the program of a board), empty if absent
		const String&          get_element_type() const { return record_value(CYBERIADA_ARCH_RECORD_TYPE); }
		const String&          get_title() const { return record_value(CYBERIADA_ARCH_RECORD_NAME); }
		const String&          get_run() const { return record_value(CYBERIADA_ARCH_RECORD_RUN); }

		std::vector<const Port*> get_ports() const;
		std::vector<Port*>     get_ports();

		CyberiadaNode*         to_node() const override;
		Element*               copy(Element* parent) const override;

	protected:
		std::ostream&          dump(std::ostream& os) const override;
	};

	// a level: level/ (its kind) is the first record, time/ its time scale
	class Level: public ElementCollection, public RecordHolder {
	public:
		Level(Element* parent, const ID& id, const Name& name,
			  const Rect& r = Rect(), const Color& color = Color());
		Level(const Level& l);

		// level/ and time/, empty if absent
		const String&          get_level_kind() const { return record_value(CYBERIADA_ARCH_RECORD_LEVEL); }
		const String&          get_time() const { return record_value(CYBERIADA_ARCH_RECORD_TIME); }

		CyberiadaNode*         to_node() const override;
		Element*               copy(Element* parent) const override;

	protected:
		std::ostream&          dump(std::ostream& os) const override;
	};

	// a connection of two ports or junctions, with the geometry of a transition
	class Connection: public Element, public RecordHolder {
	public:
		Connection(Element* parent, const ID& id, const ID& source, const ID& target,
				   const Polyline& pl = Polyline(), const Point& sp = Point(), const Point& tp = Point(),
				   const Point& label_point = Point(), const Rect& label_rect = Rect(),
				   const Color& color = Color());

		const ID&              source_element_id() const { return source_id; }
		const ID&              target_element_id() const { return target_id; }
		// label/, empty if absent
		const String&          get_label() const { return record_value(CYBERIADA_ARCH_RECORD_LABEL); }

		bool                   has_geometry() const override { return (source_point.valid ||
																	   target_point.valid ||
																	   label_point.valid ||
																	   label_rect.valid ||
																	   has_polyline()); }
		bool                   has_point_geometry() const override { return false; }
		bool                   has_rect_geometry() const override { return false; }
		bool                   has_polyline() const { return !polyline.empty(); }
		bool                   has_geometry_source_point() const { return source_point.valid; }
		bool                   has_geometry_target_point() const { return target_point.valid; }
		bool                   has_geometry_label_point() const { return label_point.valid; }
		bool                   has_geometry_label_rect() const { return label_rect.valid; }
		const Polyline&        get_geometry_polyline() const { return polyline; }
		const Point&           get_source_point() const { return source_point; }
		const Point&           get_target_point() const { return target_point; }
		const Point&           get_label_point() const { return label_point; }
		const Rect&            get_label_rect() const { return label_rect; }
		Rect                   get_bound_rect(const Document& d) const override;
		void                   update(const Point& source, const Point& target);
		void                   update(const Polyline& pl);
		void                   update(const ID& source, const ID& target);
		// the label position or box; an invalid one clears it (auto-placement)
		void                   update_label(const Point& label_point);
		void                   update_label(const Rect& label_rect);
		void                   clean_geometry() override;
		void                   round_geometry() override;

		bool                   has_color() const { return !color.empty(); }
		const Color&           get_color() const { return color; }
		void                   set_color(const Color& c) { color = c; }

		CyberiadaEdge*         to_edge() const;
		Element*               copy(Element* parent) const override;

	protected:
		std::ostream&          dump(std::ostream& os) const override;

	private:
		ID                     source_id;
		ID                     target_id;
		Point                  source_point;
		Point                  target_point;
		Point                  label_point;
		Rect                   label_rect;
		Polyline               polyline;
		Color                  color;
	};

	// the implicit root of an architecture: the elements, junctions, levels and
	// comments in the document order, then the connections
	class Architecture: public ElementCollection {
	public:
		Architecture(Element* parent, const ID& id, const Name& name = "", const Rect& r = Rect());
		Architecture(const Architecture& a);

		std::vector<const Comment*>    get_comments() const;
		std::vector<Comment*>          get_comments();
		std::vector<const Connection*> get_connections() const;
		std::vector<Connection*>       get_connections();

		Rect                           get_bound_rect(const Document& d) const override;

		void                           from_sm(const CyberiadaSM* sm, Element** metainfo_element = NULL);
		CyberiadaSM*                   to_sm() const;

		Element*                       copy(Element* parent) const override;

	protected:
		void                           import_edges(CyberiadaEdge* edges);
		std::ostream&                  dump(std::ostream& os) const override;
	};

	// an EXT-ARCH violation of an architecture document
	struct ArchFinding {
		String requirement;   // the testing spec row, "CGML-ARCH-5.1-1"
		String rule;          // the dialect rule, "ARCH-5"
		ID     element;       // the node or the edge, empty for the document
		String message;
	};
	typedef std::vector<ArchFinding> ArchFindingList;

// -----------------------------------------------------------------------------
// Cyberiada-GraphML document
// -----------------------------------------------------------------------------
	
	// the default action execution order of the document (6.9)
	typedef enum {
		transitionOrderNone = 0,                                      // the parameter is absent: action first
		transitionOrderAction = 1,
		transitionOrderExit = 2
	} DocumentTransitionOrder;

	// the default event handling order of the document (6.9)
	typedef enum {
		docEventPropagationNone = 0,                                  // the parameter is absent: block events
		docEventPropagationBlock = 1,
		docEventPropagationPropagate = 2
	} DocumentEventPropagation;

	// the geometry format declared by the document (7.1)
	typedef enum {
		geometryDeclarationAbsent = 0,                                // the parameter is absent
		geometryDeclarationNone = 1,                                  // the document carries no geometry
		geometryDeclarationShort = 2,                                 // the base format: the rect size may be omitted
		geometryDeclarationFull = 3                                   // the extended format: the rect size is exact
	} DocumentGeometryDeclaration;

	struct DocumentMetainformation {
		String                                 standard_version;      // PRIMS standard version
		DocumentTransitionOrder                transition_order;      // the action execution order
		DocumentEventPropagation               event_propagation;     // the event handling order
		std::vector<std::pair<String, String>> strings;

		const String&                          get_string(const String& name) const;
		void                                   set_string(const String& name, const String& value);
		void                                   remove_string(const String& name);

		DocumentGeometryDeclaration            get_geometry() const;
		void                                   set_geometry(DocumentGeometryDeclaration g);
		/* regionGeometry/ stored: the region rects are the frames of the
		   nested elements as drawn (an editor that stores its regions) */
		bool                                   regions_stored() const;
		void                                   set_regions_stored(bool stored);

	private:
		static String                          empty_string;
	};

	// Colour access through a base Element*, dispatched to the subclass that
	// stores the colour. Elements without a colour attribute return no colour
	// and reject a set.
	// an informal or formal comment; comments are drawn but do not count toward a
	// state machine's border, so they may sit outside it (like the meta node)
	inline bool element_is_comment(const Element* e) {
		return e && (e->get_type() == elementComment || e->get_type() == elementFormalComment);
	}

	inline bool element_has_color(const Element* e) {
		if (!e) return false;
		switch (e->get_type()) {
		case elementComment: case elementFormalComment:
			return static_cast<const Comment*>(e)->has_color();
		case elementChoice:
			return static_cast<const ChoicePseudostate*>(e)->has_color();
		case elementInitial: case elementFinal: case elementTerminate:
		case elementShallowHistory: case elementDeepHistory:
		case elementEntryPoint: case elementExitPoint:
		case elementPort: case elementJunction:
			return static_cast<const Vertex*>(e)->has_color();
		case elementTransition:
			return static_cast<const Transition*>(e)->has_color();
		case elementConnection:
			return static_cast<const Connection*>(e)->has_color();
		case elementSM: case elementSimpleState: case elementCompositeState:
		case elementSubmachineState:
		case elementArchitecture: case elementArchElement: case elementLevel:
			return static_cast<const ElementCollection*>(e)->has_color();
		default:
			return false;
		}
	}

	inline Color element_get_color(const Element* e) {
		if (!element_has_color(e)) return Color();
		switch (e->get_type()) {
		case elementComment: case elementFormalComment:
			return static_cast<const Comment*>(e)->get_color();
		case elementChoice:
			return static_cast<const ChoicePseudostate*>(e)->get_color();
		case elementInitial: case elementFinal: case elementTerminate:
		case elementShallowHistory: case elementDeepHistory:
		case elementEntryPoint: case elementExitPoint:
		case elementPort: case elementJunction:
			return static_cast<const Vertex*>(e)->get_color();
		case elementTransition:
			return static_cast<const Transition*>(e)->get_color();
		case elementConnection:
			return static_cast<const Connection*>(e)->get_color();
		default:
			return static_cast<const ElementCollection*>(e)->get_color();
		}
	}

	inline bool element_set_color(Element* e, const Color& c) {
		if (!e) return false;
		switch (e->get_type()) {
		case elementComment: case elementFormalComment:
			static_cast<Comment*>(e)->set_color(c); return true;
		case elementChoice:
			static_cast<ChoicePseudostate*>(e)->set_color(c); return true;
		case elementInitial: case elementFinal: case elementTerminate:
		case elementShallowHistory: case elementDeepHistory:
		case elementEntryPoint: case elementExitPoint:
		case elementPort: case elementJunction:
			static_cast<Vertex*>(e)->set_color(c); return true;
		case elementTransition:
			static_cast<Transition*>(e)->set_color(c); return true;
		case elementConnection:
			static_cast<Connection*>(e)->set_color(c); return true;
		case elementSM: case elementSimpleState: case elementCompositeState:
		case elementSubmachineState:
		case elementArchitecture: case elementArchElement: case elementLevel:
			static_cast<ElementCollection*>(e)->set_color(c); return true;
		default:
			return false;
		}
	}

	// an EXT-FA violation of a finite automaton document
	struct FAFinding {
		String requirement;   // the testing spec row, "CGML-FA-3.4-1"
		ID     element;       // the node or transition, empty for the document
		String message;
		bool   foreign;       // a construct outside the FA element set, not a draft fault
	};
	typedef std::vector<FAFinding> FAFindingList;

	// a broken constraint of the PRIMS standard (PNST 984)
	struct SMFinding {
		String clause;        // the clause of the standard, "7.6.5"
		ID     element;       // the node or transition, empty for the document
		String message;
	};
	typedef std::vector<SMFinding> SMFindingList;

	class Document: public ElementCollection {
	public: 
		Document(DocumentGeometryFormat format = geometryFormatNone);
		Document(const Document& d);

		void                           reset(DocumentGeometryFormat format = geometryFormatNone);
		StateMachine*                  new_state_machine(const String& sm_name, const Rect& r = Rect());
		StateMachine*                  new_state_machine(const ID& id, const String& sm_name, const Rect& r = Rect());
		State*                         new_state(ElementCollection* parent, const String& state_name, 
												 const Action& a = Action(), const Rect& r = Rect(),
												 const Rect& region = Rect(), const Color& color = Color());
		State*                         new_state(ElementCollection* parent, const ID& id, const String& state_name,
												 const Action& a = Action(), const Rect& r = Rect(),
												 const Rect& region = Rect(), const Color& color = Color());
		// another region of the state; the children of a state without regions are moved
		// into a region of their own first
		Region*                        new_region(State* state, const Rect& r = Rect());
		Region*                        new_region(State* state, const ID& id, const Rect& r = Rect());
		InitialPseudostate*            new_initial(ElementCollection* parent, const Point& p = Point(), const Color& color = Color());
		InitialPseudostate*            new_initial(ElementCollection* parent, const Name& name, const Point& p = Point(), const Color& color = Color());
		InitialPseudostate*            new_initial(ElementCollection* parent, const ID& id, const Name& name, const Point& p = Point(), const Color& color = Color());
		FinalState*                    new_final(ElementCollection* parent, const Point& point = Point(), const Color& color = Color());
		FinalState*                    new_final(ElementCollection* parent, const Name& name, const Point& point = Point(), const Color& color = Color());
		FinalState*                    new_final(ElementCollection* parent, const ID& id, const Name& name, const Point& point = Point(), const Color& color = Color());
		ChoicePseudostate*             new_choice(ElementCollection* parent,
												  const Rect& r = Rect(), const Color& color = Color());
		ChoicePseudostate*             new_choice(ElementCollection* parent, const Name& name,
												  const Rect& r = Rect(), const Color& color = Color());
		ChoicePseudostate*             new_choice(ElementCollection* parent, const ID& id, const Name& name,
												  const Rect& r = Rect(), const Color& color = Color());
		TerminatePseudostate*          new_terminate(ElementCollection* parent, const Point& p = Point(), const Color& color = Color());
		TerminatePseudostate*          new_terminate(ElementCollection* parent, const Name& name, const Point& p = Point(), const Color& color = Color());
		TerminatePseudostate*          new_terminate(ElementCollection* parent, const ID& id, const Name& name, const Point& p = Point(), const Color& color = Color());
		HistoryPseudostate*            new_shallow_history(ElementCollection* parent, const Point& p = Point(), const Color& color = Color());
		HistoryPseudostate*            new_shallow_history(ElementCollection* parent, const Name& name, const Point& p = Point(), const Color& color = Color());
		HistoryPseudostate*            new_shallow_history(ElementCollection* parent, const ID& id, const Name& name, const Point& p = Point(), const Color& color = Color());
		HistoryPseudostate*            new_deep_history(ElementCollection* parent, const Point& p = Point(), const Color& color = Color());
		HistoryPseudostate*            new_deep_history(ElementCollection* parent, const Name& name, const Point& p = Point(), const Color& color = Color());
		HistoryPseudostate*            new_deep_history(ElementCollection* parent, const ID& id, const Name& name, const Point& p = Point(), const Color& color = Color());
		SubmachineState*               new_submachine_state(ElementCollection* parent, const ID& reference, const Name& name = Name(), const Rect& r = Rect(), const Color& color = Color());
		SubmachineState*               new_submachine_state(ElementCollection* parent, const ID& id, const ID& reference, const Name& name, const Rect& r = Rect(), const Color& color = Color());
		ConnectionPoint*               new_entry(ElementCollection* parent, const Point& p = Point(), const Color& color = Color());
		ConnectionPoint*               new_entry(ElementCollection* parent, const Name& name, const Point& p = Point(), const Color& color = Color());
		ConnectionPoint*               new_entry(ElementCollection* parent, const ID& id, const Name& name, const Point& p = Point(), const Color& color = Color());
		ConnectionPoint*               new_exit(ElementCollection* parent, const Point& p = Point(), const Color& color = Color());
		ConnectionPoint*               new_exit(ElementCollection* parent, const Name& name, const Point& p = Point(), const Color& color = Color());
		ConnectionPoint*               new_exit(ElementCollection* parent, const ID& id, const Name& name, const Point& p = Point(), const Color& color = Color());
		Transition*                    new_transition(StateMachine* sm, TransitionType ttype, Element* source, Element* target,
													  const Action& action, const Polyline& pl = Polyline(),
													  const Point& sp = Point(), const Point& tp = Point(),
													  const Point& label_point = Point(), const Rect& label_rect = Rect(),
													  const Color& color = Color());
		Transition*                    new_transition(StateMachine* sm, TransitionType ttype, const ID& id, Element* source, Element* target,
													  const Action& action, const Polyline& pl = Polyline(),
													  const Point& sp = Point(), const Point& tp = Point(),
													  const Point& label_point = Point(), const Rect& label_rect = Rect(),
													  const Color& color = Color());
		Comment*                       new_comment(ElementCollection* parent, const String& body,
												   const Rect& rect = Rect(), const Color& color = Color(),
												   const String& markup = String());
		Comment*                       new_comment(ElementCollection* parent, const String& name, const String& body,
												   const Rect& rect = Rect(), const Color& color = Color(),
												   const String& markup = String());
		Comment*                       new_comment(ElementCollection* parent, const ID& id, const String& name, const String& body,
												   const Rect& rect = Rect(), const Color& color = Color(),
												   const String& markup = String());
		Comment*                       new_formal_comment(ElementCollection* parent, const String& body,
														  const Rect& rect = Rect(), const Color& color = Color(),
														  const String& markup = String());
		Comment*                       new_formal_comment(ElementCollection* parent, const String& name, const String& body,
														  const Rect& rect = Rect(), const Color& color = Color(),
														  const String& markup = String());
		Comment*                       new_formal_comment(ElementCollection* parent, const ID& id, const String& name, const String& body,
														  const Rect& rect = Rect(), const Color& color = Color(),
														  const String& markup = String());
		const CommentSubject&          add_comment_to_element(Comment* comment, Element* element,
															  const Point& source = Point(), const Point& target = Point(),
															  const Polyline& pl = Polyline());
		const CommentSubject&          add_comment_to_element(Comment* comment, Element* element, const ID& id,
															  const Point& source = Point(), const Point& target = Point(),
															  const Polyline& pl = Polyline());
		const CommentSubject&          add_comment_to_element_name(Comment* comment, Element* element, const String& fragment,
																   const Point& source = Point(), const Point& target = Point(),
																   const Polyline& pl = Polyline());
		const CommentSubject&          add_comment_to_element_name(Comment* comment, Element* element, const String& fragment, const ID& id,
																   const Point& source = Point(), const Point& target = Point(),
																   const Polyline& pl = Polyline());
		const CommentSubject&          add_comment_to_element_body(Comment* comment, Element* element, const String& fragment,
																   const Point& source = Point(), const Point& target = Point(),
																   const Polyline& pl = Polyline());
		const CommentSubject&          add_comment_to_element_body(Comment* comment, Element* element, const String& fragment, const ID& id,
																   const Point& source = Point(), const Point& target = Point(),
																   const Polyline& pl = Polyline());
		// subject index of the comment points at a new element, type or fragment; a new
		// target gets a new id and drops the target point, the order stays
		const CommentSubject&          update_comment_subject(Comment* comment, size_t index, Element* element,
															  CommentSubjectType subject_type = commentSubjectElement,
															  const String& fragment = String());
		void                           update_metainfo_element();
		bool                           update_metainfo_from_comment(const String& new_body);

		// the architecture documents (EXT-ARCH): an empty architecture with its CGML_META;
		// an empty platform: an architecture of other systems
		void                           reset_architecture(const Name& name, const String& platform);
		// the parent of an element or a junction is the architecture or a level; the id
		// is the element name, the type its first record
		ArchElement*                   new_arch_element(ElementCollection* parent, const Name& id,
														const String& type, const Rect& r = Rect(),
														const Color& color = Color());
		// the port id is <element id>:<name>
		Port*                          new_port(ArchElement* element, const Name& name,
												const Point& p = Point());
		Junction*                      new_junction(ElementCollection* parent, const Point& p = Point());
		Level*                         new_level(Architecture* arch, const Name& name, const String& kind,
												 const Rect& r = Rect());
		// the ends are ports or junctions
		Connection*                    new_connection(Architecture* arch, Element* source, Element* target,
													  const Polyline& pl = Polyline(),
													  const Point& sp = Point(), const Point& tp = Point());
		
		void                           decode(const String& buffer,
											  DocumentFormat& format,
											  String& format_str,
											  DocumentGeometryFormat gf = geometryFormatQt,
											  bool reconstruct = false,
											  bool reconstruct_sm = false,
											  bool skip_empty_events = false,
											  bool simplify_ids = false,
											  bool skip_meta_format = false,
											  bool strict = false);
		// architecture: read an architecture document too (an overload for the ABI)
		void                           decode(const String& buffer,
											  DocumentFormat& format,
											  String& format_str,
											  DocumentGeometryFormat gf,
											  bool reconstruct,
											  bool reconstruct_sm,
											  bool skip_empty_events,
											  bool simplify_ids,
											  bool skip_meta_format,
											  bool strict,
											  bool architecture);
		void                           encode(String& buffer,
											  DocumentFormat f = formatCyberiada10,
											  bool round = false,
											  bool skip_geometry = false,
											  bool check_initial = false,
											  bool strict_actions = false,
											  bool skip_empty_behavior = false) const;

		// the text notation CyberiadaML-Text (experimental): the names and the behavior without
		// the ids and the geometry; skip_meta leaves out the format line and the metainformation
		String                         encode_text(bool skip_meta = false) const;
		// the element by its text notation reference: "Moving::Up", "Idle CALL -> Up";
		// NotFoundException, AmbiguousReferenceException, ParametersException for a bad syntax
		const Element*                 find_element_by_reference(const String& reference) const;
		Element*                       find_element_by_reference(const String& reference);
		// the reference the element is found by: the full path, without the only state machine
		String                         reference_to_element(const Element* element) const;

		void                           set_name(const Name& name) override;
		const DocumentMetainformation& meta() const { return metainfo; }
		DocumentMetainformation&       meta() { return metainfo; }
		const Comment*                 get_meta_element() const { return metainfo_element; }
		// the EXT-FA extension: the metainformation parameter type/ fa and the
		// top-level FA_INPUT[_RE] / FA_OUTPUT[_RE] alphabet comments
		bool                           is_fa() const;
		bool                           has_input_alphabet() const { return get_input_alphabet() != NULL; }
		const Comment*                 get_input_alphabet() const;
		bool                           has_output_alphabet() const { return get_output_alphabet() != NULL; }
		const Comment*                 get_output_alphabet() const;
		// every EXT-FA violation of a type/ fa document, whatever the strictness it was read
		// with; empty for a compliant automaton and for another document
		FAFindingList                  check_fa() const;
		// the broken constraints of the PRIMS standard (PNST 984), no reader refuses them;
		// empty for an architecture
		SMFindingList                  check_sm() const;
		// the EXT-ARCH extension: a document of the architecture dialect
		bool                           is_architecture() const;
		const Architecture*            get_architecture() const;
		Architecture*                  get_architecture();
		// every EXT-ARCH violation of an architecture, whatever the strictness it was read
		// with; empty for a compliant architecture and for a state machine document
		ArchFindingList                check_arch() const;
		// the revision diff from this document to `d`; with the geometry option
		// both are compared in the Cyberiada 1.0 coordinates (left-top)
		DocumentDiff                   diff(const Document& d) const;
		DocumentDiff                   diff(const Document& d, const DiffOptions& options) const;
		DocumentGeometryFormat         get_geometry_format() const { return geometry_format; }
		// declare the geometry format without converting coordinates: for a
		// document that gains its first geometry (a border on a frameless one)
		void                           set_geometry(DocumentGeometryFormat format);

		ConstStateMachineList          get_state_machines() const;
		StateMachineList               get_state_machines();
		const StateMachine*            get_parent_sm(const Element* element) const;
		StateMachine*                  get_parent_sm(const Element* element);

		bool                           has_geometry() const override { return geometry_format != geometryFormatNone; }
		Rect                           get_bound_rect() const;
		Rect                           get_bound_rect(const Document& d) const override;
		bool                           check_geometry() const;
		void                           convert_geometry(DocumentGeometryFormat geom_format);
		/* the layouts with the polylines, or routed as `routing` says (the
		   one-argument calls stay for the ABI) */
		void                           reconstruct_geometry(bool reconstruct_sm);
		void                           reconstruct_geometry(bool reconstruct_sm, LayoutRouting routing);
		void                           update_geometry(bool reconstruct_sm);
		void                           update_geometry(bool reconstruct_sm, LayoutRouting routing);
		/* the layout anew, seeded by the existing geometry: its bands, order,
		   directions and minimum sizes */
		void                           arrange_geometry(bool reconstruct_sm);
		void                           arrange_geometry(bool reconstruct_sm, LayoutRouting routing);
		void                           clean_geometry() override;
		
		Element*                       copy(Element* parent) const override;
		
	protected:
		std::ostream&                  dump(std::ostream& os) const override;
		void                           update_from_document(DocumentGeometryFormat gf,
															CyberiadaDocument* doc);
		void                           to_document(CyberiadaDocument* doc) const;
		
	private:
		ID                             generate_sm_id() const;
		ID                             generate_vertex_id(const Element* parent) const;
		ID                             generate_region_id(const State* state, const ID& reserved = ID()) const;
		ID                             generate_transition_id(const String& source_id, const String& target_id) const;
		ID                             generate_subject_id(const Comment* comment, const String& target_id) const;
		CyberiadaMetainformation*      export_meta() const;

		void                           check_nonempty_string(const String& s) const;
		void                           check_parent_element(const Element* parent) const;
		void                           check_arch_parent(const Element* parent) const;
		void                           check_connection_end(const Element* element) const;
		void                           check_id_uniqueness(const ID& id) const;
		void                           check_single_initial(const ElementCollection* parent) const;
		void                           check_single_history(const ElementCollection* parent, ElementType history_type) const;
		void                           check_transition_source(const Element* element) const;
		void                           check_transition_target(const Element* element) const;
		void                           check_comment_subject_element(const Element* element) const;
		void                           check_transition_action(const Action& action) const;
		void                           check_geometry_update(const Rect& r);
		void                           check_geometry_update(const Point& p);
		void                           check_geometry_update(const Polyline& pl);

		DocumentGeometryFormat         geometry_format;
		DocumentMetainformation        metainfo;
		Comment*                       metainfo_element;
		// always zero for the Qt format: the top-level coordinates of a
		// state machine without a rect are global, so the content is not
		// re-centred on the origin any more (kept for compatibility)
		Point                          center_point;
	};

	class LocalDocument: public Document {
	public: 
		LocalDocument();
		LocalDocument(const Document& d, const String& part, DocumentFormat f = formatCyberiada10);
		LocalDocument(const LocalDocument& ld);

		void                           reset();
		// the paths are UTF-8 on every platform, Windows included
		void                           open(const String& path,
											DocumentFormat f = formatDetect,
											DocumentGeometryFormat gf = geometryFormatQt,
											bool reconstruct = false,
											bool reconstruct_sm = false,
											bool skip_empty_events = false,
											bool simplify_ids = false,
											bool skip_meta_format = false,
											bool strict = false);
		// architecture: read an architecture document too (an overload for the ABI)
		void                           open(const String& path,
											DocumentFormat f,
											DocumentGeometryFormat gf,
											bool reconstruct,
											bool reconstruct_sm,
											bool skip_empty_events,
											bool simplify_ids,
											bool skip_meta_format,
											bool strict,
											bool architecture);
		void                           save(bool round = false,
											bool skip_geometry = false,
											bool check_initial = false,
											bool strict_actions = false,
											bool skip_empty_behavior = false);
		void                           save_as(const String& path,
											   DocumentFormat f,
											   bool round = false,
											   bool skip_geometry = false,
											   bool check_initial = false,
											   bool strict_actions = false,
											   bool skip_empty_behavior = false);

		DocumentFormat                 get_file_format() const { return file_format; }
		String                         get_file_format_str() const;
		String                         get_file_path() const { return file_path; }
		// the file identity without a write: a document decoded from memory
		// keeps the file it came from
		void                           set_file(const String& path, DocumentFormat f);

		Element*                       copy(Element* parent) const override;
		
	protected:
		std::ostream&                  dump(std::ostream& os) const override;
		
	private:
		String                         file_path;
		DocumentFormat                 file_format;
		String                         file_format_str;
	};

// -----------------------------------------------------------------------------
// Library lifecycle
// -----------------------------------------------------------------------------

	// Cleanup the global library state. Optional; call once at the process
	// exit, after all threads finished using the library.
	void cleanup_library();

// -----------------------------------------------------------------------------
// Exceptions
// -----------------------------------------------------------------------------
	class Exception: public std::exception {
	public:
		Exception(const String& msg = "", const String& error = "Generic Error"):
			message(error + ": " + msg) {}

		String        str() const { return message; }
		const char*   what() const noexcept override { return message.c_str(); }

	private:
		String        message;
	};
// -----------------------------------------------------------------------------
	class FileException: public Exception {
	public:
		FileException(const String& msg = "", const String& e = "File Exception"):
			Exception(msg, e) {}
	};
// -----------------------------------------------------------------------------
	class FormatException: public Exception {
	public:
		FormatException(const String& msg = "", const String& e = "Format Exception"):
			Exception(msg, e) {}
	};
// -----------------------------------------------------------------------------
	class XMLException: public FormatException {
	public:
		XMLException(const String& msg = "", const String& e = "XML Exception"):
			FormatException(msg, e) {}
	};
// -----------------------------------------------------------------------------
	class CybMLException: public FormatException {
	public:
		CybMLException(const String& msg = "", const String& e = "CyberiadaML Exception"):
			FormatException(msg, e) {}
	};
// -----------------------------------------------------------------------------
	class ActionException: public CybMLException {
	public:
		ActionException(const String& msg = "", const String& e = "Action Exception"):
			CybMLException(msg, e) {}
	};
// -----------------------------------------------------------------------------
	class MetainformationException: public FormatException {
	public:
		MetainformationException(const String& msg = "", const String& e = "Metainfo Exception"):
			FormatException(msg, e) {}
	};
// -----------------------------------------------------------------------------
	// a finite automaton document (type/ fa) breaking the EXT-FA rules, read or written
	// in the strict mode
	class FAException: public FormatException {
	public:
		FAException(const String& msg = "", const String& e = "FA Exception"):
			FormatException(msg, e) {}
	};
// -----------------------------------------------------------------------------
	// an architecture document breaking the EXT-ARCH rules, read in the strict mode
	class ArchException: public FormatException {
	public:
		ArchException(const String& msg = "", const String& e = "Architecture Exception"):
			FormatException(msg, e) {}
	};
// -----------------------------------------------------------------------------
	class ParametersException: public Exception {
	public:
		ParametersException(const String& msg = "", const String& e = "Parameters Exception"):
			Exception(msg, e) {}
	};
// -----------------------------------------------------------------------------
	class NotFoundException: public ParametersException {
	public:
		NotFoundException(const String& msg = "", const String& e = "Not Found Exception"):
			ParametersException(msg, e) {}
	};
// -----------------------------------------------------------------------------
	class AmbiguousReferenceException: public ParametersException {
	public:
		AmbiguousReferenceException(const String& msg = "", const String& e = "Ambiguous Reference Exception"):
			ParametersException(msg, e) {}
	};
// -----------------------------------------------------------------------------
	class AssertException: public Exception {
	public:
		AssertException(const String& msg, const String& e = "Assert Exception"):
			Exception(msg, e) {}
	};
// -----------------------------------------------------------------------------
	class NotImplementedException: public Exception {
	public:
		NotImplementedException(const String& msg, const String& e = "Not Implemented Exception"):
			Exception(msg, e) {}
	};
// -----------------------------------------------------------------------------

}

#endif
