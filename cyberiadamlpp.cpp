/* -----------------------------------------------------------------------------
 * The Cyberiada GraphML library implemention
 *
 * The C++ library implementation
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

#include <algorithm>
#include <sstream>
#include <cstdio>
#include <iostream>
#include <cmath>
#ifdef _WIN32
#include <codecvt>
#include <locale>
#include <stdexcept>
#endif
#include "cyberiadamlpp.h"

#define CYB_CHECK_RESULT(r) this->check_cyberiada_error((r), std::string(__FILE__) + ":" + std::to_string(__LINE__))

#ifdef __DEBUG__
#define CYB_ASSERT(q)   if (!(q)) {										\
                            std::cerr << "ASSERT FAILED AT " << __FILE__ << ":" << __LINE__ << std::endl; \
                            throw AssertException(std::string(__FILE__) + ":" + std::to_string(__LINE__)); \
	                    }
#define CYB_ASSERT2(q, msg)  if (!(q)) {									\
		                         std::cerr << "ASSERT FAILED AT " << __FILE__ << ":" << __LINE__ << ":" << (msg) << std::endl; \
							     throw AssertException(std::string(__FILE__) + ":" + std::to_string(__LINE__) + ":" + std::string(msg)); \
	                         }
#else
#define CYB_ASSERT(q)   if (!(q)) {										\
                            throw AssertException(std::string(__FILE__) + ":" + std::to_string(__LINE__)); \
	                    }
#define CYB_ASSERT2(q, msg)  if (!(q)) {									\
							     throw AssertException(std::string(__FILE__) + ":" + std::to_string(__LINE__) + ":" + std::string(msg)); \
	                         }
#endif
#define EQUAL_DIFF  0.001

namespace Cyberiada {

	static const String STANDARD_VERSION = "1.0";	
	static const String DEFAULT_GRAPHML_FORMAT = "Cyberiada-GraphML-1.0";
	static const String CYBERIADA_GRAPHML_FORMAT_PREFIX = "Cyberiada-GraphML-";
	static const String DEFAULT_YED_FORMAT = "yEd Berloga";
	static const String DEFAULT_YED_FORMAT_OSTRANNA = "yEd Ostranna";
	static const String DEFAULT_YED_FORMAT_BERLOGA16 = "yEd Berloga-1.6";
	static const String DEFAULT_LAPKI_FORMAT = "Cyberiada-GraphML-Lapki";
	static const String META_NODE_NAME = "CGML_META";
	static const String META_NODE_ID = "nMeta";
	static const String ARCH_ROOT_ID = "G";            // the root graph of a new architecture
	static const String PORT_ID_SEPARATOR = ":";       // <element id>:<port name>
	static const String VERTEX_ID_PREFIX = "n";
	static const String SM_ID_PREFIX = "G";
	static const String TRANTISION_ID_SEP = "-";
	static const String REGION_ID_SEP = "-";
	static const String TRANTISION_ID_NUM_SEP = "#"; 
	static const std::string tab = "\t";
    static DocumentGeometryFormat DEFAULT_REAL_GEOMETRY_FORMAT = geometryFormatQt;
}
	
using namespace Cyberiada;

// -----------------------------------------------------------------------------
// Element
// -----------------------------------------------------------------------------	

Element::Element(Element* _parent, ElementType _type, const ID& _id):
	type(_type), id(_id), name_is_set(false), formal_name_is_set(false), parent(_parent)
{
}

Element::Element(Element* _parent, ElementType _type, const ID& _id, const Name& _name):
	type(_type), id(_id), formal_name_is_set(false), parent(_parent)
{
	set_name(_name);
}

Element::Element(const Element& e):
	type(e.type), id(e.id), name(e.name), name_is_set(e.name_is_set),
	formal_name(e.formal_name), formal_name_is_set(e.formal_name_is_set), parent(e.parent)
{
}

int Element::index() const
{
	if (parent) {
		const ElementCollection* collection = static_cast<const ElementCollection*>(parent);
		CYB_ASSERT(collection);
		return collection->element_index(this);
	} else {
		return 0;
	}
}

void Element::set_name(const Name& n)
{
	name = n;
	name_is_set = true;
}

void Element::set_formal_name(const Name& n)
{
	formal_name = n;
	formal_name_is_set = true;
	if (!has_name()) {
		set_name(formal_name);
	}
}

void Element::set_id(const ID& _id)
{
	id = _id;
}

bool Element::has_qualified_name() const
{
	return is_root() || name_is_set || parent->has_qualified_name();
}

QualifiedName Element::qualified_name() const
{
	if (type == elementRegion) {
		return parent->qualified_name();
	}
	if (is_root() || parent->is_root() || parent->parent->is_root()) {
		return name;
	} else {
		return parent->qualified_name() + QUALIFIED_NAME_SEPARATOR + name;
	}
}

QualifiedName Element::full_qualified_name() const
{
	if (type == elementRegion) {
		return parent->full_qualified_name();
	}
	if (is_root()) {
		return name;
	} else {
		if (parent->is_root()) {
			return name;
		} else {
			return parent->full_qualified_name() + QUALIFIED_NAME_SEPARATOR + name;
		}
	}
}

Element* Element::find_root()
{
	if (!parent) {
		return this;
	} else {
		return parent->find_root();
	}
}

CyberiadaNode* Element::to_node() const
{
	CyberiadaNode* node = cyberiada_new_node(get_id().c_str());
	switch (type) {
	case elementSM:             node->type = cybNodeSM; break;
	case elementSimpleState:    node->type = cybNodeSimpleState; break;
	case elementCompositeState: node->type = cybNodeCompositeState; break;
	case elementComment:        node->type = cybNodeComment; break;
	case elementFormalComment:  node->type = cybNodeFormalComment; break;
	case elementInitial:        node->type = cybNodeInitial; break;
	case elementFinal:          node->type = cybNodeFinal; break;
	case elementChoice:         node->type = cybNodeChoice; break;
	case elementTerminate:      node->type = cybNodeTerminate; break;
	case elementShallowHistory: node->type = cybNodeShallowHistory; break;
	case elementDeepHistory:    node->type = cybNodeDeepHistory; break;
	case elementSubmachineState: node->type = cybNodeSubmachineState; break;
	case elementEntryPoint:     node->type = cybNodeEntryPoint; break;
	case elementExitPoint:      node->type = cybNodeExitPoint; break;
	case elementArchitecture:   node->type = cybNodeArchitecture; break;
	case elementArchElement:    node->type = cybNodeElement; break;
	case elementPort:           node->type = cybNodePort; break;
	case elementJunction:       node->type = cybNodeJunction; break;
	case elementLevel:          node->type = cybNodeLevel; break;
	case elementRegion:         node->type = cybNodeRegion; break;
	default:
		std::cerr << id << " " << type << std::endl;
		CYB_ASSERT(false);
	}	
	if (has_name()) {
		cyberiada_copy_string(&(node->title), &(node->title_len),
							  get_name().c_str());
	}
	if (has_formal_name()) {
		cyberiada_copy_string(&(node->formal_title), &(node->formal_title_len),
							  get_formal_name().c_str());
	}
	return node;
}

std::string Element::dump_to_str() const
{
	std::ostringstream s;
	dump(s);
	return s.str();
}

std::ostream& Element::dump(std::ostream& os) const
{
	String type_str;
	switch (type) {
	case elementRoot:           type_str = "Document"; break;
	case elementSM:             type_str = "State Machine"; break;
	case elementSimpleState:    type_str = "Simple State"; break;
	case elementCompositeState: type_str = "Composite State"; break;
	case elementComment:        type_str = "Comment"; break;
	case elementFormalComment:  type_str = "Formal Comment"; break;
	case elementInitial:        type_str = "Initial"; break;
	case elementFinal:          type_str = "Final"; break;
	case elementChoice:         type_str = "Choice"; break;
	case elementTerminate:      type_str = "Terminate"; break;
	case elementShallowHistory: type_str = "Shallow History"; break;
	case elementDeepHistory:    type_str = "Deep History"; break;
	case elementSubmachineState: type_str = "Submachine State"; break;
	case elementEntryPoint:     type_str = "Entry Point"; break;
	case elementExitPoint:      type_str = "Exit Point"; break;
	case elementTransition:     type_str = "Transition"; break;
	case elementArchitecture:   type_str = "Architecture"; break;
	case elementArchElement:    type_str = "Element"; break;
	case elementPort:           type_str = "Port"; break;
	case elementJunction:       type_str = "Junction"; break;
	case elementLevel:          type_str = "Level"; break;
	case elementConnection:     type_str = "Connection"; break;
	case elementRegion:         type_str = "Region"; break;
	default:
		CYB_ASSERT(false);
	}
	os << type_str << ": {id: '" << id << "'";
	if (name_is_set) {
		os << ", name: '" << name << "'";
	}
	if (formal_name_is_set) {
		os << ", formal name: '" << formal_name << "'";
	}
	return os;
}

std::ostream& Cyberiada::operator<<(std::ostream& os, const Element& e)
{
	e.dump(os);
	return os;
}

void Element::check_cyberiada_error(int res, const String& msg) const
{
	switch (res) {
	case CYBERIADA_XML_ERROR: throw XMLException(msg);
	case CYBERIADA_FORMAT_ERROR: throw CybMLException(msg);
	case CYBERIADA_ACTION_FORMAT_ERROR: throw ActionException(msg);
	case CYBERIADA_METADATA_FORMAT_ERROR: throw MetainformationException(msg);
	case CYBERIADA_FA_ERROR: throw FAException(msg);
	case CYBERIADA_ARCH_ERROR: throw ArchException(msg);
	case CYBERIADA_NOT_FOUND: throw NotFoundException(msg);
	case CYBERIADA_AMBIGUOUS_ERROR: throw AmbiguousReferenceException(msg);
	case CYBERIADA_BAD_PARAMETER: throw ParametersException(msg);
    case CYBERIADA_ASSERT: throw AssertException(msg);
    case CYBERIADA_NOT_IMPLEMENTED: throw NotImplementedException(msg);
	default:
		break;
	}
}

// -----------------------------------------------------------------------------
// Geometry
// -----------------------------------------------------------------------------	

static double round_num(double n)
{
//	return int(::round(n * 1000)) / 1000.0;
	return int(n);//::round(n);
}

Point::Point(CyberiadaPoint* p)
{
	if (p) {
		valid = true;
		x = p->x;
		y = p->y;
	} else {
		valid = false;
	}
}

CyberiadaPoint* Point::c_point() const
{
	if (valid) {
		CyberiadaPoint* p = htree_new_point();
		p->x = x;
		p->y = y;
		return p;
	} else {
		return NULL;
	}
}

void Point::round()
{
	if (valid) {
		x = round_num(x);
		y = round_num(y);
	}
}

Point Point::round() const
{
	Point p;
	if (valid) {
		p.x = round_num(x);
		p.y = round_num(y);
	}
	return p;
}

String Point::to_str() const
{
	std::ostringstream s;
	s << *this;
	return s.str();
}

Rect::Rect(CyberiadaRect* r):
	valid(false), x(0.0), y(0.0), width(0.0), height(0.0)
{
	if (r) {
		valid = true;
		x = r->x;
		y = r->y;
		width = r->width;
		height = r->height;
	}
}

CyberiadaRect* Rect::c_rect() const
{
	if (valid) {
		CyberiadaRect* r = htree_new_rect();
		r->x = x;
		r->y = y;
		r->width = width;
		r->height = height;
		return r;
	} else {
		return NULL;
	}
}

String Rect::to_str() const
{
	std::ostringstream s;
	s << *this;
	return s.str();
}

CyberiadaPolyline* Polyline::c_polyline() const
{
	CyberiadaPolyline* result = NULL;
	for (Polyline::const_iterator i = begin(); i != end(); i++) {
		const Point& point = *i;
		CyberiadaPolyline* pl = htree_new_polyline();
		pl->point.x = point.x;
		pl->point.y = point.y;
		if (result) {
			CyberiadaPolyline* last_pl = result;
			while (last_pl->next) last_pl = last_pl->next;
			last_pl->next = pl;
		} else {
			result = pl;
		}
	}
	return result;
}

String Polyline::to_str()
{
	std::ostringstream s;
	s << *this;
	return s.str();	
}

bool Rect::operator==(const Rect& r) const
{
	if (!valid && !r.valid) return true;
	if (!valid || !r.valid) return false;
	return x == r.x && y == r.y && width == r.width && height == r.height;
}

bool Rect::operator!=(const Rect& r) const
{
	return !(*this == r);
}

bool Rect::almost_equal(const Rect& r) const
{
	if (!valid && !r.valid) return true;
	if (!valid || !r.valid) return false;
	return (std::fabs(x - r.x) < EQUAL_DIFF &&
			std::fabs(y - r.y) < EQUAL_DIFF &&
			std::fabs(width - r.width) < EQUAL_DIFF &&
			std::fabs(height - r.height) < EQUAL_DIFF);
}

Rect Rect::round() const
{
	Rect r;
	if (valid) {
		r.valid = true;
		r.x = round_num(x);
		r.y = round_num(y);
		r.width = round_num(width);
		r.height = round_num(height);
	}
	return r;
}

void Rect::round()
{
	if (valid) {
		x = round_num(x);
		y = round_num(y);
		width = round_num(width);
		height = round_num(height);
	}
}

void Polyline::round()
{
	for (Polyline::iterator i = begin(); i != end(); i++) {
		i->round();
	}
}

void Rect::expand(const Point& p, const Document& d)
{
	if (p.valid) {
		if (valid) {
			if (d.get_geometry_format() == geometryFormatQt) {
				double half_w = width / 2.0;
				double half_h = height / 2.0;
				double delta;
				if (p.x < x - half_w) {
					delta = x - half_w - p.x;
					width += delta;
					x -= delta / 2.0;
				} else if (p.x > x + half_w) {
					delta = p.x - x - half_w;
					width += delta;
					x += delta / 2.0;
				}
				if (p.y < y - half_h) {
					delta = y - half_h - p.y;
					height += delta;
					y -= delta / 2.0;
				} else if (p.y > y + half_h) {
					delta = p.y - y - half_h;
					height += delta;
					y += delta / 2.0;
				}
			} else {
				if (p.x < x) {
					width += x - p.x;
					x = p.x;
				} else if (p.x > x + width) {
					width = p.x - x;
				}
				if (p.y < y) {
					height += y - p.y;
					y = p.y;
				} else if (p.y > y + height) {
					height = p.y - y;
				}
			}
		} else {
			valid = true;
			x = p.x;
			y = p.y;
			width = height = 0.0;
		}
	}
}

void Rect::expand(const Rect& r, const Document& d)
{
	if (r.valid) {
		if (valid) {
			if (d.get_geometry_format() == geometryFormatQt) {
				expand(Point(r.x - r.width / 2.0, r.y - r.height / 2.0), d);
				expand(Point(r.x + r.width / 2.0, r.y + r.height / 2.0), d);				
			} else {
				expand(Point(r.x, r.y), d);
				expand(Point(r.x + r.width, r.y + r.height), d);
			}
		} else {
			*this = r;
		}
	}
}

void Rect::expand(const Polyline& pl, const Document& d)
{
	if (pl.size() > 0) {
		for (Polyline::const_iterator i = pl.begin(); i != pl.end(); i++) {
			expand(*i, d);
		}
	}
}

std::ostream& Cyberiada::operator<<(std::ostream& os, const Point& p)
{
	if (!p.valid) {
		os << "()";
	} else {
		os << "(" << p.x << "; " << p.y << ")";
	}
	return os;
}

std::ostream& Cyberiada::operator<<(std::ostream& os, const Rect& r)
{
	if (!r.valid) {
		os << "()";
	} else {
		os << "(" << r.x << "; " << r.y << "; " << r.width << "; " << r.height << ")";
	}
	return os;
}

std::ostream& Cyberiada::operator<<(std::ostream& os, const Polyline& pl)
{
	os << "[ ";
	for (Polyline::const_iterator i = pl.begin(); i != pl.end(); i++) {	
		os << *i;
		if (std::next(i) != pl.end()) {
			os << ", ";
		}
	}
	os << " ]";
	return os;
}

// -----------------------------------------------------------------------------
// Action
// -----------------------------------------------------------------------------	

Action::Action(ActionType _type, const Behavior& _behavior):
	type(_type), behavior(_behavior), propagation(eventPropagationNone)
{
}

Action::Action(const Event& _trigger, const Guard& _guard, const Behavior& _behavior,
			   EventPropagation _propagation):
	type(actionTransition), trigger(_trigger), guard(_guard), behavior(_behavior),
	propagation(_propagation)
{
}

void Action::update(const Behavior& _behavior)
{
	behavior = _behavior;
}

void Action::update(const Event& _trigger, const Guard& _guard, const Behavior& _behavior,
					EventPropagation _propagation)
{
	// a transition action may have no trigger (a guard-only choice branch, or a
	// behaviour-only initial/completion edge); only a fully empty one is refused
	if (type == actionTransition && _trigger.size() == 0 && _guard.size() == 0 && _behavior.size() == 0) {
		return ;
	}
	trigger = _trigger;
	guard = _guard;
	behavior = _behavior;
	propagation = _propagation;
}

void Action::clear()
{
	if (type == actionTransition) {
		trigger = guard = behavior = "";
		propagation = eventPropagationNone;
	} else {
		guard = behavior = "";
	}
}

String Action::to_str() const
{
	std::ostringstream s;
	s << *this;
	return s.str();
}

static const char* propagation_str(EventPropagation propagation)
{
	switch (propagation) {
	case eventPropagationBlock:     return "block";
	case eventPropagationPropagate: return "propagate";
	case eventPropagationDefer:     return "defer";
	default:                        return "";
	}
}

std::ostream& Action::dump(std::ostream& os) const
{
	if (type != actionTransition) {
		if (type == actionEntry) {
			os << ACTION_ENTRY_TRIGGER;
		} else if (type == actionDo) {
			os << ACTION_DO_TRIGGER;
		} else {
			CYB_ASSERT(type == actionExit);
			os << ACTION_EXIT_TRIGGER;
		}
	} else if (!trigger.empty()) {
		os << "trigger: '" << trigger << "'";
	}
	if (propagation != eventPropagationNone) {
		if (type != actionTransition || !trigger.empty()) {
			os << ", ";
		}
		os << "propagation: '" << propagation_str(propagation) << "'";
	}
	if (!guard.empty()) {
		if (type != actionTransition || !trigger.empty() || propagation != eventPropagationNone) {
			os << ", ";
		}
		os << "guard: '" << guard << "'";
	}
	if (!behavior.empty()) {
		if (type != actionTransition || !trigger.empty() ||
			propagation != eventPropagationNone || !guard.empty()) {
			os << ", ";
		}
		os << "behavior: '" << behavior << "'";
	}
	return os;
}

// -----------------------------------------------------------------------------
// Comment
// -----------------------------------------------------------------------------

CommentSubject::CommentSubject(const ID& _id, Element* _element,
							   const Point& source, const Point& target, const Polyline& pl):
	type(commentSubjectElement), id(_id), element(_element), has_frag(false), source_point(source), target_point(target), polyline(pl)
{
}

CommentSubject::CommentSubject(const ID& _id, Element* _element, CommentSubjectType _type, const String& _fragment,
							   const Point& source, const Point& target, const Polyline& pl):
	type(_type), id(_id), element(_element), has_frag(true), fragment(_fragment), source_point(source), target_point(target), polyline(pl)
{
}

CommentSubject::CommentSubject(const CommentSubject& cs):
	type(cs.type), id(cs.id), element(cs.element), has_frag(cs.has_frag), fragment(cs.fragment),
	source_point(cs.source_point), target_point(cs.target_point), polyline(cs.polyline)	
{
}

CommentSubject& CommentSubject::operator=(const CommentSubject& cs)
{
	type = cs.type;
	id = cs.id;
	element = cs.element;
	has_frag = cs.has_frag;
	fragment = cs.fragment;
	source_point = cs.source_point;
	target_point = cs.target_point;
	polyline = cs.polyline;
	return *this;
}

Rect CommentSubject::get_bound_rect(const Document& d) const
{
	Rect r;
	if (has_geometry() && has_polyline()) {
		r.expand(polyline, d);
	}
	return r;
}

std::ostream& Cyberiada::operator<<(std::ostream& os, const CommentSubject& cs)
{
	cs.dump(os);
	return os;
}

String CommentSubject::to_str() const
{
	std::ostringstream s;
	s << *this;
	return s.str();	
}

void CommentSubject::clean_geometry()
{
	source_point = Point();
	target_point = Point();
	polyline.clear();
	CYB_ASSERT(!has_geometry());
}

void CommentSubject::round_geometry()
{
	if (has_geometry()) {
		source_point.round();
		target_point.round();
		polyline.round();
	}
}

std::ostream& CommentSubject::dump(std::ostream& os) const
{
	String type_str;
	if (type == commentSubjectElement) {
		type_str = "element";
	} else if (type == commentSubjectName) {
		type_str = "name";
	} else {
		CYB_ASSERT(type == commentSubjectData);
		type_str = "data";
	}
	os << "{id: '" << id << "'";
	os << ", type: " << type_str;
	if (element) {
		os << ", to: '" << element->get_id() << "'";
		if (has_frag) {
			os << ", fragment: '" << fragment << "'";
		}
		if (source_point.valid) {
			os << ", source point: " << source_point;
		}
		if (target_point.valid) {
			os << ", target point: " << target_point;
		}
		if (!polyline.empty()) {
			os << ", polyline: " << polyline;
		}
	}
	os << "}";
	return os;
}

Comment::Comment(Element* _parent, const ID& _id, const String& _body, bool _human_readable,
				 const String& _markup, const Rect& rect, const Color& _color):
	Element(_parent, elementComment, _id), body(_body), markup(_markup),
	human_readable(_human_readable), geometry_rect(rect), color(_color)
{
	update_comment_type();
}

Comment::Comment(Element* _parent, const ID& _id, const String& _body, const Name& _name, bool _human_readable,
				 const String& _markup, const Rect& rect, const Color& _color):
	Element(_parent, elementComment, _id, _name), body(_body), markup(_markup),
	human_readable(_human_readable), geometry_rect(rect), color(_color)
{
	update_comment_type();
}

Comment::Comment(const Comment& c):
	Element(c), body(c.body), markup(c.markup), human_readable(c.human_readable),
	geometry_rect(c.geometry_rect), subjects(c.subjects), color(c.color)
{
}

Element* Comment::copy(Element* _parent) const
{
	Comment* c;
	if (has_name()) {
		c = new Comment(_parent, get_id(), body, get_name(), human_readable, markup, geometry_rect, color);
	} else {
		c = new Comment(_parent, get_id(), body, human_readable, markup, geometry_rect, color);
	}
	c->subjects = subjects;
	return c;
}

void Comment::rebind_subjects(ElementCollection& root)
{
	for (std::vector<CommentSubject>::iterator i = subjects.begin(); i != subjects.end(); i++) {
		if (!i->element) continue;
		Element* e = root.find_element_by_id(i->element->get_id());
		// find_element_by_id searches children only; the subtree root itself is
		// also a valid target - a subject that points at the moved/copied element
		if (!e && root.get_id() == i->element->get_id()) {
			e = &root;
		}
		if (e) {
			i->element = e;
		}
	}
}

const CommentSubject& Comment::add_subject(const CommentSubject& s)
{
	subjects.push_back(s);
	return subjects.back();
}

void Comment::remove_subject(CommentSubjectType _type, const String& fragment)
{
	for (std::vector<CommentSubject>::iterator i = subjects.begin(); i != subjects.end(); i++) {
		if (i->get_type() == _type &&
			i->has_fragment()
			&& i->get_fragment() == fragment) {
			
			subjects.erase(i);
			break;
		}
	}
}

void Comment::remove_subject(size_t index)
{
	if (index >= subjects.size()) {
		throw ParametersException("Bad comment subject index");
	}
	subjects.erase(subjects.begin() + index);
}

const CommentSubject& Comment::update_subject(size_t index, const CommentSubject& s)
{
	if (index >= subjects.size()) {
		throw ParametersException("Bad comment subject index");
	}
	subjects[index] = s;
	return subjects[index];
}

void Comment::update_subject_geometry(size_t index, const Point& source, const Point& target, const Polyline& pl)
{
	if (index >= subjects.size()) {
		throw ParametersException("Bad comment subject index");
	}
	CommentSubject& s = subjects[index];
	s.source_point = source;
	s.target_point = s.has_fragment() ? Point() : target;
	s.polyline = pl;
}

void Comment::update_comment_type()
{
	if (human_readable) {
		this->set_type(elementComment);
	} else {
		this->set_type(elementFormalComment);
	}
}

CyberiadaNode* Comment::to_node() const
{
	CyberiadaNode* node = Element::to_node();
	CyberiadaCommentData* data = cyberiada_new_comment_data();
	if (!body.empty()) {
		cyberiada_copy_string(&(data->body), &(data->body_len), body.c_str());
	}
	if (!markup.empty()) {
		cyberiada_copy_string(&(data->markup), &(data->markup_len), markup.c_str());
	}
	node->comment_data = data;
	if (has_geometry()) {
		node->geometry_rect = geometry_rect.c_rect();
		if (has_color()) {
			cyberiada_copy_string(&(node->color), &(node->color_len), color.c_str());
		}
	}
	return node;
}

CyberiadaEdge* Comment::subjects_to_edges() const
{
	CyberiadaEdge* result = NULL;
	if (has_subjects()) {
		for (std::vector<CommentSubject>::const_iterator i = subjects.begin(); i != subjects.end(); i++) {
			CyberiadaEdge *edge = cyberiada_new_edge(i->get_id().c_str(),
													 get_id().c_str(),
													 i->get_element()->get_id().c_str(), 0);
			edge->type = cybEdgeComment;
			CyberiadaCommentSubjectType t;
			if (i->get_type() == commentSubjectElement) {
				t = cybCommentSubjectNode;
			} else if (i->get_type() == commentSubjectName) {
				t = cybCommentSubjectNameFragment;
			} else {
				CYB_ASSERT(i->get_type() == commentSubjectData);
				t = cybCommentSubjectDataFragment;
			}
			CyberiadaCommentSubject* cs = cyberiada_new_comment_subject(t);
			
			if (i->has_fragment()) {
				cyberiada_copy_string(&(cs->fragment), &(cs->fragment_len), i->get_fragment().c_str());			
			}
			edge->comment_subject = cs;

			if (i->has_geometry()) {
				if (i->get_geometry_source_point().valid) {
					edge->geometry_source_point = i->get_geometry_source_point().c_point();
				}
				if (i->get_geometry_target_point().valid) {
					edge->geometry_target_point = i->get_geometry_target_point().c_point();
				}
				if (i->has_polyline()) {
					edge->geometry_polyline = i->get_geometry_polyline().c_polyline();
				}
			}

			if (result) {
				CyberiadaEdge* e = result;
				while (e->next) e = e->next;
				e->next = edge;
			} else {
				result = edge;
			}
		}
	}
	return result;
}

Rect Comment::get_bound_rect(const Document& d) const
{
	Rect r, parent_rect;
	if (has_geometry()) {
		parent_rect = r = geometry_rect;
	}
	if (has_geometry() && has_subjects()) {
		for (std::vector<CommentSubject>::const_iterator i = subjects.begin(); i != subjects.end(); i++) {
			if (!i->get_element() || !i->get_element()->has_geometry()) {
				continue;
			}
			Rect ch_r = i->get_bound_rect(d);
			if (d.get_geometry_format() == geometryFormatCyberiada10 ||
				d.get_geometry_format() == geometryFormatQt) {
				ch_r.x += parent_rect.x;
				ch_r.y += parent_rect.y;
			}
			r.expand(ch_r, d);
		}
	}
	return r;
}

void Comment::clean_geometry()
{
	geometry_rect = Rect();
	if (has_subjects()) {
		for (std::vector<CommentSubject>::iterator i = subjects.begin(); i != subjects.end(); i++) {
			i->clean_geometry();
		}
	}	
	CYB_ASSERT(!has_geometry());
}

void Comment::round_geometry()
{
	if (has_geometry()) {
		geometry_rect.round();
		if (has_subjects()) {
			for (std::vector<CommentSubject>::iterator i = subjects.begin(); i != subjects.end(); i++) {
				i->round_geometry();
			}
		}
	}
}

std::ostream& Comment::dump(std::ostream& os) const
{
	Element::dump(os);
	os << ", body: '" << body << "'";
	if (has_geometry()) {
		os << ", geometry: " << geometry_rect;
	}
	if (has_subjects()) {
		os << ", subjects: {";
		for (std::vector<CommentSubject>::const_iterator i = subjects.begin(); i != subjects.end(); i++) {
			os << *i;
			if(std::next(i) != subjects.end()) {
				os << ", ";
			}
		}
		os << "}";
	}
	os << "}";
	return os;
}

// -----------------------------------------------------------------------------
// Vertex
// -----------------------------------------------------------------------------

Vertex::Vertex(Element* _parent, ElementType _type, const ID& _id, const Point& pos, const Color& _color):
	Element(_parent, _type, _id), geometry_point(pos), color(_color)
{
}

Vertex::Vertex(Element* _parent, ElementType _type, const ID& _id, const Name& _name, const Point& pos, const Color& _color):
	Element(_parent, _type, _id, _name), geometry_point(pos), color(_color)
{
}

Vertex::Vertex(const Vertex& v):
	Element(v), geometry_point(v.geometry_point), color(v.color)
{
}

Rect Vertex::get_bound_rect(const Document& d) const
{
	Rect r;
	if (has_geometry()) {
		r.expand(geometry_point, d);
	}
	return r;
}

void Vertex::clean_geometry()
{
	geometry_point = Point();
	CYB_ASSERT(!has_geometry());
}

void Vertex::round_geometry()
{
	if (has_geometry()) {
		geometry_point.round();
	}
}

std::ostream& Vertex::dump(std::ostream& os) const
{
	Element::dump(os);
	if (has_geometry()) {
		os << ", geometry: " << geometry_point;
	}
	if (has_color()) {
		os << ", color: " << color;
	}
	os << "}";
	return os;
}

CyberiadaNode* Vertex::to_node() const
{
	CyberiadaNode* node = Element::to_node();
	if (has_geometry()) {
		node->geometry_point = geometry_point.c_point();
	}
	if (has_color()) {
		cyberiada_copy_string(&(node->color), &(node->color_len), color.c_str());
	}
	return node;
}

// -----------------------------------------------------------------------------
// Collection of Elements
// -----------------------------------------------------------------------------

ElementCollection::ElementCollection(Element* _parent, ElementType _type, const ID& _id, const Name& _name,
									 const Rect& rect, const Color& _color):
	Element(_parent, _type, _id, _name), geometry_rect(rect), color(_color)
{
}

ElementCollection::ElementCollection(Element* _parent, ElementType _type, const ID& _id, const Rect& rect):
	Element(_parent, _type, _id), geometry_rect(rect)
{
}

ElementCollection::ElementCollection(const ElementCollection& ec):
	Element(ec), geometry_rect(ec.geometry_rect), color(ec.color)
{
	copy_elements(ec);
}

ElementCollection::~ElementCollection()
{
	clear();
}

const Element* ElementCollection::find_element_by_id(const ID& _id) const
{
	for (ElementList::const_iterator i = children.begin(); i != children.end(); i++) {
		const Element* e = *i;
		if (e->get_id() == _id) {
			return e;
		} else if (e->has_children()) {
			const ElementCollection* c = static_cast<const ElementCollection*>(e);
			e = c->find_element_by_id(_id);
			if (e) {
				return e;
			}
		}
	}
	return NULL;
}

Element* ElementCollection::find_element_by_id(const ID& _id)
{
	for (ElementList::iterator i = children.begin(); i != children.end(); i++) {
		Element* e = *i;
		if (e->get_id() == _id) {
			return e;
		} else if (e->has_children()) {
			ElementCollection* c = static_cast<ElementCollection*>(e);
			e = c->find_element_by_id(_id);
			if (e) {
				return e;
			}
		}
	}
	return NULL;
}

ConstElementList ElementCollection::find_elements_by_type(ElementType _type) const
{
	ConstElementList result;
	for (ElementList::const_iterator i = children.begin(); i != children.end(); i++) {
		const Element* e = *i;
		if (e->get_type() == _type) {
			result.push_back(e);
		}
		if (e->has_children()) {
			const ElementCollection* c = static_cast<const ElementCollection*>(e);
			ConstElementList r = c->find_elements_by_type(_type);
			result.insert(result.end(), r.begin(), r.end());
		}
	}	
	return result;
}

ConstElementList ElementCollection::find_elements_by_types(const ElementTypes& types) const
{
	ConstElementList result;
	for (ElementList::const_iterator i = children.begin(); i != children.end(); i++) {
		const Element* e = *i;
		if (std::find(types.begin(), types.end(), e->get_type()) != types.end()) {
			result.push_back(e);
		}
		if (e->has_children()) {
			const ElementCollection* c = static_cast<const ElementCollection*>(e);
			ConstElementList r = c->find_elements_by_types(types);
			result.insert(result.end(), r.begin(), r.end());
		}
	}	
	return result;
}

ElementList ElementCollection::find_elements_by_type(ElementType _type)
{
	ElementList result;
	for (ElementList::iterator i = children.begin(); i != children.end(); i++) {
		Element* e = *i;
		if (e->get_type() == _type) {
			result.push_back(e);
		}
		if (e->has_children()) {
			ElementCollection* c = static_cast<ElementCollection*>(e);
			ElementList r = c->find_elements_by_type(_type);
			result.insert(result.end(), r.begin(), r.end());
		}
	}
	return result;
}

ElementList ElementCollection::find_elements_by_types(const ElementTypes& types)
{
	ElementList result;
	for (ElementList::iterator i = children.begin(); i != children.end(); i++) {
		Element* e = *i;
		if (std::find(types.begin(), types.end(), e->get_type()) != types.end()) {
			result.push_back(e);
		}
		if (e->has_children()) {
			ElementCollection* c = static_cast<ElementCollection*>(e);
			ElementList r = c->find_elements_by_types(types);
			result.insert(result.end(), r.begin(), r.end());
		}
	}	
	return result;	
}

size_t  ElementCollection::elements_count() const
{
	size_t count = 1;
	for (ElementList::const_iterator i = children.begin(); i != children.end(); i++) {
		count += (*i)->elements_count();
	}
	return count;
}

bool ElementCollection::has_initial() const
{
	for (ElementList::const_iterator i = children.begin(); i != children.end(); i++) {
		if ((*i)->get_type() == elementInitial) {
			return true;
		}
	}
	return false;
}

bool ElementCollection::has_history(ElementType history_type) const
{
	for (ElementList::const_iterator i = children.begin(); i != children.end(); i++) {
		if ((*i)->get_type() == history_type) {
			return true;
		}
	}
	return false;
}

int ElementCollection::element_index(const Element* e) const
{
	CYB_ASSERT(e);
	int index = 0;
	for (ElementList::const_iterator i = children.begin(); i != children.end(); i++, index++) {
		if (*i == e) {
			return index;
		}
	}
	return -1;
}

static bool is_edge_element(const Element* e)
{
	// the graphml edges, kept after the nodes: a transition and an architecture
	// connection; the writer serialises the nodes then the edges, so the child
	// order must match or a save-reopen reorders the collection
	ElementType t = e->get_type();
	return t == elementTransition || t == elementConnection;
}

void ElementCollection::add_element(Element* e)
{
	CYB_ASSERT(e);
	CYB_ASSERT(e->get_parent() == this);
	if (is_edge_element(e)) {
		children.push_back(e);
	} else {
		ElementList::iterator i;
		for (i = children.begin(); i != children.end(); i++) {
			if (is_edge_element(*i)) {
				break;
			}
		}
		children.insert(i, e);
	}
}

void ElementCollection::add_first_element(Element* e)
{
	CYB_ASSERT(e);
	CYB_ASSERT(e->get_parent() == this);
	children.insert(children.begin(), e);
}

void ElementCollection::remove_element(const ID& _id)
{
	for (ElementList::iterator i = children.begin(); i != children.end(); i++) {
		if ((*i)->get_id() == _id) {
			Element* e = *i;
			children.erase(i);
			delete e;
			break;
		}
	}
}

void ElementCollection::clear()
{
	for (ElementList::iterator i = children.begin(); i != children.end(); i++) {
		Element* e = *i;
		delete e;
	}
	children.clear();
}

std::vector<const Vertex*> ElementCollection::get_vertexes() const
{
	ElementTypes types = { elementSimpleState,
						   elementCompositeState,
						   elementInitial,
						   elementFinal,
						   elementChoice,
						   elementTerminate,
						   elementShallowHistory,
						   elementDeepHistory,
						   elementEntryPoint,
						   elementExitPoint};
	std::vector<const Vertex*> result;
	ConstElementList vertexes = find_elements_by_types(types);
	for (ConstElementList::const_iterator i = vertexes.begin(); i != vertexes.end(); i++) {
		result.push_back(static_cast<const Vertex*>(*i));
	}
	return result;
}

std::vector<Vertex*> ElementCollection::get_vertexes()
{
	ElementTypes types = { elementSimpleState,
						   elementCompositeState,
						   elementInitial,
						   elementFinal,
						   elementChoice,
						   elementTerminate,
						   elementShallowHistory,
						   elementDeepHistory,
						   elementEntryPoint,
						   elementExitPoint};
	std::vector<Vertex*> result;
	ElementList vertexes = find_elements_by_types(types);
	for (ElementList::const_iterator i =  vertexes.begin(); i != vertexes.end(); i++) {
		result.push_back(static_cast<Vertex*>(*i));
	}
	return result;
}

const Element* ElementCollection::first_element() const
{
	if (has_children()) {
		const Element* element = *(children.begin());
		return element;
	} else {
		return NULL;
	}
}

Element* ElementCollection::first_element()
{
	if (has_children()) {
		Element* element = *(children.begin());
		return element;
	} else {
		return NULL;
	}
}

const Element* ElementCollection::get_element(int index) const
{
	int idx = 0;
	if (has_children()) {
		for (ElementList::const_iterator i = children.begin(); i != children.end(); i++, idx++) {
			if (idx == index) {
				return *i;
			}
		}
	}
	return NULL;
}

Element* ElementCollection::get_element(int index)
{
	int idx = 0;
	if (has_children()) {
		for (ElementList::iterator i = children.begin(); i != children.end(); i++, idx++) {
			if (idx == index) {
				return *i;
			}
		}
	}
	return NULL;	
}

CyberiadaNode* ElementCollection::to_node() const
{
	CyberiadaNode* node = Element::to_node();
	if (has_geometry()) {
		node->geometry_rect = geometry_rect.c_rect();
	}
	if (has_color()) {
		cyberiada_copy_string(&(node->color), &(node->color_len), color.c_str());
	}
	for (ElementList::const_iterator i = children.begin(); i != children.end(); i++) {
		const Element* e = *i;
		CYB_ASSERT(e);
		if (e->get_type() == elementTransition || e->get_type() == elementConnection) {
			continue;
		}
		CyberiadaNode* child = e->to_node();
		CYB_ASSERT(child);
		child->parent = node;
		if (node->children) {
			CyberiadaNode* n = node->children;
			while (n->next) n = n->next;
			n->next = child;
		} else {
			node->children = child;
		}
	}
	return node;
}

ConstElementList ElementCollection::get_children() const
{
	ConstElementList result;
	for (ElementList::const_iterator i = children.begin(); i != children.end(); i++) {
		result.push_back(static_cast<const Element*>(*i));
	}
	return result;
}

/* The element's own stored position (and size for the rect-based elements) */
static bool element_own_position(const Element* element, double& x, double& y,
								 double& w, double& h)
{
	x = y = w = h = 0.0;
	if (const ElementCollection* c = dynamic_cast<const ElementCollection*>(element)) {
		const Rect& r = c->get_geometry_rect();
		if (!r.valid) return false;
		x = r.x; y = r.y; w = r.width; h = r.height;
	} else if (const ChoicePseudostate* cp = dynamic_cast<const ChoicePseudostate*>(element)) {
		const Rect& r = cp->get_geometry_rect();
		if (!r.valid) return false;
		x = r.x; y = r.y; w = r.width; h = r.height;
	} else if (const Vertex* v = dynamic_cast<const Vertex*>(element)) {
		const Point& p = v->get_geometry_point();
		if (!p.valid) return false;
		x = p.x; y = p.y;
	} else if (const Comment* cm = dynamic_cast<const Comment*>(element)) {
		const Rect& r = cm->get_geometry_rect();
		if (!r.valid) return false;
		x = r.x; y = r.y; w = r.width; h = r.height;
	} else {
		return false;
	}
	return true;
}

/* The node frame relative to the collection's parent frame
   (absolute node coordinates for the legacy YED format) */
static bool transition_node_frame(const ElementCollection* coll, const Element* node,
								  const Document& d,
								  double& fx, double& fy, double& w, double& h)
{
	if (!element_own_position(node, fx, fy, w, h)) {
		return false;
	}
	if (d.get_geometry_format() == geometryFormatLegacyYED) {
		return true;
	}
	const Element* stop = coll->get_parent();
	double px, py, pw, ph;
	for (const Element* e = node->get_parent(); e && e != stop; e = e->get_parent()) {
		if (element_own_position(e, px, py, pw, ph)) {
			fx += px; fy += py;
		}
		/* the children of a state with a region are relative to the region rect */
		if (const State* st = dynamic_cast<const State*>(e)) {
			if (st->has_region_geometry()) {
				const Rect& rr = st->get_region_geometry_rect();
				fx += rr.x; fy += rr.y;
			}
		}
	}
	return true;
}

Rect ElementCollection::get_bound_rect(const Document& d) const
{
	return get_bound_rect(d, false);
}

Rect ElementCollection::get_bound_rect(const Document& d, bool exclude_comments) const
{
	Rect r, parent_rect;
	if (has_geometry()) {
		parent_rect = geometry_rect;
		r.expand(geometry_rect, d);
	}
	if (has_children()) {
		for (ElementList::const_iterator i = children.begin(); i != children.end(); i++) {
			CYB_ASSERT(*i);
			if ((*i)->get_type() == elementTransition) {
				const Transition* t = static_cast<const Transition*>(*i);
				if (!t->has_geometry()) {
					continue;
				}
				const Element* source = d.find_element_by_id(t->source_element_id());
				const Element* target = d.find_element_by_id(t->target_element_id());
				if (!source || !target) {
					continue;
				}
				double sfx, sfy, sw, sh, tfx, tfy, tw, th;
				if (!transition_node_frame(this, source, d, sfx, sfy, sw, sh) ||
					!transition_node_frame(this, target, d, tfx, tfy, tw, th)) {
					continue;
				}
				DocumentGeometryFormat format = d.get_geometry_format();
				bool yed = (format == geometryFormatLegacyYED);
				/* the resolved edge ends: the explicit points are bound to the
				   node centers (yed/qt) or corners (cyberiada10), the missing
				   points fall back to the node centers */
				Point sp, tp;
				if (t->has_geometry_source_point()) {
					const Point& p = t->get_source_point();
					if (yed) {
						sp = Point(sfx + sw / 2.0 + p.x, sfy + sh / 2.0 + p.y);
					} else {
						sp = Point(sfx + p.x, sfy + p.y);
					}
				} else if (format == geometryFormatQt) {
					sp = Point(sfx, sfy);
				} else {
					sp = Point(sfx + sw / 2.0, sfy + sh / 2.0);
				}
				if (t->has_geometry_target_point()) {
					const Point& p = t->get_target_point();
					if (yed) {
						tp = Point(tfx + tw / 2.0 + p.x, tfy + th / 2.0 + p.y);
					} else {
						tp = Point(tfx + p.x, tfy + p.y);
					}
				} else if (format == geometryFormatQt) {
					tp = Point(tfx, tfy);
				} else {
					tp = Point(tfx + tw / 2.0, tfy + th / 2.0);
				}
				/* the edge ends and the polyline points extend the rect
				   only when the polyline is present */
				if (t->has_polyline()) {
					r.expand(sp, d);
					r.expand(tp, d);
					const Polyline& pl = t->get_geometry_polyline();
					for (Polyline::const_iterator p = pl.begin(); p != pl.end(); p++) {
						if (yed) {
							/* absolute polyline coordinates */
							r.expand(*p, d);
						} else {
							r.expand(Point(sfx + p->x, sfy + p->y), d);
						}
					}
				}
				/* the labels always extend the rect: bound to the source
				   point (yed) or to the source node frame */
				if (t->has_geometry_label_point()) {
					const Point& lp = t->get_label_point();
					if (yed) {
						r.expand(Point(sp.x + lp.x, sp.y + lp.y), d);
					} else {
						r.expand(Point(sfx + lp.x, sfy + lp.y), d);
					}
				}
				if (t->has_geometry_label_rect()) {
					const Rect& lr = t->get_label_rect();
					if (yed) {
						r.expand(Rect(sfx + sw / 2.0 + lr.x - lr.width / 2.0,
									  sfy + sh / 2.0 + lr.y - lr.height / 2.0,
									  lr.width, lr.height), d);
					} else {
						r.expand(Rect(sfx + lr.x, sfy + lr.y, lr.width, lr.height), d);
					}
				}
				continue;
			}
			/* a comment does not extend the state-machine border: it may lie
			   outside it (the export bound keeps it via the 1-arg overload) */
			if (exclude_comments && element_is_comment(*i)) {
				continue;
			}
			const ElementCollection* coll = dynamic_cast<const ElementCollection*>(*i);
			Rect ch_r = coll ? coll->get_bound_rect(d, exclude_comments) : (*i)->get_bound_rect(d);
			if (d.get_geometry_format() == geometryFormatCyberiada10 ||
				d.get_geometry_format() == geometryFormatQt) {
				ch_r.x += parent_rect.x;
				ch_r.y += parent_rect.y;
			}
			r.expand(ch_r, d);
		}
	}
	//std::cerr << "element " << get_id() << " " << get_name() << " } rect " << r << std::endl;
	return r;
}

void ElementCollection::clean_geometry()
{
	geometry_rect = Rect();
	if (has_children()) {
		for (ElementList::iterator i = children.begin(); i != children.end(); i++) {
			(*i)->clean_geometry();
		}
	}
	CYB_ASSERT(!has_geometry());
}

void ElementCollection::round_geometry()
{
	if (has_geometry()) {
		geometry_rect.round();
	};
	if (has_children()) {
		for (ElementList::iterator i = children.begin(); i != children.end(); i++) {
			(*i)->round_geometry();
		}
	}
}

void ElementCollection::copy_elements(const ElementCollection& source)
{
	CYB_ASSERT(children.empty());
	for (ElementList::const_iterator i = source.children.begin(); i != source.children.end(); i++) {
		const Element* e = *i;
		Element* new_e = e->copy(this);
		children.push_back(new_e);
	}
	// the subjects were copied with their targets in the source tree
	rebind_subjects(*this);
}

void ElementCollection::rebind_subjects(ElementCollection& root)
{
	for (ElementList::iterator i = children.begin(); i != children.end(); i++) {
		Element* e = *i;
		ElementType t = e->get_type();
		if (t == elementComment || t == elementFormalComment) {
			static_cast<Comment*>(e)->rebind_subjects(root);
		} else if (ElementCollection* c = dynamic_cast<ElementCollection*>(e)) {
			c->rebind_subjects(root);
		}
	}
}

// the records of an architecture element, a level or a connection
static Records records_from_c(const CyberiadaMetaStringList* list)
{
	Records result;
	for (const CyberiadaMetaStringList* sl = list; sl; sl = sl->next) {
		Record r;
		r.name = sl->name ? sl->name : "";
		r.value = sl->value ? sl->value : "";
		result.push_back(r);
	}
	return result;
}

static CyberiadaMetaStringList* records_to_c(const Records& records)
{
	CyberiadaMetaStringList *first = NULL, *last = NULL;
	for (Records::const_iterator i = records.begin(); i != records.end(); i++) {
		CyberiadaMetaStringList* sl = cyberiada_new_meta_string(i->name.c_str(), i->value.c_str());
		if (last) {
			last->next = sl;
		} else {
			first = sl;
		}
		last = sl;
	}
	return first;
}

void ElementCollection::import_nodes_recursively(CyberiadaNode* nodes, Element** metainfo_element)
{
	ElementType t = get_type();

	for (CyberiadaNode* n = nodes; n; n = n->next) {
		Element* element = NULL;
		State* state = NULL;

		CYB_ASSERT(n->id);

		Point  point;
		Rect   rect;
		Color  _color;
		String comment_body;
		String comment_markup;

		if (n->geometry_rect) {
			rect = Rect(n->geometry_rect);
		}
		if (n->geometry_point) {
			point = Point(n->geometry_point);
		}
		if (n->color) {
			_color = Color(n->color);
		}
		
		switch (n->type) {
		case cybNodeRegion:
			if (t != elementSimpleState &&
				t != elementCompositeState) {
					
				throw CybMLException("Children region node " + std::string(n->id) +
									 " inside element with type " +
									 std::to_string(t));
			}
			if (nodes->next) {
				element = new Region(this, n->id, rect);
			}
			// the only region has no element: its children are the children of the state
			break;
			
		case cybNodeSimpleState:
		case cybNodeCompositeState:
			if (!n->title) {
				throw CybMLException("State element w/o title");
			}
			state = new State(this, n->id, n->title, rect, Rect(), _color);
			CYB_ASSERT(state);

			if (n->collapsed_flag) {
				state->set_collapsed(true);
			}
			
			for (CyberiadaAction* a = n->actions; a; a = a->next) {
				if (a->type == cybActionTransition) {
					state->add_action(Action(a->trigger, a->guard, a->behavior,
											 EventPropagation(a->propagation)));
				} else {
					ActionType at;
					if (a->type == cybActionEntry) {
						at = actionEntry;
					} else if (a->type == cybActionExit) {
						at = actionExit;
					} else if (a->type == cybActionDo) {
						at = actionDo;
					} else {
						throw CybMLException("Unsupported action type " + std::to_string(a->type));
					}
					if (a->guard && *(a->guard)) {
						// guard is not empty
						throw CybMLException("Guards are not allowed in entry/exit/do actions");
					}
					state->add_action(Action(at, a->behavior));
				}
			}
			
			element = state;
			
			break;

		case cybNodeComment:
		case cybNodeFormalComment:
			if (!n->comment_data) {
				throw CybMLException("No comment data in Comment element");
			}
	
			if (n->comment_data->body) { 
				comment_body = n->comment_data->body;
			}
			if (n->comment_data->markup) {
				comment_markup = n->comment_data->markup;
			}

			if (n->title) {
				Comment* comment = new Comment(this, n->id, comment_body, n->title,
											   n->type == cybNodeComment, comment_markup, rect, _color);
				element = comment;
				if (metainfo_element && n->type == cybNodeFormalComment && String(n->title) == META_NODE_NAME) {
					CYB_ASSERT(!*metainfo_element);
					*metainfo_element = comment;
				}
			} else {
				element = new Comment(this, n->id, comment_body, n->type == cybNodeComment,
									  comment_markup, rect, _color);
			}
			break;

		case cybNodeChoice:
			if (n->title) {
				element = new ChoicePseudostate(this, n->id, n->title, rect, _color);
			} else {
				element = new ChoicePseudostate(this, n->id, rect, _color);
			}
			break;
			
		case cybNodeInitial:
			if (n->title) {
				element = new InitialPseudostate(this, n->id, n->title, point, _color);
			} else {
				element = new InitialPseudostate(this, n->id, point, _color);
			}

			break;

		case cybNodeTerminate:
			if (n->title) {
				element = new TerminatePseudostate(this, n->id, n->title, point, _color);
			} else {
				element = new TerminatePseudostate(this, n->id, point, _color);
			}

			break;

		case cybNodeFinal:
			if (n->title) {
				element = new FinalState(this, n->id, n->title, point, _color);
			} else {
				element = new FinalState(this, n->id, point, _color);
			}

			break;

		case cybNodeShallowHistory:
		case cybNodeDeepHistory: {
			ElementType ht = (n->type == cybNodeDeepHistory) ? elementDeepHistory : elementShallowHistory;
			if (n->title) {
				element = new HistoryPseudostate(this, ht, n->id, n->title, point, _color);
			} else {
				element = new HistoryPseudostate(this, ht, n->id, point, _color);
			}
			break;
		}

		case cybNodeEntryPoint:
		case cybNodeExitPoint: {
			ElementType ct = (n->type == cybNodeExitPoint) ? elementExitPoint : elementEntryPoint;
			if (n->title) {
				element = new ConnectionPoint(this, ct, n->id, n->title, point, _color);
			} else {
				element = new ConnectionPoint(this, ct, n->id, point, _color);
			}
			break;
		}

		case cybNodeSubmachineState: {
			if (!n->link || !n->link->ref) {
				throw CybMLException("Submachine state " + std::string(n->id) + " has no link");
			}
			if (n->title) {
				element = new SubmachineState(this, n->id, n->title, n->link->ref, rect, _color);
			} else {
				element = new SubmachineState(this, n->id, "", n->link->ref, rect, _color);
			}
			break;
		}

		case cybNodeElement: {
			ArchElement* arch_element = new ArchElement(this, n->id, n->title ? n->title : "", rect, _color);
			arch_element->set_records(records_from_c(n->records));
			element = arch_element;
			break;
		}

		case cybNodeLevel: {
			Level* level = new Level(this, n->id, n->title ? n->title : "", rect, _color);
			level->set_records(records_from_c(n->records));
			element = level;
			break;
		}

		case cybNodePort:
			if (n->title) {
				element = new Port(this, n->id, n->title, point, _color);
			} else {
				element = new Port(this, n->id, point, _color);
			}
			break;

		case cybNodeJunction:
			if (n->title) {
				element = new Junction(this, n->id, n->title, point, _color);
			} else {
				element = new Junction(this, n->id, point, _color);
			}
			break;

		default:
			throw CybMLException("Unsupported node type " + std::to_string(n->type));
		}

		if (element != NULL) {
			if (n->formal_title) {
				element->set_formal_name(n->formal_title);
			}
			
			add_element(element);
			
			if (n->children) {
				t = get_type();
				if (t != elementSM &&
					t != elementSimpleState &&
					t != elementCompositeState &&
					t != elementRegion &&
					t != elementArchitecture &&
					t != elementArchElement &&
					t != elementLevel) {
					
					throw CybMLException("Children nodes inside element with type " + std::to_string(t));
				}
			
				static_cast<ElementCollection*>(element)->import_nodes_recursively(n->children, metainfo_element);
			}
		} else {
			// the only region
			if (rect.valid) {
				(static_cast<State*>(this))->update_region_geometry_rect(rect);
			}

			if (n->children) {
				import_nodes_recursively(n->children, metainfo_element);
			}
		}
	}
}

std::ostream& ElementCollection::dump(std::ostream& os) const
{
	if (has_geometry() && geometry_rect.valid) {
		os << ", geometry: " << geometry_rect;
		if (has_color()) {
			os << ", color: " << color;
		}
	}
	if (has_children()) {
		os << ", elements: {";
		for (ElementList::const_iterator i = children.begin(); i != children.end(); i++) {
			const Element* e = *i;
			CYB_ASSERT(e);
			os << *e;
			if (std::next(i) != children.end()) {
				os << ", ";
			}
		}
		os << "}";
	}
	return os;
}

// -----------------------------------------------------------------------------
// Pseudostate
// -----------------------------------------------------------------------------

Pseudostate::Pseudostate(Element* _parent, ElementType _type, const ID& _id, const Point& p, const Color& _color):
	Vertex(_parent, _type, _id, p, _color)
{
}

Pseudostate::Pseudostate(Element* _parent, ElementType _type, const ID& _id, const Name& _name, const Point& p, const Color& _color):
	Vertex(_parent, _type, _id, _name, p, _color)
{
}

// -----------------------------------------------------------------------------
// Initial pseudostate
// -----------------------------------------------------------------------------

InitialPseudostate::InitialPseudostate(Element* _parent, const ID& _id, const Point& p, const Color& _color):
	Pseudostate(_parent, elementInitial, _id, p, _color)
{
}

InitialPseudostate::InitialPseudostate(Element* _parent, const ID& _id, const Name& _name, const Point& p, const Color& _color):
	Pseudostate(_parent, elementInitial, _id, _name, p, _color)
{
}

Element* InitialPseudostate::copy(Element* _parent) const
{
	if (has_name()) {
		return new InitialPseudostate(_parent, get_id(), get_name(), get_geometry_point(), get_color());
	} else {
		return new InitialPseudostate(_parent, get_id(), get_geometry_point(), get_color());
	}
}

// -----------------------------------------------------------------------------
// Terminate pseudostate
// -----------------------------------------------------------------------------

TerminatePseudostate::TerminatePseudostate(Element* _parent, const ID& _id, const Point& p, const Color& _color):
	Pseudostate(_parent, elementTerminate, _id, p, _color)
{
}

TerminatePseudostate::TerminatePseudostate(Element* _parent, const ID& _id, const Name& _name, const Point& p, const Color& _color):
	Pseudostate(_parent, elementTerminate, _id, _name, p, _color)
{
}

Element* TerminatePseudostate::copy(Element* _parent) const
{
	if (has_name()) {
		return new TerminatePseudostate(_parent, get_id(), get_name(), get_geometry_point(), get_color());
	} else {
		return new TerminatePseudostate(_parent, get_id(), get_geometry_point(), get_color());
	}
}

// -----------------------------------------------------------------------------
// History pseudostate (shallow/deep)
// -----------------------------------------------------------------------------

HistoryPseudostate::HistoryPseudostate(Element* _parent, ElementType _type, const ID& _id, const Point& p, const Color& _color):
	Pseudostate(_parent, _type, _id, p, _color)
{
}

HistoryPseudostate::HistoryPseudostate(Element* _parent, ElementType _type, const ID& _id, const Name& _name, const Point& p, const Color& _color):
	Pseudostate(_parent, _type, _id, _name, p, _color)
{
}

Element* HistoryPseudostate::copy(Element* _parent) const
{
	if (has_name()) {
		return new HistoryPseudostate(_parent, get_type(), get_id(), get_name(), get_geometry_point(), get_color());
	} else {
		return new HistoryPseudostate(_parent, get_type(), get_id(), get_geometry_point(), get_color());
	}
}

// -----------------------------------------------------------------------------
// Connection point (entry/exit point)
// -----------------------------------------------------------------------------

ConnectionPoint::ConnectionPoint(Element* _parent, ElementType _type, const ID& _id, const Point& p, const Color& _color):
	Pseudostate(_parent, _type, _id, p, _color)
{
}

ConnectionPoint::ConnectionPoint(Element* _parent, ElementType _type, const ID& _id, const Name& _name, const Point& p, const Color& _color):
	Pseudostate(_parent, _type, _id, _name, p, _color)
{
}

Element* ConnectionPoint::copy(Element* _parent) const
{
	if (has_name()) {
		return new ConnectionPoint(_parent, get_type(), get_id(), get_name(), get_geometry_point(), get_color());
	} else {
		return new ConnectionPoint(_parent, get_type(), get_id(), get_geometry_point(), get_color());
	}
}

// -----------------------------------------------------------------------------
// Choice pseudostate
// -----------------------------------------------------------------------------

ChoicePseudostate::ChoicePseudostate(Element* _parent, const ID& _id, const Rect& r, const Color& _color):
	Pseudostate(_parent, elementChoice, _id), geometry_rect(r), color(_color)
{
}

ChoicePseudostate::ChoicePseudostate(Element* _parent, const ID& _id, const Name& _name, const Rect& r, const Color& _color):
	Pseudostate(_parent, elementChoice, _id, _name), geometry_rect(r), color(_color)
{
}

ChoicePseudostate::ChoicePseudostate(const ChoicePseudostate& cp):
	Pseudostate(cp), geometry_rect(cp.geometry_rect), color(cp.color)
{
}

CyberiadaNode* ChoicePseudostate::to_node() const
{
	CyberiadaNode* node = Element::to_node();
	if (has_geometry()) {
		node->geometry_rect = geometry_rect.c_rect();
		if (has_color()) {
			cyberiada_copy_string(&(node->color), &(node->color_len), color.c_str());
		}
	}
	return node;
}

Rect ChoicePseudostate::get_bound_rect(const Document&) const
{
	Rect r;
	if (has_geometry()) {
		r = geometry_rect;
	}
	return r;
}

void ChoicePseudostate::clean_geometry()
{
	geometry_rect = Rect();
	CYB_ASSERT(!has_geometry());
}

void ChoicePseudostate::round_geometry()
{
	if (has_geometry()) {
		geometry_rect.round();
	}
}

Element* ChoicePseudostate::copy(Element* _parent) const
{
	if (has_name()) {
		return new ChoicePseudostate(_parent, get_id(), get_name(), get_geometry_rect(), color);
	} else {
		return new ChoicePseudostate(_parent, get_id(), get_geometry_rect(), color);
	}
}

std::ostream& ChoicePseudostate::dump(std::ostream& os) const
{
	Element::dump(os);
	if (has_geometry()) {
		os << ", geometry: " << geometry_rect;
		if (has_color()) {
			os << ", color: " << color;
		}
	}		
	os << "}";
	return os;
}

// -----------------------------------------------------------------------------
// Final state
// -----------------------------------------------------------------------------

FinalState::FinalState(Element* _parent, const ID& _id, const Point& p, const Color& _color):
	Vertex(_parent, elementFinal, _id, p, _color)
{
}

FinalState::FinalState(Element* _parent, const ID& _id, const Name& _name, const Point& p, const Color& _color):
	Vertex(_parent, elementFinal, _id, _name, p, _color)
{
}

Element* FinalState::copy(Element* _parent) const
{
	if (has_name()) {
		return new FinalState(_parent, get_id(), get_name(), get_geometry_point(), get_color());
	} else {
		return new FinalState(_parent, get_id(), get_geometry_point(), get_color());
	}
}

// -----------------------------------------------------------------------------
// Region
// -----------------------------------------------------------------------------

Region::Region(Element* _parent, const ID& _id, const Rect& r):
	ElementCollection(_parent, elementRegion, _id, r)
{
}

Region::Region(const Region& r):
	ElementCollection(r)
{
}

Element* Region::copy(Element* _parent) const
{
	Region* r = new Region(*this);
	r->update_parent(_parent);
	return r;
}

std::ostream& Region::dump(std::ostream& os) const
{
	Element::dump(os);
	ElementCollection::dump(os);
	os << "}";
	return os;
}

// -----------------------------------------------------------------------------
// State
// -----------------------------------------------------------------------------

std::ostream& Cyberiada::operator<<(std::ostream& os, const Action& a)
{
	a.dump(os);
	return os;
}

State::State(Element* _parent, const ID& _id, const Name& _name, const Rect& r, const Rect& region, const Color& c):
	ElementCollection(_parent, elementSimpleState, _id, _name, r, c), collapsed(false), region_rect(region) 
{
}

State::State(const State& s):
	ElementCollection(s), collapsed(s.collapsed), region_rect(s.region_rect), actions(s.actions)
{
}

void State::add_element(Element* e)
{
	CYB_ASSERT(e);
	if (has_children() && has_regions() != (e->get_type() == elementRegion)) {
		throw ParametersException("The state " + get_id() + " cannot have both regions and other elements");
	}
	ElementCollection::add_element(e);
	update_state_type();
}

void State::remove_element(const ID& _id)
{
	ElementCollection::remove_element(_id);
	update_state_type();
}

void State::clean_geometry()
{
	region_rect = Rect();
	ElementCollection::clean_geometry();
}

static void check_state_action(const Action& a)
{
	if (a.is_empty_transition()) {
		throw ParametersException("Empty transition action is not allowed");
	}
	if (a.get_type() != actionTransition && a.has_guard()) {
		throw ParametersException("Guards are not allowed for entry/exit/do activities");
	}
}

void State::add_action(const Action& a)
{
	check_state_action(a);
	actions.push_back(a);
}

void State::set_actions(const std::vector<Action>& list)
{
	for (std::vector<Action>::const_iterator i = list.begin(); i != list.end(); i++) {
		check_state_action(*i);
	}
	actions = list;
}

void State::remove_action(size_t index)
{
	if (index >= actions.size()) {
		throw ParametersException("Bad state action index");
	}
	actions.erase(actions.begin() + index);
}

bool State::has_regions() const
{
	return has_children() && first_element()->get_type() == elementRegion;
}

std::vector<const Region*> State::get_regions() const
{
	std::vector<const Region*> result;
	for (ElementList::const_iterator i = children.begin(); i != children.end(); i++) {
		if ((*i)->get_type() == elementRegion) {
			result.push_back(static_cast<const Region*>(*i));
		}
	}
	return result;
}

std::vector<Region*> State::get_regions()
{
	std::vector<Region*> result;
	for (ElementList::iterator i = children.begin(); i != children.end(); i++) {
		if ((*i)->get_type() == elementRegion) {
			result.push_back(static_cast<Region*>(*i));
		}
	}
	return result;
}

void State::move_to_region(Region* region)
{
	CYB_ASSERT(region);
	CYB_ASSERT(region->get_parent() == this);
	CYB_ASSERT(!has_regions());
	ElementList moved;
	moved.swap(children);
	for (ElementList::iterator i = moved.begin(); i != moved.end(); i++) {
		(*i)->update_parent(region);
		region->add_element(*i);
	}
	region->update_geometry(region_rect);
	region_rect = Rect();
	add_element(region);
}

std::vector<const State*> State::get_substates() const
{
	ElementTypes types = { elementSimpleState,
						   elementCompositeState };
	std::vector<const State*> result;
	ConstElementList states = find_elements_by_types(types);
	for (ConstElementList::const_iterator i = states.begin(); i != states.end(); i++) {
		result.push_back(static_cast<const State*>(*i));
	}
	return result;
}

std::vector<State*> State::get_substates()
{
	ElementTypes types = { elementSimpleState,
						   elementCompositeState };
	std::vector<State*> result;
	ElementList states = find_elements_by_types(types);
	for (ElementList::const_iterator i = states.begin(); i != states.end(); i++) {
		result.push_back(static_cast<State*>(*i));
	}
	return result;
}

void State::update_state_type()
{
	if (has_children()) {
		this->set_type(elementCompositeState);
	} else {
		this->set_type(elementSimpleState);
		/* the writer emits a region for the children only */
		region_rect = Rect();
	}
}

static CyberiadaAction* to_action(const Action& a)
{
	if (!a.is_empty_transition()) {
		CyberiadaActionType at;
		if (a.get_type() == actionEntry) {
			at = cybActionEntry;
		} else if (a.get_type() == actionExit) {
			at = cybActionExit;
		} else if (a.get_type() == actionDo) {
			at = cybActionDo;
		} else {
			CYB_ASSERT(a.get_type() == actionTransition);
			at = cybActionTransition;
		}
		CyberiadaAction* action = cyberiada_new_action(at,
													   a.get_trigger().c_str(),
													   a.get_guard().c_str(),
													   a.get_behavior().c_str());
		action->propagation = CyberiadaEventPropagation(a.get_propagation());
		return action;
	}
	return NULL;
}

static CyberiadaAction* to_action(const std::vector<Action>& actions)
{
	CyberiadaAction* node_actions = NULL;
	if (actions.size() > 0) {
		for (std::vector<Action>::const_iterator i = actions.begin(); i != actions.end(); i++) {
			const Action& a = *i;
			CyberiadaActionType at;
			if (a.get_type() == actionEntry) {
				at = cybActionEntry;
			} else if (a.get_type() == actionExit) {
				at = cybActionExit;
			} else if (a.get_type() == actionDo) {
				at = cybActionDo;
			} else {
				CYB_ASSERT(a.get_type() == actionTransition);
				at = cybActionTransition;
			}
			CyberiadaAction* action = cyberiada_new_action(at,
														   a.get_trigger().c_str(),
														   a.get_guard().c_str(),
														   a.get_behavior().c_str());
			action->propagation = CyberiadaEventPropagation(a.get_propagation());
			if (node_actions) {
				CyberiadaAction* last_a = node_actions;
				while (last_a->next) last_a = last_a->next;
				last_a->next = action;
			} else {
				node_actions = action;
			}
		}
	}
	return node_actions;
}

template<typename T>
static
ActionsDiffFlags compare_two_actions(const T& a1, const T& a2)
{
	CyberiadaAction* this_a = to_action(a1);
	CyberiadaAction* comp_a = to_action(a2);

	int flags = 0;
	int result = cyberiada_compare_node_actions(this_a, comp_a, &flags);
	if (result != CYBERIADA_NO_ERROR) {
		if (this_a) cyberiada_destroy_action(this_a);
		if (comp_a) cyberiada_destroy_action(comp_a);
		throw CybMLException("Error while comparing actions, res: " +
							 std::to_string(result));
	}
	if (this_a) cyberiada_destroy_action(this_a);
	if (comp_a) cyberiada_destroy_action(comp_a);
	return ActionsDiffFlags(flags);
}

ActionsDiffFlags State::compare_actions(const State& s) const
{
	return compare_two_actions(actions, s.get_actions());
}

CyberiadaNode* State::to_node() const
{
	CyberiadaNode* node = ElementCollection::to_node();

	if (has_actions()) {
		node->actions = to_action(actions);
	}

	if (is_collapsed()) {
		node->collapsed_flag = 1;
	}
	
	if (node->children && !has_regions()) {
		std::string region_node_id = get_id() + REGION_NAME_SUFFIX;
		CyberiadaNode* region_node = cyberiada_new_node(region_node_id.c_str());
		region_node->type = cybNodeRegion;
		region_node->children = node->children;
		region_node->parent = node;
		if (region_rect.valid) {
			region_node->geometry_rect = region_rect.c_rect();
		}
		for (CyberiadaNode* n = region_node->children; n; n = n->next) {
			n->parent = region_node;
		}
		node->children = region_node;
	}
	
	return node;
}

Element* State::copy(Element* _parent) const
{
	State* s = new State(_parent, get_id(), get_name(), get_geometry_rect(), get_region_geometry_rect(), get_color());
	if (has_formal_name()) {
		s->set_formal_name(get_formal_name());
	}
	s->copy_elements(*this);
	s->actions = actions;
	s->collapsed = collapsed;
	s->update_state_type();
	return s;
}

std::ostream& State::dump(std::ostream& os) const
{
	Element::dump(os);
	if (has_actions()) {
		os << ", actions: {";
		for (std::vector<Action>::const_iterator i = actions.begin(); i != actions.end(); i++) {
			os << "a {" << *i << "}";
			if (std::next(i) != actions.end()) {
				os << ", ";
			}
		}
		os << "}";
	}
	ElementCollection::dump(os);
	if (region_rect.valid) {
		os << ", region: " << region_rect;
	}
	os << "}";
	return os;
}

// -----------------------------------------------------------------------------
// Submachine state
// -----------------------------------------------------------------------------

SubmachineState::SubmachineState(Element* _parent, const ID& _id, const Name& _name, const ID& _reference,
								 const Rect& r, const Color& _color):
	State(_parent, _id, _name, r, Rect(), _color), reference(_reference)
{
	set_type(elementSubmachineState);
}

SubmachineState::SubmachineState(const SubmachineState& ss):
	State(ss), reference(ss.reference)
{
	set_type(elementSubmachineState);
}

void SubmachineState::add_element(Element* e)
{
	ElementCollection::add_element(e);
}

void SubmachineState::remove_element(const ID& _id)
{
	ElementCollection::remove_element(_id);
}

CyberiadaNode* SubmachineState::to_node() const
{
	CyberiadaNode* node = ElementCollection::to_node();
	node->link = cyberiada_new_link(reference.c_str());
	return node;
}

Element* SubmachineState::copy(Element* _parent) const
{
	SubmachineState* ss = new SubmachineState(_parent, get_id(), get_name(), reference,
											  get_geometry_rect(), get_color());
	ss->copy_elements(*this);
	return ss;
}

std::ostream& SubmachineState::dump(std::ostream& os) const
{
	Element::dump(os);
	os << ", submachine: '" << reference << "'";
	ElementCollection::dump(os);
	os << "}";
	return os;
}

// -----------------------------------------------------------------------------
// Transition
// -----------------------------------------------------------------------------

Transition::Transition(Element* _parent, TransitionType ttype,
					   const ID& _id, const ID& _source_id, const ID& _target_id,
					   const Action& _action, const Polyline& pl, const Point& sp, const Point& tp,
					   const Point& label_p, const Rect& label_r, const Color& c):
	Element(_parent, elementTransition, _id), transition_type(ttype), source_id(_source_id), target_id(_target_id), action(_action),
	source_point(sp), target_point(tp), label_point(label_p), label_rect(label_r), polyline(pl), color(c)
{
}

Transition::Transition(const Transition& t):
	Element(t), transition_type(t.transition_type), source_id(t.source_id), target_id(t.target_id), action(t.action),
	source_point(t.source_point), target_point(t.target_point), label_point(t.label_point),
	label_rect(t.label_rect), polyline(t.polyline), color(t.color)
{
}

CyberiadaEdge* Transition::to_edge() const
{
	CYB_ASSERT(!source_id.empty());
	CYB_ASSERT(!target_id.empty());
	CyberiadaEdge* edge = cyberiada_new_edge(get_id().c_str(),
											 source_id.c_str(),
											 target_id.c_str(),
											 transition_type == transitionExternal);
	edge->type = cybEdgeLocalTransition;
	if (has_action()) {
		edge->action = to_action(action);
	}
	if (has_geometry()) {
		if (source_point.valid) {
			edge->geometry_source_point = source_point.c_point();
		}
		if (target_point.valid) {
			edge->geometry_target_point = target_point.c_point();
		}
		if (label_point.valid) {
			edge->geometry_label_point = label_point.c_point();
		}
		if (label_rect.valid) {
			edge->geometry_label_rect = label_rect.c_rect();
		}
		if (has_polyline()) {
			edge->geometry_polyline = polyline.c_polyline();
		}
	}
	if (has_color()) {
		cyberiada_copy_string(&(edge->color), &(edge->color_len), color.c_str());
	}
	return edge;
}

Rect Transition::get_bound_rect(const Document& d) const
{
	Rect r;
	if (has_geometry() && has_polyline()) {
		r.expand(polyline, d);
	}
	return r;
}

void Transition::update(const Point &source, const Point &target)
{
    source_point = source;
    target_point = target;
}

void Transition::update(const Polyline &pl)
{
    polyline = pl;
}

void Transition::update(const ID &source, const ID &target)
{
    source_id = source;
    target_id = target;
}

void Transition::update_label(const Point &_label_point)
{
    label_point = _label_point;
    label_rect = Rect();
}

void Transition::update_label(const Rect &_label_rect)
{
    label_rect = _label_rect;
    label_point = Point();
}

void Transition::clean_geometry()
{
	source_point = Point();
	target_point = Point();
	label_point = Point();
	label_rect = Rect();
	polyline.clear();
	CYB_ASSERT(!has_geometry());
}

void Transition::round_geometry()
{
	if (has_geometry()) {
		source_point.round();
		target_point.round();
		label_point.round();
		label_rect.round();
		polyline.round();
	}
}

ActionsDiffFlags Transition::compare_actions(const Transition& t) const
{
	return compare_two_actions(action, t.get_action());
}

Element* Transition::copy(Element* _parent) const
{
	return new Transition(_parent, transition_type, get_id(), source_id, target_id, action,
						  polyline, source_point, target_point, label_point,
						  label_rect, get_color());
}

std::ostream& Transition::dump(std::ostream& os) const
{
	Element::dump(os);
	os << ", type: " << (transition_type == transitionExternal ? "ext" : "loc");
	os << ", source: '" << source_id << "'";
	os << ", target: '" << target_id << "'";
	if (has_action()) {
		os << ", action: {";
		os << action;
		os << "}";
	}
	if (has_geometry()) {
		if (source_point.valid) {
			os << ", sp: " << source_point;
		}
		if (target_point.valid) {
			os << ", tp: " << target_point;
		}
		if (label_point.valid) {
			os << ", label: " << label_point;
		} else if (label_rect.valid) {
			os << ", rect: " << label_rect;
		}
		if (has_polyline()) {
			os << ", polyline: " << polyline;
		}
		if (has_color()) {
			os << ", color: " << color;
		}
	}
	os << "}";
	return os;
}

// -----------------------------------------------------------------------------
// State Machine
// -----------------------------------------------------------------------------
StateMachine::StateMachine(Element* _parent, const ID& _id, const Name& _name, const Rect& r):
	ElementCollection(_parent, elementSM, _id, _name, r)
{	
}

StateMachine::StateMachine(const StateMachine& sm):
	ElementCollection(sm)
{
}

std::vector<const Comment*> StateMachine::get_comments() const
{
	ElementTypes types = { elementComment,
						   elementFormalComment };
	std::vector<const Comment*> result;
	ConstElementList comments = find_elements_by_types(types);
	for (ConstElementList::const_iterator i = comments.begin(); i != comments.end(); i++) {
		result.push_back(static_cast<const Comment*>(*i));
	}
	return result;
}

std::vector<Comment*> StateMachine::get_comments()
{
	ElementTypes types = { elementComment,
						   elementFormalComment };
	std::vector<Comment*> result;
	ElementList comments = find_elements_by_types(types);
	for (ElementList::iterator i = comments.begin(); i != comments.end(); i++) {
		result.push_back(static_cast<Comment*>(*i));
	}
	return result;
}

std::vector<const Transition*> StateMachine::get_transitions() const
{
	std::vector<const Transition*> result;
	ConstElementList transitions = find_elements_by_type(elementTransition);
	for (ConstElementList::const_iterator i = transitions.begin(); i != transitions.end(); i++) {
		result.push_back(static_cast<const Transition*>(*i));
	}
	return result;
}

std::vector<Transition*> StateMachine::get_transitions()
{
	std::vector<Transition*> result;
	ElementList transitions = find_elements_by_type(elementTransition);
	for (ElementList::iterator i = transitions.begin(); i != transitions.end(); i++) {
		result.push_back(static_cast<Transition*>(*i));
	}
	return result;
}

Rect StateMachine::get_bound_rect(const Document& d) const
{
	/* the explicit SM border is the bounding rect of the state machine */
	if (has_geometry()) {
		return get_geometry_rect();
	}
	return ElementCollection::get_bound_rect(d);
}

bool Document::check_geometry() const
{
	/* the content of a state machine with the explicit border must fit
	   the border: the union of the border and the content equals the
	   border for a well-formed diagram */
	for (ElementList::const_iterator i = children.begin(); i != children.end(); i++) {
		if ((*i)->get_type() != elementSM) continue;
		const StateMachine* sm = static_cast<const StateMachine*>(*i);
		if (!sm->has_geometry()) continue;
		/* comments may sit outside the border, so they are not part of the fit */
		Rect u = sm->ElementCollection::get_bound_rect(*this, true);
		if (u.valid && !u.almost_equal(sm->get_geometry_rect())) {
			return false;
		}
	}
	return true;
}

void StateMachine::from_sm(const CyberiadaSM* sm, Element** metainfo_element)
{
	if (sm) {
		if (sm->nodes && sm->nodes->children) {
			import_nodes_recursively(sm->nodes->children, metainfo_element);
		}
		if (sm->edges) { 
			import_edges(sm->edges);
		}
	}
}

CyberiadaSM* StateMachine::to_sm() const
{
	CyberiadaSM* new_sm = cyberiada_new_sm();
	new_sm->nodes = to_node(Point(0.0, 0.0)); // center_point ?
	export_edges(&(new_sm->edges), new_sm);
	return new_sm;
}

CyberiadaNode* StateMachine::to_node(const Point& center) const
{
	CyberiadaNode* node = ElementCollection::to_node();
	CYB_ASSERT(node != NULL);
	if (node->geometry_rect) {
		return node;
	}
	// move center only if SM has no geometry
	for (CyberiadaNode* n = node->children; n; n = n->next) {
		if (n->geometry_point) {
			n->geometry_point->x += center.x;
			n->geometry_point->y += center.y;			
		}
		if (n->geometry_rect) {
			n->geometry_rect->x += center.x;
			n->geometry_rect->y += center.y;			
		}		
	}
	return node;
}

Element* StateMachine::copy(Element* _parent) const
{
	 StateMachine* sm = new StateMachine(*this);
	 sm->update_parent(_parent);
	 return sm;
}

std::ostream& StateMachine::dump(std::ostream& os) const
{
	Element::dump(os);
	ElementCollection::dump(os);
	os << "}";
	return os;
}

void StateMachine::import_edges(CyberiadaEdge* edges)
{
	for (CyberiadaEdge* e = edges; e; e = e->next) {
		if (e->type != cybEdgeComment) {
			import_edge(e);
		}
	}
	// the comment subject may refer to a transition (8.5), import the comments last
	for (CyberiadaEdge* e = edges; e; e = e->next) {
		if (e->type == cybEdgeComment) {
			import_edge(e);
		}
	}
}

// the geometry and the colour of an edge
struct EdgeGeometry {
	Point    source_point;
	Point    target_point;
	Point    label_point;
	Rect     label_rect;
	Polyline polyline;
	Color    color;

	explicit EdgeGeometry(const CyberiadaEdge* e)
	{
		if (e->geometry_source_point) {
			source_point = Point(e->geometry_source_point);
		}
		if (e->geometry_target_point) {
			target_point = Point(e->geometry_target_point);
		}
		if (e->geometry_label_point) {
			label_point = Point(e->geometry_label_point);
		}
		if (e->geometry_label_rect) {
			label_rect = Rect(e->geometry_label_rect);
		}
		for (CyberiadaPolyline* pl = e->geometry_polyline; pl; pl = pl->next) {
			polyline.push_back(Point(pl->point.x, pl->point.y));
		}
		if (e->color) {
			color = Color(e->color);
		}
	}
};

// a comment link becomes a subject of its comment
static void import_comment_link(ElementCollection* root, const CyberiadaEdge* e)
{
	CYB_ASSERT(e->id);
	Element* source_element = root->find_element_by_id(e->source_id);
	CYB_ASSERT(source_element);
	Element* target_element = root->find_element_by_id(e->target_id);
	CYB_ASSERT(target_element);
	CYB_ASSERT(source_element->get_type() == elementComment ||
			   source_element->get_type() == elementFormalComment);
	CYB_ASSERT(e->comment_subject);

	EdgeGeometry g(e);
	Comment* comment = static_cast<Comment*>(source_element);
	if (e->comment_subject->type == cybCommentSubjectNode) {
		comment->add_subject(CommentSubject(e->id, target_element, g.source_point, g.target_point, g.polyline));
	} else {
		CommentSubjectType cst;
		if (e->comment_subject->type == cybCommentSubjectNameFragment) {
			cst = commentSubjectName;
		} else if (e->comment_subject->type == cybCommentSubjectDataFragment) {
			cst = commentSubjectData;
		} else {
			throw CybMLException("Unsupported comment subject type " + std::to_string(e->comment_subject->type));
		}
		CYB_ASSERT(e->comment_subject->fragment);
		comment->add_subject(CommentSubject(e->id, target_element, cst, e->comment_subject->fragment,
											g.source_point, g.target_point, g.polyline));
	}
}

static void append_edges(CyberiadaEdge** edges, CyberiadaEdge* edge)
{
	if (*edges) {
		CyberiadaEdge* e = *edges;
		while (e->next) e = e->next;
		e->next = edge;
	} else {
		*edges = edge;
	}
}

// the end pointers of the exported edges
static void resolve_edge_ends(CyberiadaEdge* edges, const CyberiadaSM* new_sm)
{
	for (CyberiadaEdge* edge = edges; edge; edge = edge->next) {
		edge->source = cyberiada_graph_find_node_by_id(new_sm->nodes, edge->source_id);
		edge->target = cyberiada_graph_find_node_by_id(new_sm->nodes, edge->target_id);
		if (!edge->target && edge->type == cybEdgeComment) {
			// the comment subject refers to a transition or a connection (8.5)
			for (CyberiadaEdge* t = edges; t; t = t->next) {
				if (t != edge && t->id && String(t->id) == String(edge->target_id)) {
					edge->target_edge = t;
					break;
				}
			}
		}
	}
}

void StateMachine::import_edge(CyberiadaEdge* e)
{
	CYB_ASSERT(e->id);

	if (e->type == cybEdgeComment) {
		import_comment_link(this, e);
		return ;
	}
	if (e->type != cybEdgeExternalTransition && e->type != cybEdgeLocalTransition) {
		throw CybMLException("Unsupported edge type " + std::to_string(e->type));
	}
	CYB_ASSERT(find_element_by_id(e->source_id));
	CYB_ASSERT(find_element_by_id(e->target_id));

	EdgeGeometry g(e);
	Action action;
	if (e->action) {
		action = Action(e->action->trigger, e->action->guard, e->action->behavior,
						EventPropagation(e->action->propagation));
	}
	add_element(new Transition(this, e->type == cybEdgeExternalTransition ? transitionExternal: transitionLocal,
							   e->id, e->source_id, e->target_id,
							   action, g.polyline, g.source_point, g.target_point, g.label_point,
							   g.label_rect, g.color));
}

void StateMachine::export_edges(CyberiadaEdge** edges, const CyberiadaSM* new_sm) const
{
	std::vector<const Transition*> transitions = get_transitions();
	for (std::vector<const Transition*>::const_iterator i = transitions.begin(); i != transitions.end(); i++) {
		append_edges(edges, (*i)->to_edge());
	}
	std::vector<const Comment*> comments = get_comments();
	for (std::vector<const Comment*>::const_iterator j = comments.begin(); j != comments.end(); j++) {
		append_edges(edges, (*j)->subjects_to_edges());
	}
	resolve_edge_ends(*edges, new_sm);
}

SMIsomorphismResult StateMachine::check_isomorphism(const StateMachine& sm,
													bool ignore_comments, bool require_initial) const
{
	return check_isomorphism_details(sm, ignore_comments, require_initial);
}

SMIsomorphismResult StateMachine::check_isomorphism_details(const StateMachine& sm,
															bool ignore_comments, bool require_initial,
															ID* new_initial,
															std::vector<ID>* diff_nodes_first,
															std::vector<ID>* diff_nodes_second,
															std::vector<SMIsomorphismFlagsResult>* diff_nodes_flags,
															std::vector<ID>* new_nodes,
															std::vector<ID>* missing_nodes,
															std::vector<ID>* diff_edges_first,
															std::vector<ID>* diff_edges_second,
															std::vector<SMIsomorphismFlagsResult>* diff_edges_flags,
															std::vector<ID>* new_edges,
															std::vector<ID>* missing_edges) const
{
	int res;

	if (children_count() == 0 || sm.children_count() == 0) {
		throw ParametersException("Empty state machines are not allowed for isomorphism check");
	}

	CyberiadaSM* sm1 = to_sm();
	CyberiadaSM* sm2 = sm.to_sm();

	CyberiadaIsomorphismResult iso;
	int result_flags = 0;

	res = cyberiada_check_sm_isomorphism(sm1, sm2, ignore_comments, require_initial, &iso);
	if (res == CYBERIADA_NO_ERROR) {

		result_flags = iso.flags;

		if (new_initial && iso.new_initial) {
			*new_initial = ID(iso.new_initial->id);
		}

		if (diff_nodes_first || diff_nodes_second || diff_nodes_flags) {
			if (diff_nodes_first) diff_nodes_first->clear();
			if (diff_nodes_second) diff_nodes_second->clear();
			if (diff_nodes_flags) diff_nodes_flags->clear();
			for (size_t i = 0; i < iso.diff_nodes_size; i++) {
				if (diff_nodes_first) {
					diff_nodes_first->push_back(iso.diff_nodes[i].n1->id);
				}
				if (diff_nodes_second) {
					diff_nodes_second->push_back(iso.diff_nodes[i].n2->id);
				}
				if (diff_nodes_flags) {
					diff_nodes_flags->push_back(SMIsomorphismFlagsResult(iso.diff_nodes_flags[i]));
				}
			}
		}

		if (new_nodes) {
			new_nodes->clear();
			for (size_t i = 0; i < iso.new_nodes_size; i++) {
				new_nodes->push_back(iso.new_nodes[i]->id);
			}
		}

		if (missing_nodes) {
			missing_nodes->clear();
			for (size_t i = 0; i < iso.missing_nodes_size; i++) {
				missing_nodes->push_back(iso.missing_nodes[i]->id);
			}
		}

		if (diff_edges_first || diff_edges_second || diff_edges_flags) {
			if (diff_edges_first) diff_edges_first->clear();
			if (diff_edges_second) diff_edges_second->clear();
			if (diff_edges_flags) diff_edges_flags->clear();
			for (size_t i = 0; i < iso.diff_edges_size; i++) {
				if (diff_edges_first) {
					diff_edges_first->push_back(iso.diff_edges[i].e1->id);
				}
				if (diff_edges_second) {
					diff_edges_second->push_back(iso.diff_edges[i].e2->id);
				}
				if (diff_edges_flags) {
					diff_edges_flags->push_back(SMIsomorphismFlagsResult(iso.diff_edges_flags[i]));
				}
			}
		}

		if (new_edges) {
			new_edges->clear();
			for (size_t i = 0; i < iso.new_edges_size; i++) {
				new_edges->push_back(iso.new_edges[i]->id);
			}
		}

		if (missing_edges) {
			missing_edges->clear();
			for (size_t i = 0; i < iso.missing_edges_size; i++) {
				missing_edges->push_back(iso.missing_edges[i]->id);
			}
		}

		cyberiada_cleanup_isomorphism_result(&iso);
	}

	cyberiada_destroy_sm(sm1);
	cyberiada_destroy_sm(sm2);

	CYB_CHECK_RESULT(res);

	return SMIsomorphismResult(result_flags);
}

// -----------------------------------------------------------------------------
// The revision diff
// -----------------------------------------------------------------------------

static void diff_c_options(const DiffOptions& options, CyberiadaDiffOptions* c_options)
{
	cyberiada_default_diff_options(c_options);
	if (options.geometry) {
		c_options->flags |= CYBERIADA_DIFF_OPTION_GEOMETRY;
	}
	if (!options.comments) {
		c_options->flags |= CYBERIADA_DIFF_OPTION_IGNORE_COMMENTS;
	}
	c_options->geometry_tolerance = options.tolerance;
}

static ID diff_id(const char* id)
{
	return id ? ID(id) : ID();
}

static ID diff_link_comment(const CyberiadaEdge* edge)
{
	return (edge && edge->type == cybEdgeComment && edge->source) ? diff_id(edge->source->id) : ID();
}

static StateMachineDiff diff_from_c(const CyberiadaSMDiff* d)
{
	StateMachineDiff result;
	result.first = (d->sm1 && d->sm1->nodes) ? diff_id(d->sm1->nodes->id) : ID();
	result.second = (d->sm2 && d->sm2->nodes) ? diff_id(d->sm2->nodes->id) : ID();
	result.flags = d->flags;
	for (size_t i = 0; i < d->nodes_size; i++) {
		const CyberiadaNodeDiff* n = d->nodes + i;
		ElementDiff e;
		e.kind = diffKindNode;
		e.first = n->n1 ? diff_id(n->n1->id) : ID();
		e.second = n->n2 ? diff_id(n->n2->id) : ID();
		e.flags = n->flags;
		e.actions = n->action_flags;
		result.elements.push_back(e);
	}
	for (size_t i = 0; i < d->edges_size; i++) {
		const CyberiadaEdgeDiff* ed = d->edges + i;
		const CyberiadaEdge* edge = ed->e1 ? ed->e1 : ed->e2;
		ElementDiff e;
		if (edge && edge->type == cybEdgeComment) {
			e.kind = diffKindCommentLink;
		} else if (edge && edge->type == cybEdgeConnection) {
			e.kind = diffKindConnection;
		} else {
			e.kind = diffKindTransition;
		}
		e.first = ed->e1 ? diff_id(ed->e1->id) : ID();
		e.second = ed->e2 ? diff_id(ed->e2->id) : ID();
		e.first_comment = diff_link_comment(ed->e1);
		e.second_comment = diff_link_comment(ed->e2);
		e.flags = ed->flags;
		e.actions = 0;
		result.elements.push_back(e);
	}
	return result;
}

static const Document* diff_document_of(const Element* element)
{
	while (element && element->get_parent()) {
		element = element->get_parent();
	}
	return dynamic_cast<const Document*>(element);
}

StateMachineDiff StateMachine::diff(const StateMachine& sm) const
{
	return diff(sm, DiffOptions());
}

StateMachineDiff StateMachine::diff(const StateMachine& sm, const DiffOptions& options) const
{
	if (options.geometry) {
		const Document* d1 = diff_document_of(this);
		const Document* d2 = diff_document_of(&sm);
		if (d1 && d2 && d1->has_geometry() && d2->has_geometry() &&
			d1->get_geometry_format() != d2->get_geometry_format()) {
			throw ParametersException("The geometry of the state machines of different geometry formats compared");
		}
	}

	CyberiadaDiffOptions c_options;
	diff_c_options(options, &c_options);
	CyberiadaSM* sm1 = to_sm();
	CyberiadaSM* sm2 = sm.to_sm();
	CyberiadaSMDiff d;
	StateMachineDiff result;

	int res = cyberiada_diff_sms(sm1, sm2, &c_options, &d);
	if (res == CYBERIADA_NO_ERROR) {
		result = diff_from_c(&d);
		cyberiada_cleanup_sm_diff(&d);
	}

	cyberiada_destroy_sm(sm1);
	cyberiada_destroy_sm(sm2);

	CYB_CHECK_RESULT(res);

	return result;
}

// -----------------------------------------------------------------------------
// Architecture documents (EXT-ARCH)
// -----------------------------------------------------------------------------

static const String EMPTY_RECORD_VALUE;

bool RecordHolder::has_record(const String& name) const
{
	for (Records::const_iterator i = records.begin(); i != records.end(); i++) {
		if (i->name == name) {
			return true;
		}
	}
	return false;
}

const String& RecordHolder::get_record(const String& name) const
{
	for (Records::const_iterator i = records.begin(); i != records.end(); i++) {
		if (i->name == name) {
			return i->value;
		}
	}
	throw NotFoundException("No record " + name);
}

const String& RecordHolder::record_value(const String& name) const
{
	for (Records::const_iterator i = records.begin(); i != records.end(); i++) {
		if (i->name == name) {
			return i->value;
		}
	}
	return EMPTY_RECORD_VALUE;
}

void RecordHolder::set_record(const String& name, const String& value)
{
	if (name.empty()) {
		throw ParametersException("Empty record name");
	}
	for (Records::iterator i = records.begin(); i != records.end(); i++) {
		if (i->name == name) {
			i->value = value;
			return ;
		}
	}
	Record r;
	r.name = name;
	r.value = value;
	records.push_back(r);
}

void RecordHolder::remove_record(const String& name)
{
	for (Records::iterator i = records.begin(); i != records.end(); i++) {
		if (i->name == name) {
			records.erase(i);
			return ;
		}
	}
	throw NotFoundException("No record " + name);
}

std::ostream& RecordHolder::dump_records(std::ostream& os) const
{
	if (!records.empty()) {
		os << ", records: {";
		for (Records::const_iterator i = records.begin(); i != records.end(); i++) {
			os << "'" << i->name << "': '" << i->value << "'";
			if (std::next(i) != records.end()) {
				os << ", ";
			}
		}
		os << "}";
	}
	return os;
}

// a collection always has a name: an empty one is no dName of the node
static void arch_drop_empty_title(CyberiadaNode* node)
{
	if (node->title && !*(node->title)) {
		free(node->title);
		node->title = NULL;
		node->title_len = 0;
	}
}

Port::Port(Element* _parent, const ID& _id, const Point& p, const Color& _color):
	Vertex(_parent, elementPort, _id, p, _color)
{
}

Port::Port(Element* _parent, const ID& _id, const Name& _name, const Point& p, const Color& _color):
	Vertex(_parent, elementPort, _id, _name, p, _color)
{
}

Element* Port::copy(Element* _parent) const
{
	Port* port = new Port(*this);
	port->update_parent(_parent);
	return port;
}

Junction::Junction(Element* _parent, const ID& _id, const Point& p, const Color& _color):
	Vertex(_parent, elementJunction, _id, p, _color)
{
}

Junction::Junction(Element* _parent, const ID& _id, const Name& _name, const Point& p, const Color& _color):
	Vertex(_parent, elementJunction, _id, _name, p, _color)
{
}

Element* Junction::copy(Element* _parent) const
{
	Junction* junction = new Junction(*this);
	junction->update_parent(_parent);
	return junction;
}

ArchElement::ArchElement(Element* _parent, const ID& _id, const Name& _name, const Rect& r, const Color& _color):
	ElementCollection(_parent, elementArchElement, _id, _name, r, _color)
{
}

ArchElement::ArchElement(const ArchElement& e):
	ElementCollection(e), RecordHolder(e)
{
}

std::vector<const Port*> ArchElement::get_ports() const
{
	std::vector<const Port*> result;
	for (ElementList::const_iterator i = children.begin(); i != children.end(); i++) {
		if ((*i)->get_type() == elementPort) {
			result.push_back(static_cast<const Port*>(*i));
		}
	}
	return result;
}

std::vector<Port*> ArchElement::get_ports()
{
	std::vector<Port*> result;
	for (ElementList::iterator i = children.begin(); i != children.end(); i++) {
		if ((*i)->get_type() == elementPort) {
			result.push_back(static_cast<Port*>(*i));
		}
	}
	return result;
}

CyberiadaNode* ArchElement::to_node() const
{
	CyberiadaNode* node = ElementCollection::to_node();
	arch_drop_empty_title(node);
	node->records = records_to_c(records);
	return node;
}

Element* ArchElement::copy(Element* _parent) const
{
	ArchElement* e = new ArchElement(*this);
	e->update_parent(_parent);
	return e;
}

std::ostream& ArchElement::dump(std::ostream& os) const
{
	Element::dump(os);
	dump_records(os);
	ElementCollection::dump(os);
	os << "}";
	return os;
}

Level::Level(Element* _parent, const ID& _id, const Name& _name, const Rect& r, const Color& _color):
	ElementCollection(_parent, elementLevel, _id, _name, r, _color)
{
}

Level::Level(const Level& l):
	ElementCollection(l), RecordHolder(l)
{
}

CyberiadaNode* Level::to_node() const
{
	CyberiadaNode* node = ElementCollection::to_node();
	arch_drop_empty_title(node);
	node->records = records_to_c(records);
	return node;
}

Element* Level::copy(Element* _parent) const
{
	Level* l = new Level(*this);
	l->update_parent(_parent);
	return l;
}

std::ostream& Level::dump(std::ostream& os) const
{
	Element::dump(os);
	dump_records(os);
	ElementCollection::dump(os);
	os << "}";
	return os;
}

Connection::Connection(Element* _parent, const ID& _id, const ID& _source_id, const ID& _target_id,
					   const Polyline& pl, const Point& sp, const Point& tp,
					   const Point& label_p, const Rect& label_r, const Color& c):
	Element(_parent, elementConnection, _id), source_id(_source_id), target_id(_target_id),
	source_point(sp), target_point(tp), label_point(label_p), label_rect(label_r), polyline(pl), color(c)
{
}

CyberiadaEdge* Connection::to_edge() const
{
	CYB_ASSERT(!source_id.empty());
	CYB_ASSERT(!target_id.empty());
	CyberiadaEdge* edge = cyberiada_new_edge(get_id().c_str(), source_id.c_str(), target_id.c_str(), 0);
	edge->type = cybEdgeConnection;
	edge->records = records_to_c(records);
	if (source_point.valid) {
		edge->geometry_source_point = source_point.c_point();
	}
	if (target_point.valid) {
		edge->geometry_target_point = target_point.c_point();
	}
	if (label_point.valid) {
		edge->geometry_label_point = label_point.c_point();
	}
	if (label_rect.valid) {
		edge->geometry_label_rect = label_rect.c_rect();
	}
	if (has_polyline()) {
		edge->geometry_polyline = polyline.c_polyline();
	}
	if (has_color()) {
		cyberiada_copy_string(&(edge->color), &(edge->color_len), color.c_str());
	}
	return edge;
}

Rect Connection::get_bound_rect(const Document& d) const
{
	Rect r;
	if (has_polyline()) {
		r.expand(polyline, d);
	}
	return r;
}

void Connection::update(const Point& source, const Point& target)
{
	source_point = source;
	target_point = target;
}

void Connection::update(const Polyline& pl)
{
	polyline = pl;
}

void Connection::update(const ID& source, const ID& target)
{
	source_id = source;
	target_id = target;
}

void Connection::update_label(const Point& _label_point)
{
	label_point = _label_point;
	label_rect = Rect();
}

void Connection::update_label(const Rect& _label_rect)
{
	label_rect = _label_rect;
	label_point = Point();
}

void Connection::clean_geometry()
{
	source_point = Point();
	target_point = Point();
	label_point = Point();
	label_rect = Rect();
	polyline.clear();
	CYB_ASSERT(!has_geometry());
}

void Connection::round_geometry()
{
	if (has_geometry()) {
		source_point.round();
		target_point.round();
		label_point.round();
		label_rect.round();
		polyline.round();
	}
}

Element* Connection::copy(Element* _parent) const
{
	Connection* c = new Connection(*this);
	c->update_parent(_parent);
	return c;
}

std::ostream& Connection::dump(std::ostream& os) const
{
	Element::dump(os);
	os << ", source: '" << source_id << "'";
	os << ", target: '" << target_id << "'";
	dump_records(os);
	if (source_point.valid) {
		os << ", sp: " << source_point;
	}
	if (target_point.valid) {
		os << ", tp: " << target_point;
	}
	if (label_point.valid) {
		os << ", label: " << label_point;
	} else if (label_rect.valid) {
		os << ", rect: " << label_rect;
	}
	if (has_polyline()) {
		os << ", polyline: " << polyline;
	}
	if (has_color()) {
		os << ", color: " << color;
	}
	os << "}";
	return os;
}

Architecture::Architecture(Element* _parent, const ID& _id, const Name& _name, const Rect& r):
	ElementCollection(_parent, elementArchitecture, _id, _name, r)
{
}

Architecture::Architecture(const Architecture& a):
	ElementCollection(a)
{
}

std::vector<const Comment*> Architecture::get_comments() const
{
	ElementTypes types = { elementComment, elementFormalComment };
	std::vector<const Comment*> result;
	ConstElementList comments = find_elements_by_types(types);
	for (ConstElementList::const_iterator i = comments.begin(); i != comments.end(); i++) {
		result.push_back(static_cast<const Comment*>(*i));
	}
	return result;
}

std::vector<Comment*> Architecture::get_comments()
{
	ElementTypes types = { elementComment, elementFormalComment };
	std::vector<Comment*> result;
	ElementList comments = find_elements_by_types(types);
	for (ElementList::iterator i = comments.begin(); i != comments.end(); i++) {
		result.push_back(static_cast<Comment*>(*i));
	}
	return result;
}

std::vector<const Connection*> Architecture::get_connections() const
{
	std::vector<const Connection*> result;
	for (ElementList::const_iterator i = children.begin(); i != children.end(); i++) {
		if ((*i)->get_type() == elementConnection) {
			result.push_back(static_cast<const Connection*>(*i));
		}
	}
	return result;
}

std::vector<Connection*> Architecture::get_connections()
{
	std::vector<Connection*> result;
	for (ElementList::iterator i = children.begin(); i != children.end(); i++) {
		if ((*i)->get_type() == elementConnection) {
			result.push_back(static_cast<Connection*>(*i));
		}
	}
	return result;
}

Rect Architecture::get_bound_rect(const Document& d) const
{
	if (has_geometry()) {
		return get_geometry_rect();
	}
	return ElementCollection::get_bound_rect(d);
}

void Architecture::from_sm(const CyberiadaSM* sm, Element** metainfo_element)
{
	if (sm) {
		if (sm->nodes && sm->nodes->children) {
			import_nodes_recursively(sm->nodes->children, metainfo_element);
		}
		if (sm->edges) {
			import_edges(sm->edges);
		}
	}
}

void Architecture::import_edges(CyberiadaEdge* edges)
{
	for (CyberiadaEdge* e = edges; e; e = e->next) {
		if (e->type == cybEdgeComment) {
			continue;
		}
		if (e->type != cybEdgeConnection) {
			throw CybMLException("Unsupported edge type " + std::to_string(e->type) + " in an architecture");
		}
		CYB_ASSERT(e->id);
		CYB_ASSERT(find_element_by_id(e->source_id));
		CYB_ASSERT(find_element_by_id(e->target_id));
		EdgeGeometry g(e);
		Connection* c = new Connection(this, e->id, e->source_id, e->target_id, g.polyline,
									   g.source_point, g.target_point, g.label_point, g.label_rect, g.color);
		c->set_records(records_from_c(e->records));
		add_element(c);
	}
	// a comment link may refer to a connection, the links come last
	for (CyberiadaEdge* e = edges; e; e = e->next) {
		if (e->type == cybEdgeComment) {
			import_comment_link(this, e);
		}
	}
}

CyberiadaSM* Architecture::to_sm() const
{
	CyberiadaSM* new_sm = cyberiada_new_sm();
	new_sm->nodes = to_node();
	arch_drop_empty_title(new_sm->nodes);
	CyberiadaEdge* edges = NULL;
	std::vector<const Connection*> connections = get_connections();
	for (std::vector<const Connection*>::const_iterator i = connections.begin(); i != connections.end(); i++) {
		append_edges(&edges, (*i)->to_edge());
	}
	std::vector<const Comment*> comments = get_comments();
	for (std::vector<const Comment*>::const_iterator j = comments.begin(); j != comments.end(); j++) {
		append_edges(&edges, (*j)->subjects_to_edges());
	}
	resolve_edge_ends(edges, new_sm);
	new_sm->edges = edges;
	return new_sm;
}

Element* Architecture::copy(Element* _parent) const
{
	Architecture* a = new Architecture(*this);
	a->update_parent(_parent);
	return a;
}

std::ostream& Architecture::dump(std::ostream& os) const
{
	Element::dump(os);
	ElementCollection::dump(os);
	os << "}";
	return os;
}

// -----------------------------------------------------------------------------
// Cyberiada-GraphML Document
// -----------------------------------------------------------------------------
Document::Document(DocumentGeometryFormat format):
	ElementCollection(NULL, elementRoot, "", "")
{
	reset(format);
}

Document::Document(const Document& d):
	ElementCollection(d),
	geometry_format(d.geometry_format), metainfo(d.metainfo), metainfo_element(NULL), center_point(d.center_point)
{
	update_metainfo_element();	
}

void Document::reset(DocumentGeometryFormat format)
{
	Element::set_name(Name());   // the name goes with the metainformation
	metainfo = DocumentMetainformation();
	metainfo.standard_version = STANDARD_VERSION;
	metainfo.transition_order = transitionOrderAction;
	metainfo.event_propagation = docEventPropagationBlock;
	geometry_format = format;
	metainfo_element = NULL;
	if (format != geometryFormatNone) {
		center_point = Point(0.0, 0.0);
	}
	clear();
}

StateMachine* Document::new_state_machine(const String& sm_name, const Rect& r)
{
	if (is_architecture()) {
		throw ParametersException("An architecture document has no state machines");
	}
	StateMachine* sm = new StateMachine(this, generate_sm_id(), sm_name, r);
	add_element(sm);
	check_geometry_update(r);
	update_metainfo_element();
	return sm;
}

StateMachine* Document::new_state_machine(const ID& _id, const String& sm_name, const Rect& r)
{
	if (is_architecture()) {
		throw ParametersException("An architecture document has no state machines");
	}
	check_id_uniqueness(_id);
	
	StateMachine* sm = new StateMachine(this, _id, sm_name, r); 
	add_element(sm);
	check_geometry_update(r);	
	update_metainfo_element();
	return sm;
}

State* Document::new_state(ElementCollection* _parent, const String& state_name, const Action& a,
						   const Rect& r, const Rect& region, const Color& _color)
{
	check_parent_element(_parent);
	check_nonempty_string(state_name);
	
	State* state = new State(_parent, generate_vertex_id(_parent), state_name, r, region, _color);
	if (!a.is_empty_transition()) {
		state->add_action(a);
	}
	_parent->add_element(state);
	check_geometry_update(r);
	return state;
}

State* Document::new_state(ElementCollection* _parent, const ID& state_id, const String& state_name, const Action& a,
						   const Rect& r, const Rect& region, const Color& _color)
{
	check_parent_element(_parent);
	check_nonempty_string(state_name);
	check_id_uniqueness(state_id);

	State* state = new State(_parent, state_id, state_name, r, region, _color);
	if (!a.is_empty_transition()) {
		state->add_action(a);
	}
	_parent->add_element(state);
	check_geometry_update(r);	
	return state;
}

Region* Document::new_region(State* state, const Rect& r)
{
	return new_region(state, ID(), r);
}

Region* Document::new_region(State* state, const ID& _id, const Rect& r)
{
	if (!state) {
		throw ParametersException("No parent element");
	}
	if (state->get_type() == elementSubmachineState) {
		throw ParametersException("A submachine state has no regions");
	}
	if (!_id.empty()) {
		check_id_uniqueness(_id);
	}
	if (state->has_children() && !state->has_regions()) {
		// the given id is not in the document yet
		ID first_id = generate_region_id(state, _id);
		state->move_to_region(new Region(state, first_id));
	}
	Region* region = new Region(state, _id.empty() ? generate_region_id(state) : _id, r);
	state->add_element(region);
	check_geometry_update(r);
	return region;
}

InitialPseudostate* Document::new_initial(ElementCollection* _parent, const Point& p, const Color& _color)
{
	check_parent_element(_parent);
	check_single_initial(_parent);

	InitialPseudostate* initial = new InitialPseudostate(_parent, generate_vertex_id(_parent), p, _color);
	_parent->add_element(initial);
	check_geometry_update(p);
	return initial;
}

InitialPseudostate* Document::new_initial(ElementCollection* _parent, const Name& initial_name, const Point& p, const Color& _color)
{
	check_parent_element(_parent);
	check_nonempty_string(initial_name);
	check_single_initial(_parent);

	InitialPseudostate* initial = new InitialPseudostate(_parent, generate_vertex_id(_parent), initial_name, p, _color);
	_parent->add_element(initial);
	check_geometry_update(p);
	return initial;
}

InitialPseudostate* Document::new_initial(ElementCollection* _parent, const ID& _id, const Name& initial_name, const Point& p, const Color& _color)
{
	check_parent_element(_parent);
	check_nonempty_string(initial_name);
	check_single_initial(_parent);
	check_id_uniqueness(_id);

	InitialPseudostate* initial = new InitialPseudostate(_parent, _id, initial_name, p, _color);
	_parent->add_element(initial);
	check_geometry_update(p);
	return initial;
}

FinalState* Document::new_final(ElementCollection* _parent, const Point& point, const Color& _color)
{
	check_parent_element(_parent);

	FinalState* fin = new FinalState(_parent, generate_vertex_id(_parent), point, _color);
	_parent->add_element(fin);
	return fin;
}

FinalState* Document::new_final(ElementCollection* _parent, const Name& _name, const Point& point, const Color& _color)
{
	check_parent_element(_parent);
	check_nonempty_string(_name);

	FinalState* fin = new FinalState(_parent, generate_vertex_id(_parent), _name, point, _color);
	_parent->add_element(fin);
	check_geometry_update(point);
	return fin;
}

FinalState* Document::new_final(ElementCollection* _parent, const ID& _id, const Name& _name, const Point& point, const Color& _color)
{
	check_parent_element(_parent);
	check_nonempty_string(_name);
	check_id_uniqueness(_id);

	FinalState* fin = new FinalState(_parent, _id, _name, point, _color);
	_parent->add_element(fin);
	check_geometry_update(point);	
	return fin;	
}

ChoicePseudostate* Document::new_choice(ElementCollection* _parent, const Rect& r, const Color& c)
{
	check_parent_element(_parent);

	ChoicePseudostate* choice = new ChoicePseudostate(_parent, generate_vertex_id(_parent), r, c);
	_parent->add_element(choice);
	check_geometry_update(r);
	return choice;
}

ChoicePseudostate* Document::new_choice(ElementCollection* _parent, const Name& _name, const Rect& r, const Color& c)
{
	check_parent_element(_parent);
	check_nonempty_string(_name);

	ChoicePseudostate* choice = new ChoicePseudostate(_parent, generate_vertex_id(_parent), _name, r, c);
	_parent->add_element(choice);
	check_geometry_update(r);
	return choice;
}

ChoicePseudostate* Document::new_choice(ElementCollection* _parent, const ID& _id, const Name& _name, const Rect& r, const Color& c)
{
	check_parent_element(_parent);
	check_nonempty_string(_name);
	check_id_uniqueness(_id);
	
	ChoicePseudostate* choice = new ChoicePseudostate(_parent, _id, _name, r, c);
	_parent->add_element(choice);
	check_geometry_update(r);
	return choice;
}

TerminatePseudostate* Document::new_terminate(ElementCollection* _parent, const Point& p, const Color& _color)
{
	check_parent_element(_parent);

	TerminatePseudostate* term = new TerminatePseudostate(_parent, generate_vertex_id(_parent), p, _color);
	_parent->add_element(term);
	check_geometry_update(p);
	return term;
}

TerminatePseudostate* Document::new_terminate(ElementCollection* _parent, const Name& _name, const Point& p, const Color& _color)
{
	check_parent_element(_parent);
	check_nonempty_string(_name);

	TerminatePseudostate* term = new TerminatePseudostate(_parent, generate_vertex_id(_parent), _name, p, _color);
	_parent->add_element(term);
	check_geometry_update(p);
	return term;
}

TerminatePseudostate* Document::new_terminate(ElementCollection* _parent, const ID& _id, const Name& _name, const Point& p, const Color& _color)
{
	check_parent_element(_parent);
	check_nonempty_string(_name);
	check_id_uniqueness(_id);

	TerminatePseudostate* term = new TerminatePseudostate(_parent, _id, _name, p, _color);
	_parent->add_element(term);
	check_geometry_update(p);
	return term;
}

HistoryPseudostate* Document::new_shallow_history(ElementCollection* _parent, const Point& p, const Color& _color)
{
	check_parent_element(_parent);

	check_single_history(_parent, elementShallowHistory);
	HistoryPseudostate* h = new HistoryPseudostate(_parent, elementShallowHistory, generate_vertex_id(_parent), p, _color);
	_parent->add_element(h);
	check_geometry_update(p);
	return h;
}

HistoryPseudostate* Document::new_shallow_history(ElementCollection* _parent, const Name& _name, const Point& p, const Color& _color)
{
	check_parent_element(_parent);
	check_nonempty_string(_name);

	check_single_history(_parent, elementShallowHistory);
	HistoryPseudostate* h = new HistoryPseudostate(_parent, elementShallowHistory, generate_vertex_id(_parent), _name, p, _color);
	_parent->add_element(h);
	check_geometry_update(p);
	return h;
}

HistoryPseudostate* Document::new_shallow_history(ElementCollection* _parent, const ID& _id, const Name& _name, const Point& p, const Color& _color)
{
	check_parent_element(_parent);
	check_nonempty_string(_name);
	check_id_uniqueness(_id);

	check_single_history(_parent, elementShallowHistory);
	HistoryPseudostate* h = new HistoryPseudostate(_parent, elementShallowHistory, _id, _name, p, _color);
	_parent->add_element(h);
	check_geometry_update(p);
	return h;
}

HistoryPseudostate* Document::new_deep_history(ElementCollection* _parent, const Point& p, const Color& _color)
{
	check_parent_element(_parent);

	check_single_history(_parent, elementDeepHistory);
	HistoryPseudostate* h = new HistoryPseudostate(_parent, elementDeepHistory, generate_vertex_id(_parent), p, _color);
	_parent->add_element(h);
	check_geometry_update(p);
	return h;
}

HistoryPseudostate* Document::new_deep_history(ElementCollection* _parent, const Name& _name, const Point& p, const Color& _color)
{
	check_parent_element(_parent);
	check_nonempty_string(_name);

	check_single_history(_parent, elementDeepHistory);
	HistoryPseudostate* h = new HistoryPseudostate(_parent, elementDeepHistory, generate_vertex_id(_parent), _name, p, _color);
	_parent->add_element(h);
	check_geometry_update(p);
	return h;
}

HistoryPseudostate* Document::new_deep_history(ElementCollection* _parent, const ID& _id, const Name& _name, const Point& p, const Color& _color)
{
	check_parent_element(_parent);
	check_nonempty_string(_name);
	check_id_uniqueness(_id);

	check_single_history(_parent, elementDeepHistory);
	HistoryPseudostate* h = new HistoryPseudostate(_parent, elementDeepHistory, _id, _name, p, _color);
	_parent->add_element(h);
	check_geometry_update(p);
	return h;
}

SubmachineState* Document::new_submachine_state(ElementCollection* _parent, const ID& _reference, const Name& _name, const Rect& r, const Color& _color)
{
	check_parent_element(_parent);
	check_nonempty_string(_reference);

	SubmachineState* ss = new SubmachineState(_parent, generate_vertex_id(_parent), _name, _reference, r, _color);
	_parent->add_element(ss);
	check_geometry_update(r);
	return ss;
}

SubmachineState* Document::new_submachine_state(ElementCollection* _parent, const ID& _id, const ID& _reference, const Name& _name, const Rect& r, const Color& _color)
{
	check_parent_element(_parent);
	check_nonempty_string(_reference);
	check_id_uniqueness(_id);

	SubmachineState* ss = new SubmachineState(_parent, _id, _name, _reference, r, _color);
	_parent->add_element(ss);
	check_geometry_update(r);
	return ss;
}

ConnectionPoint* Document::new_entry(ElementCollection* _parent, const Point& p, const Color& _color)
{
	check_parent_element(_parent);

	ConnectionPoint* c = new ConnectionPoint(_parent, elementEntryPoint, generate_vertex_id(_parent), p, _color);
	_parent->add_element(c);
	check_geometry_update(p);
	return c;
}

ConnectionPoint* Document::new_entry(ElementCollection* _parent, const Name& _name, const Point& p, const Color& _color)
{
	check_parent_element(_parent);
	check_nonempty_string(_name);

	ConnectionPoint* c = new ConnectionPoint(_parent, elementEntryPoint, generate_vertex_id(_parent), _name, p, _color);
	_parent->add_element(c);
	check_geometry_update(p);
	return c;
}

ConnectionPoint* Document::new_entry(ElementCollection* _parent, const ID& _id, const Name& _name, const Point& p, const Color& _color)
{
	check_parent_element(_parent);
	check_nonempty_string(_name);
	check_id_uniqueness(_id);

	ConnectionPoint* c = new ConnectionPoint(_parent, elementEntryPoint, _id, _name, p, _color);
	_parent->add_element(c);
	check_geometry_update(p);
	return c;
}

ConnectionPoint* Document::new_exit(ElementCollection* _parent, const Point& p, const Color& _color)
{
	check_parent_element(_parent);

	ConnectionPoint* c = new ConnectionPoint(_parent, elementExitPoint, generate_vertex_id(_parent), p, _color);
	_parent->add_element(c);
	check_geometry_update(p);
	return c;
}

ConnectionPoint* Document::new_exit(ElementCollection* _parent, const Name& _name, const Point& p, const Color& _color)
{
	check_parent_element(_parent);
	check_nonempty_string(_name);

	ConnectionPoint* c = new ConnectionPoint(_parent, elementExitPoint, generate_vertex_id(_parent), _name, p, _color);
	_parent->add_element(c);
	check_geometry_update(p);
	return c;
}

ConnectionPoint* Document::new_exit(ElementCollection* _parent, const ID& _id, const Name& _name, const Point& p, const Color& _color)
{
	check_parent_element(_parent);
	check_nonempty_string(_name);
	check_id_uniqueness(_id);

	ConnectionPoint* c = new ConnectionPoint(_parent, elementExitPoint, _id, _name, p, _color);
	_parent->add_element(c);
	check_geometry_update(p);
	return c;
}

Transition* Document::new_transition(StateMachine* sm, TransitionType ttype, Element* source, Element* target,
									 const Action& action, const Polyline& pl,
									 const Point& sp, const Point& tp,
									 const Point& label_p, const Rect& label_r, const Color& c)
{
	check_parent_element(sm);
	check_transition_source(source);
	check_transition_target(target);
	check_transition_action(action);
	
	Transition* t = new Transition(sm, ttype, generate_transition_id(source->get_id(), target->get_id()),
								   source->get_id(), target->get_id(), action, pl, sp, tp, label_p, label_r, c);
	sm->add_element(t);
	check_geometry_update(sp);
	check_geometry_update(tp);
	check_geometry_update(label_p);
	check_geometry_update(label_r);	
	check_geometry_update(pl);
	return t;
}

Transition* Document::new_transition(StateMachine* sm, TransitionType ttype, const ID& _id, Element* source, Element* target,
									 const Action& action, const Polyline& pl,
									 const Point& sp, const Point& tp,
									 const Point& label_p, const Rect& label_r, const Color& c)
{
	check_parent_element(sm);
	check_transition_source(source);
	check_transition_target(target);
	check_id_uniqueness(_id);
	check_transition_action(action);

	Transition* t = new Transition(sm, ttype, _id, source->get_id(), target->get_id(), action, pl, sp, tp, label_p, label_r, c);
	sm->add_element(t);
	check_geometry_update(sp);
	check_geometry_update(tp);
	check_geometry_update(label_p);
	check_geometry_update(label_r);
	check_geometry_update(pl);
	return t;
}

Comment* Document::new_comment(ElementCollection* _parent, const String& body, const Rect& r, const Color& c, const String& markup)
{
	check_parent_element(_parent);

	Comment* comm = new Comment(_parent, generate_vertex_id(_parent), body, true, markup, r, c);
	_parent->add_element(comm);
	check_geometry_update(r);
	return comm;
}

Comment* Document::new_comment(ElementCollection* _parent, const String& _name, const String& body, const Rect& r, const Color& c,
							   const String& markup)
{
	check_parent_element(_parent);
	check_nonempty_string(_name);

	Comment* comm = new Comment(_parent, generate_vertex_id(_parent), body, _name, true, markup, r, c);
	_parent->add_element(comm);
	check_geometry_update(r);
	return comm;
}

Comment* Document::new_comment(ElementCollection* _parent, const ID& _id, const String& _name, const String& body,
							   const Rect& r, const Color& c, const String& markup)
{
	check_parent_element(_parent);
	check_id_uniqueness(_id);

	Comment* comm = new Comment(_parent, _id, body, _name, true, markup, r, c);
	_parent->add_element(comm);
	check_geometry_update(r);
	return comm;
}

Comment* Document::new_formal_comment(ElementCollection* _parent, const String& body, const Rect& r, const Color& c, const String& markup)
{
	check_parent_element(_parent);

	Comment* comm = new Comment(_parent, generate_vertex_id(_parent), body, false, markup, r, c);
	_parent->add_element(comm);
	check_geometry_update(r);
	return comm;
}

Comment* Document::new_formal_comment(ElementCollection* _parent, const String& _name, const String& body, const Rect& r, const Color& c,
									  const String& markup)
{
	check_parent_element(_parent);
	check_nonempty_string(_name);

	Comment* comm = new Comment(_parent, generate_vertex_id(_parent), body, _name, false, markup, r, c);
	_parent->add_element(comm);
	check_geometry_update(r);
	return comm;
}

Comment* Document::new_formal_comment(ElementCollection* _parent, const ID& _id, const String& _name, const String& body,
									  const Rect& r, const Color& c, const String& markup)
{
	check_parent_element(_parent);
	check_id_uniqueness(_id);

	Comment* comm = new Comment(_parent, _id, body, _name, false, markup, r, c);
	_parent->add_element(comm);
	check_geometry_update(r);
	return comm;
}

const CommentSubject& Document::add_comment_to_element(Comment* comment, Element* element,
													   const Point& source, const Point& target, const Polyline& pl)
{
	check_parent_element(comment);
	check_comment_subject_element(element);

	check_geometry_update(source);
	check_geometry_update(target);
	check_geometry_update(pl);

	return comment->add_subject(CommentSubject(generate_subject_id(comment, element->get_id()),
											   element, source, target, pl));
}

const CommentSubject& Document::add_comment_to_element(Comment* comment, Element* element, const ID& _id,
													   const Point& source, const Point& target, const Polyline& pl)
{
	check_parent_element(comment);
	check_comment_subject_element(element);
	check_id_uniqueness(_id);

	check_geometry_update(source);
	check_geometry_update(target);
	check_geometry_update(pl);
	
	return comment->add_subject(CommentSubject(_id, element, source, target, pl));	
}

const CommentSubject& Document::add_comment_to_element_name(Comment* comment, Element* element, const String& fragment,
															const Point& source, const Point& target, const Polyline& pl)
{
	check_parent_element(comment);
	check_comment_subject_element(element);
	check_nonempty_string(fragment);

	check_geometry_update(source);
	check_geometry_update(target);
	check_geometry_update(pl);
	
	return comment->add_subject(CommentSubject(generate_subject_id(comment, element->get_id()), element,
											   commentSubjectName, fragment, source, target, pl));
}

const CommentSubject& Document::add_comment_to_element_name(Comment* comment, Element* element, const String& fragment, const ID& _id,
															const Point& source, const Point& target, const Polyline& pl)
{
	check_parent_element(comment);
	check_comment_subject_element(element);
	check_nonempty_string(fragment);
	check_id_uniqueness(_id);

	check_geometry_update(source);
	check_geometry_update(target);
	check_geometry_update(pl);
	
	return comment->add_subject(CommentSubject(_id, element,
											   commentSubjectName, fragment, source, target, pl));
}

const CommentSubject& Document::add_comment_to_element_body(Comment* comment, Element* element, const String& fragment,
															const Point& source, const Point& target, const Polyline& pl)
{
	check_parent_element(comment);
	check_comment_subject_element(element);
	check_nonempty_string(fragment);

	check_geometry_update(source);
	check_geometry_update(target);
	check_geometry_update(pl);
	
	return comment->add_subject(CommentSubject(generate_subject_id(comment, element->get_id()), element,
											   commentSubjectData, fragment, source, target, pl));
}

const CommentSubject& Document::add_comment_to_element_body(Comment* comment, Element* element, const String& fragment, const ID& _id,
															const Point& source, const Point& target, const Polyline& pl)
{
	check_parent_element(comment);
	check_comment_subject_element(element);
	check_nonempty_string(fragment);
	check_id_uniqueness(_id);

	check_geometry_update(source);
	check_geometry_update(target);
	check_geometry_update(pl);
	
	return comment->add_subject(CommentSubject(_id, element,
											   commentSubjectData, fragment, source, target, pl));
}

const CommentSubject& Document::update_comment_subject(Comment* comment, size_t index, Element* element,
													   CommentSubjectType subject_type, const String& fragment)
{
	check_parent_element(comment);
	check_comment_subject_element(element);
	if (element == comment) {
		throw ParametersException("A comment cannot be its own subject");
	}
	if (index >= comment->get_subjects().size()) {
		throw ParametersException("Bad comment subject index");
	}
	if (subject_type != commentSubjectElement) {
		check_nonempty_string(fragment);
	}
	const CommentSubject& old = comment->get_subjects()[index];
	bool same_target = old.get_element() == element;
	ID new_id = same_target ? old.get_id() : generate_subject_id(comment, element->get_id());
	Point target = same_target && subject_type == commentSubjectElement ? old.get_geometry_target_point() : Point();
	if (subject_type == commentSubjectElement) {
		return comment->update_subject(index, CommentSubject(new_id, element, old.get_geometry_source_point(),
															 target, old.get_geometry_polyline()));
	}
	return comment->update_subject(index, CommentSubject(new_id, element, subject_type, fragment,
														 old.get_geometry_source_point(), Point(),
														 old.get_geometry_polyline()));
}

bool Document::update_metainfo_from_comment(const String&)
{
	return false;
}

void Document::reset_architecture(const Name& _name, const String& platform)
{
	check_nonempty_string(_name);
	reset();
	// no standard version, no default orders: the parameters of a state machine
	metainfo.standard_version = String();
	metainfo.transition_order = transitionOrderNone;
	metainfo.event_propagation = docEventPropagationNone;
	Architecture* arch = new Architecture(this, ARCH_ROOT_ID);
	add_element(arch);
	metainfo_element = new Comment(arch, META_NODE_ID, String(), META_NODE_NAME, false);
	arch->add_element(metainfo_element);
	Element::set_name(_name);
	metainfo.set_string(CYBERIADA_META_NAME, _name);
	if (!platform.empty()) metainfo.set_string(CYBERIADA_META_PLATFORM, platform);
	update_metainfo_element();
}

ArchElement* Document::new_arch_element(ElementCollection* _parent, const Name& _id, const String& element_type,
										const Rect& r, const Color& _color)
{
	check_arch_parent(_parent);
	check_nonempty_string(_id);
	check_nonempty_string(element_type);
	check_id_uniqueness(_id);

	ArchElement* e = new ArchElement(_parent, _id, _id, r, _color);
	e->set_record(CYBERIADA_ARCH_RECORD_TYPE, element_type);
	_parent->add_element(e);
	check_geometry_update(r);
	return e;
}

Port* Document::new_port(ArchElement* element, const Name& _name, const Point& p)
{
	check_parent_element(element);
	check_nonempty_string(_name);
	ID port_id = element->get_id() + PORT_ID_SEPARATOR + _name;
	check_id_uniqueness(port_id);

	Port* port = new Port(element, port_id, _name, p);
	element->add_element(port);
	check_geometry_update(p);
	return port;
}

Junction* Document::new_junction(ElementCollection* _parent, const Point& p)
{
	check_arch_parent(_parent);

	Junction* junction = new Junction(_parent, generate_vertex_id(_parent), p);
	_parent->add_element(junction);
	check_geometry_update(p);
	return junction;
}

Level* Document::new_level(Architecture* arch, const Name& _name, const String& kind, const Rect& r)
{
	check_parent_element(arch);
	check_nonempty_string(_name);
	check_nonempty_string(kind);

	Level* level = new Level(arch, generate_vertex_id(arch), _name, r);
	level->set_record(CYBERIADA_ARCH_RECORD_LEVEL, kind);
	arch->add_element(level);
	check_geometry_update(r);
	return level;
}

Connection* Document::new_connection(Architecture* arch, Element* source, Element* target,
									 const Polyline& pl, const Point& sp, const Point& tp)
{
	check_parent_element(arch);
	check_connection_end(source);
	check_connection_end(target);

	Connection* c = new Connection(arch, generate_transition_id(source->get_id(), target->get_id()),
								   source->get_id(), target->get_id(), pl, sp, tp);
	arch->add_element(c);
	check_geometry_update(sp);
	check_geometry_update(tp);
	check_geometry_update(pl);
	return c;
}

void Document::check_parent_element(const Element* _parent) const
{
	if (!_parent) {
		throw ParametersException("No parent element");
	}
	const State* state = dynamic_cast<const State*>(_parent);
	if (state && state->has_regions()) {
		throw ParametersException("The parent state has regions, the parent should be one of them");
	}
}

void Document::check_arch_parent(const Element* _parent) const
{
	if (!_parent || (_parent->get_type() != elementArchitecture && _parent->get_type() != elementLevel)) {
		throw ParametersException("The parent is not the architecture or a level");
	}
}

void Document::check_connection_end(const Element* element) const
{
	if (!element || (element->get_type() != elementPort && element->get_type() != elementJunction)) {
		throw ParametersException("A connection end is not a port or a junction");
	}
}

void Document::check_nonempty_string(const String& s) const
{
	if (s.empty()) {
		throw ParametersException(String("Empty string parameter"));
	}
}

void Document::check_id_uniqueness(const ID& _id) const
{
	if (find_element_by_id(_id)) {
		throw ParametersException(String("New element id ") + _id + " is not unique");
	}
}

void Document::check_single_initial(const ElementCollection* _parent) const
{
	if (_parent->has_initial()) {
		throw ParametersException("Parent already has initial element");
	}
}

void Document::check_single_history(const ElementCollection* _parent, ElementType history_type) const
{
	if (_parent->has_history(history_type)) {
		throw ParametersException(history_type == elementShallowHistory ?
								  "Parent already has a shallow history element" :
								  "Parent already has a deep history element");
	}
}

void Document::check_transition_action(const Action& action) const
{
	if (action.get_type() != actionTransition) {
		throw ParametersException("Transitions cannot contain entry/exit/do activities");
	}
}

void Document::check_transition_source(const Element* element) const
{
	if (!element) {
		throw ParametersException("Empty element");
	}
	if (element->get_type() == elementRoot || 
		element->get_type() == elementSM ||
		element->get_type() == elementRegion ||
		element->get_type() == elementComment ||
		element->get_type() == elementFormalComment ||
		element->get_type() == elementFinal ||
		element->get_type() == elementTerminate ||
		element->get_type() == elementTransition) {
		throw ParametersException("Bad source for transition");
	}
}

void Document::check_transition_target(const Element* element) const
{
	if (!element) {
		throw ParametersException("Empty element");
	}
	if (element->get_type() == elementRoot || 
		element->get_type() == elementSM ||
		element->get_type() == elementRegion ||
		element->get_type() == elementComment ||
		element->get_type() == elementFormalComment ||
		element->get_type() == elementInitial ||
		element->get_type() == elementTransition) {
		throw ParametersException("Bad target for transition");
	} else if (element->get_type() == elementChoice) {
		bool found = false;
		ConstElementList transitions = find_elements_by_type(elementTransition);
		for (ConstElementList::const_iterator i = transitions.begin(); i != transitions.end(); i++) {
			const Transition* t = static_cast<const Transition*>(*i);
			if (t->target_element_id() == element->get_id()) {
				found = true;
				break;
			}
		}
		if (found) {
			throw ParametersException("Choice pseudostate may have only one incoming transition");
		}
	}
}

void Document::check_comment_subject_element(const Element* element) const
{
	if (!element) {
		throw ParametersException("Empty element");
	}
	if (element->get_type() == elementRoot || element->get_type() == elementSM ||
		element->get_type() == elementRegion || element->get_type() == elementArchitecture) {
		throw ParametersException("Bad element to comment");
	}
}

void Document::check_geometry_update(const Rect& r)
{
	if (!has_geometry() && r.valid) {
		set_geometry(DEFAULT_REAL_GEOMETRY_FORMAT);
		center_point = Point(0, 0);
	}
}

void Document::check_geometry_update(const Point& p)
{
	if (!has_geometry() && p.valid) {
		set_geometry(DEFAULT_REAL_GEOMETRY_FORMAT);
		center_point = Point(0, 0);
	}
}

void Document::check_geometry_update(const Polyline& pl)
{
	if (!has_geometry() && pl.size() > 0) {
		set_geometry(DEFAULT_REAL_GEOMETRY_FORMAT);
		center_point = Point(0, 0);
	}
}

void Document::set_geometry(DocumentGeometryFormat format)
{
	geometry_format = format;
	if (format == geometryFormatNone) {
		center_point = Point();		
	}
}

String DocumentMetainformation::empty_string;

bool Document::is_fa() const
{
	return metainfo.get_string(CYBERIADA_META_TYPE) == CYBERIADA_META_TYPE_FA;
}

// the first top-level formal comment of the first state machine named by one of the titles
static const Comment* find_alphabet(const Document& doc, const char* title, const char* title_re)
{
	ConstStateMachineList machines = doc.get_state_machines();
	if (machines.empty()) {
		return NULL;
	}
	ConstElementList children = machines.front()->get_children();
	for (ConstElementList::const_iterator i = children.begin(); i != children.end(); i++) {
		const Element* e = *i;
		if (e->get_type() == elementFormalComment && e->has_name() &&
			(e->get_name() == title || e->get_name() == title_re)) {
			return static_cast<const Comment*>(e);
		}
	}
	return NULL;
}

const Comment* Document::get_input_alphabet() const
{
	return find_alphabet(*this, CYBERIADA_FA_INPUT_TITLE, CYBERIADA_FA_INPUT_RE_TITLE);
}

const Comment* Document::get_output_alphabet() const
{
	return find_alphabet(*this, CYBERIADA_FA_OUTPUT_TITLE, CYBERIADA_FA_OUTPUT_RE_TITLE);
}

FAFindingList Document::check_fa() const
{
	FAFindingList result;
	CyberiadaDocument doc;
	CyberiadaFAFinding* findings = NULL;

	if (!is_fa()) {
		return result;
	}
	cyberiada_init_sm_document(&doc);
	to_document(&doc);
	int res = cyberiada_check_fa_document(&doc, &findings);
	cyberiada_cleanup_sm_document(&doc);
	if (res != CYBERIADA_NO_ERROR && res != CYBERIADA_FA_ERROR) {
		CYB_CHECK_RESULT(res);
	}
	for (const CyberiadaFAFinding* f = findings; f; f = f->next) {
		FAFinding finding;
		finding.requirement = f->requirement ? f->requirement : "";
		finding.element = f->element_id ? f->element_id : "";
		finding.message = f->message ? f->message : "";
		finding.foreign = f->foreign != 0;
		result.push_back(finding);
	}
	cyberiada_destroy_fa_findings(findings);
	return result;
}

SMFindingList Document::check_sm() const
{
	SMFindingList result;
	CyberiadaDocument doc;
	CyberiadaSMFinding* findings = NULL;

	if (is_architecture()) {
		return result;
	}
	cyberiada_init_sm_document(&doc);
	to_document(&doc);
	int res = cyberiada_check_sm_document(&doc, &findings);
	cyberiada_cleanup_sm_document(&doc);
	if (res != CYBERIADA_NO_ERROR && res != CYBERIADA_CONSTRAINT_ERROR) {
		CYB_CHECK_RESULT(res);
	}
	for (const CyberiadaSMFinding* f = findings; f; f = f->next) {
		SMFinding finding;
		finding.clause = f->clause ? f->clause : "";
		finding.element = f->element_id ? f->element_id : "";
		finding.message = f->message ? f->message : "";
		result.push_back(finding);
	}
	cyberiada_destroy_sm_findings(findings);
	return result;
}

String Document::encode_text(bool skip_meta) const
{
	CyberiadaDocument doc;
	char* buffer = NULL;
	size_t size = 0;

	cyberiada_init_sm_document(&doc);
	to_document(&doc);
	int res = cyberiada_encode_text(&doc, skip_meta ? CYBERIADA_FLAG_SKIP_META : CYBERIADA_FLAG_NO,
									&buffer, &size);
	cyberiada_cleanup_sm_document(&doc);
	CYB_CHECK_RESULT(res);
	CYB_ASSERT(buffer);
	String text(buffer, size);
	free(buffer);
	return text;
}

const Element* Document::find_element_by_reference(const String& reference) const
{
	CyberiadaDocument doc;
	CyberiadaNode* node = NULL;
	CyberiadaEdge* edge = NULL;
	ID found_id;

	cyberiada_init_sm_document(&doc);
	to_document(&doc);
	int res = cyberiada_find_text_reference(&doc, reference.c_str(), &node, &edge);
	if (node && node->id) {
		found_id = node->id;
	} else if (edge && edge->id) {
		found_id = edge->id;
	}
	cyberiada_cleanup_sm_document(&doc);
	check_cyberiada_error(res, reference);
	const Element* element = find_element_by_id(found_id);
	CYB_ASSERT(element);
	return element;
}

Element* Document::find_element_by_reference(const String& reference)
{
	return const_cast<Element*>(static_cast<const Document*>(this)->find_element_by_reference(reference));
}

String Document::reference_to_element(const Element* element) const
{
	CYB_ASSERT(element);
	CyberiadaDocument doc;
	char* text = NULL;

	cyberiada_init_sm_document(&doc);
	to_document(&doc);
	int res = cyberiada_get_text_reference(&doc, element->get_id().c_str(), &text);
	cyberiada_cleanup_sm_document(&doc);
	check_cyberiada_error(res, element->get_id());
	String reference(text);
	free(text);
	return reference;
}

bool Document::is_architecture() const
{
	return !children.empty() && children.front()->get_type() == elementArchitecture;
}

const Architecture* Document::get_architecture() const
{
	return is_architecture() ? static_cast<const Architecture*>(children.front()) : NULL;
}

Architecture* Document::get_architecture()
{
	return is_architecture() ? static_cast<Architecture*>(children.front()) : NULL;
}

ArchFindingList Document::check_arch() const
{
	ArchFindingList result;
	CyberiadaDocument doc;
	CyberiadaArchFinding* findings = NULL;

	if (!is_architecture()) {
		return result;
	}
	cyberiada_init_sm_document(&doc);
	to_document(&doc);
	int res = cyberiada_check_arch_document(&doc, &findings);
	cyberiada_cleanup_sm_document(&doc);
	if (res != CYBERIADA_NO_ERROR && res != CYBERIADA_ARCH_ERROR) {
		CYB_CHECK_RESULT(res);
	}
	for (const CyberiadaArchFinding* f = findings; f; f = f->next) {
		ArchFinding finding;
		finding.requirement = f->requirement ? f->requirement : "";
		finding.rule = f->rule ? f->rule : "";
		finding.element = f->element_id ? f->element_id : "";
		finding.message = f->message ? f->message : "";
		result.push_back(finding);
	}
	cyberiada_destroy_arch_findings(findings);
	return result;
}

DocumentDiff Document::diff(const Document& d) const
{
	return diff(d, DiffOptions());
}

DocumentDiff Document::diff(const Document& d, const DiffOptions& options) const
{
	const Document* sides[] = {this, &d};
	Document* copies[] = {NULL, NULL};
	CyberiadaDocument docs[sizeof(sides) / sizeof(*sides)];
	size_t sides_count = sizeof(sides) / sizeof(*sides);
	DocumentDiff result;

	for (size_t i = 0; i < sides_count; i++) {
		cyberiada_init_sm_document(docs + i);
	}
	try {
		for (size_t i = 0; i < sides_count; i++) {
			const Document* side = sides[i];
			// the left-top basis: a composite moved or resized moves nothing inside it
			if (options.geometry && side->has_geometry() &&
				side->get_geometry_format() != geometryFormatCyberiada10) {
				copies[i] = new Document(*side);
				copies[i]->convert_geometry(geometryFormatCyberiada10);
				side = copies[i];
			}
			// a document without a state machine is an empty side of the diff
			if (!side->get_state_machines().empty() || side->is_architecture()) {
				side->to_document(docs + i);
			}
		}
	} catch (const Exception&) {
		for (size_t i = 0; i < sides_count; i++) {
			cyberiada_cleanup_sm_document(docs + i);
			delete copies[i];
		}
		throw;
	}

	CyberiadaDiffOptions c_options;
	diff_c_options(options, &c_options);
	CyberiadaDocumentDiff c_diff;
	int res = cyberiada_diff_documents(docs, docs + 1, &c_options, &c_diff);
	if (res == CYBERIADA_NO_ERROR) {
		result.flags = c_diff.flags;
		for (size_t i = 0; i < c_diff.meta_size; i++) {
			const CyberiadaMetaDiff* m = c_diff.meta + i;
			MetaDiff meta;
			meta.name = m->name ? m->name : "";
			meta.first = m->value1 ? m->value1 : "";
			meta.second = m->value2 ? m->value2 : "";
			meta.in_first = m->value1 != NULL;
			meta.in_second = m->value2 != NULL;
			result.meta.push_back(meta);
		}
		for (size_t i = 0; i < c_diff.sms_size; i++) {
			result.machines.push_back(diff_from_c(c_diff.sms + i));
		}
		cyberiada_cleanup_document_diff(&c_diff);
	}

	for (size_t i = 0; i < sides_count; i++) {
		cyberiada_cleanup_sm_document(docs + i);
		delete copies[i];
	}

	CYB_CHECK_RESULT(res);

	return result;
}

const String& DocumentMetainformation::get_string(const String& name) const
{
	for (std::vector<std::pair<String, String>>::const_iterator i = strings.begin(); i != strings.end(); i++) {
		if (i->first == name) {
			return i->second;
		}
	}
	return empty_string;
}

void DocumentMetainformation::set_string(const String& name, const String& value)
{
	for (std::vector<std::pair<String, String>>::iterator i = strings.begin(); i != strings.end(); i++) {
		if (i->first == name) {
			i->second = value;
			return ;
		}
	}
	strings.push_back(std::pair<String, String>(name, value));
}

void DocumentMetainformation::remove_string(const String& name)
{
	for (std::vector<std::pair<String, String>>::iterator i = strings.begin(); i != strings.end(); i++) {
		if (i->first == name) {
			strings.erase(i);
			return ;
		}
	}
}

bool DocumentMetainformation::regions_stored() const
{
	return get_string(CYBERIADA_META_REGION_GEOMETRY) == CYBERIADA_META_REGION_GEOMETRY_STORED;
}

void DocumentMetainformation::set_regions_stored(bool stored)
{
	if (stored) {
		set_string(CYBERIADA_META_REGION_GEOMETRY, CYBERIADA_META_REGION_GEOMETRY_STORED);
	} else {
		remove_string(CYBERIADA_META_REGION_GEOMETRY);
	}
}

DocumentGeometryDeclaration DocumentMetainformation::get_geometry() const
{
	const String& value = get_string(CYBERIADA_META_GEOMETRY);
	if (value == CYBERIADA_META_GEOM_NONE) {
		return geometryDeclarationNone;
	} else if (value == CYBERIADA_META_GEOM_SHORT) {
		return geometryDeclarationShort;
	} else if (value == CYBERIADA_META_GEOM_FULL) {
		return geometryDeclarationFull;
	}
	// an unknown value is not a declaration, as the library reads it
	return geometryDeclarationAbsent;
}

void DocumentMetainformation::set_geometry(DocumentGeometryDeclaration g)
{
	switch (g) {
	case geometryDeclarationNone:
		set_string(CYBERIADA_META_GEOMETRY, CYBERIADA_META_GEOM_NONE);
		break;
	case geometryDeclarationShort:
		set_string(CYBERIADA_META_GEOMETRY, CYBERIADA_META_GEOM_SHORT);
		break;
	case geometryDeclarationFull:
		set_string(CYBERIADA_META_GEOMETRY, CYBERIADA_META_GEOM_FULL);
		break;
	default:
		remove_string(CYBERIADA_META_GEOMETRY);
	}
}

void Document::set_name(const Name& _name)
{
	Element::set_name(_name);
	metainfo.set_string(CYBERIADA_META_NAME, _name);
	update_metainfo_element();
}

void Document::update_from_document(DocumentGeometryFormat gf, CyberiadaDocument* doc)
{
	reset();
	
	try {		

		CYB_ASSERT(doc->meta_info);
		// an architecture has no standard version
		CYB_ASSERT(doc->meta_info->standard_version || cyberiada_document_is_architecture(doc));
		metainfo.standard_version = doc->meta_info->standard_version ? doc->meta_info->standard_version : "";
		metainfo.strings.clear();
		for (CyberiadaMetaStringList* sl = doc->meta_info->strings; sl; sl = sl->next) {
			if (sl->name && sl->value) {
				if (String(sl->name) == CYBERIADA_META_NAME) {
					set_name(sl->value);
				} else {
					metainfo.set_string(sl->name, sl->value);
				}
			}
		}
		metainfo.transition_order = DocumentTransitionOrder(doc->meta_info->transition_order_flag);
		metainfo.event_propagation = DocumentEventPropagation(doc->meta_info->event_propagation_flag);
		
		for (CyberiadaSM* sm = doc->state_machines; sm; sm = sm->next) {
			CyberiadaNode* root = sm->nodes;
			CYB_ASSERT(root);
			CYB_ASSERT(!root->next);
			CYB_ASSERT(root->id);
			if (root->type == cybNodeArchitecture) {
				Architecture* arch = new Architecture(this, root->id, root->title ? root->title : "",
													  root->geometry_rect ? Rect(root->geometry_rect) : Rect());
				if (root->formal_title) {
					arch->set_formal_name(root->formal_title);
				}
				add_element(arch);
				Element* meta = metainfo_element;
				arch->from_sm(sm, &meta);
				if (meta) metainfo_element = static_cast<Comment*>(meta);
				continue;
			}
			CYB_ASSERT(root->type == cybNodeSM);
			StateMachine* new_sm;
			if (root->title) {
				new_sm = new_state_machine(root->id, root->title, root->geometry_rect);
			} else {
				new_sm = new_state_machine(root->id, "", root->geometry_rect);
			}
			CYB_ASSERT(new_sm);
			if (root->formal_title) {
				new_sm->set_formal_name(root->formal_title);
			}
			Element* meta = metainfo_element;
			new_sm->from_sm(sm, &meta);
			if (meta) metainfo_element = static_cast<Comment*>(meta);
		}
		// the metainformation comment text may use the legacy parameter values
		update_metainfo_element();
	} catch (const CybMLException& e) {
		cyberiada_cleanup_sm_document(doc);
		throw CybMLException(e.str());		
	} catch (const Exception& e) {
		cyberiada_cleanup_sm_document(doc);
		throw AssertException("Internal load error: " + e.str());
	}
	
	if (doc->node_coord_format == coordNone) {
		geometry_format = geometryFormatNone;
	} else {
		geometry_format = gf;
	}

	// a document read again into this object starts without the origin of the one it replaces
	center_point = Point();
	Rect r1 = Rect(doc->bounding_rect);
	Rect r2 = get_bound_rect();
	if (!r1.almost_equal(r2) && geometry_format == geometryFormatQt &&
		std::fabs(r1.width - r2.width) < EQUAL_DIFF && std::fabs(r1.height - r2.height) < EQUAL_DIFF) {
		// the same rect elsewhere: the union is in a frame of its own (a state machine border),
		// keep the C-frame origin so the geometry does not shift
		center_point = Point(r1.x, r1.y);
	} else {
		// the document bounding rect is derived and not serialized: any other mismatch is an
		// overhang the C bound misses (a transition label, a marker, a stored polyline) - the
		// recomputed union r2 is authoritative, never a reason to refuse the document
		center_point = Point(0.0, 0.0);
	}
}

void Document::decode(const String& buffer,
					  DocumentFormat& format,
					  String& format_str,
					  DocumentGeometryFormat gf,
					  bool reconstruct,
					  bool reconstruct_sm,
					  bool skip_empty_events,
					  bool simplify_ids,
					  bool skip_meta_format,
					  bool strict)
{
	decode(buffer, format, format_str, gf, reconstruct, reconstruct_sm, skip_empty_events, simplify_ids,
		   skip_meta_format, strict, false);
}

void Document::decode(const String& buffer,
					  DocumentFormat& format,
					  String& format_str,
					  DocumentGeometryFormat gf,
					  bool reconstruct,
					  bool reconstruct_sm,
					  bool skip_empty_events,
					  bool simplify_ids,
					  bool skip_meta_format,
					  bool strict,
					  bool architecture)
{
	int flags = 0;

	switch(gf) {
	case geometryFormatNone:
		flags = CYBERIADA_FLAG_SKIP_GEOMETRY;
		break;
	case geometryFormatLegacyYED:
		flags |= (CYBERIADA_FLAG_NODES_ABSOLUTE_GEOMETRY |
				  CYBERIADA_FLAG_EDGES_CENTER_LOCAL_GEOMETRY |
				  CYBERIADA_FLAG_EDGES_PL_ABSOLUTE_GEOMETRY |
				  CYBERIADA_FLAG_CENTER_EDGE_GEOMETRY);
		break;
	case geometryFormatCyberiada10:
		flags |= (CYBERIADA_FLAG_NODES_LEFTTOP_LOCAL_GEOMETRY |
				  CYBERIADA_FLAG_EDGES_LEFTTOP_LOCAL_GEOMETRY |
				  CYBERIADA_FLAG_EDGES_PL_LEFTTOP_LOCAL_GEOMETRY |
				  CYBERIADA_FLAG_BORDER_EDGE_GEOMETRY);
		break;
	case geometryFormatQt:
		flags |= (CYBERIADA_FLAG_NODES_CENTER_LOCAL_GEOMETRY |
				  CYBERIADA_FLAG_EDGES_CENTER_LOCAL_GEOMETRY |
				  CYBERIADA_FLAG_EDGES_PL_CENTER_LOCAL_GEOMETRY |
				  CYBERIADA_FLAG_BORDER_EDGE_GEOMETRY);
		break;
	default:
		throw ParametersException("Bad geometry format " + std::to_string(int(gf)));
	}

	if (reconstruct) {
		flags |= CYBERIADA_FLAG_RECONSTRUCT_GEOMETRY;
		if (reconstruct_sm) {
			flags |= CYBERIADA_FLAG_RECONSTRUCT_SM_GEOMETRY;
		}
	}
	if (skip_empty_events) {
		flags |= CYBERIADA_FLAG_SKIP_EMPTY_BEHAVIOR;
	}
	if (simplify_ids) {
		flags |= CYBERIADA_FLAG_SIMPLIFY_IDS;
	}
	if (skip_meta_format) {
		flags |= CYBERIADA_FLAG_SKIP_META;
	}
	if (strict) {
		flags |= CYBERIADA_FLAG_STRICT;
	}
	if (architecture) {
		flags |= CYBERIADA_FLAG_ARCHITECTURE;
	}
	
	if (buffer.length() == 0) {
		throw ParametersException("Empty buffer to decode");
	}
	
	reset();
	CyberiadaDocument doc;
	int res = cyberiada_init_sm_document(&doc);
	CYB_ASSERT(res == CYBERIADA_NO_ERROR);
	
	res = cyberiada_decode_sm_document(&doc, buffer.c_str(), buffer.length(),
									   CyberiadaXMLFormat(format), flags);
	if (res != CYBERIADA_NO_ERROR) {
		cyberiada_cleanup_sm_document(&doc);
		// a program reading state machines never takes an architecture for one
		if (res == CYBERIADA_FORMAT_ERROR && !architecture && buffer.find(CYBERIADA_ARCH_FORMAT) != String::npos) {
			throw CybMLException(String("An architecture document (") + CYBERIADA_ARCH_FORMAT +
								 ") is read with the architecture option");
		}
		CYB_CHECK_RESULT(res);
	}

	CYB_ASSERT(doc.format);
	format_str = doc.format;
	if (format == formatDetect) {
		/* the Arena and Lapki dialects are Cyberiada-based */
		if (format_str.compare(0, CYBERIADA_GRAPHML_FORMAT_PREFIX.length(),
							   CYBERIADA_GRAPHML_FORMAT_PREFIX) == 0) {
			format = formatCyberiada10;
		} else {
			format = formatLegacyYED;
		}
	}
	
	update_from_document(gf, &doc);

	cyberiada_cleanup_sm_document(&doc);
}

void Document::update_metainfo_element()
{
	if (children.empty()) {
		return ;
	}
	String new_meta_comment;
	CyberiadaMetainformation* meta = export_meta();
	char* buffer = NULL;
	cyberiada_encode_meta(meta, &buffer, NULL);	
	if (buffer) {
		new_meta_comment = buffer;
		free(buffer);
	}
	cyberiada_destroy_meta(meta);
	if (metainfo_element) {
		metainfo_element->set_body(new_meta_comment);
	} else {
		// the first SM or the architecture
		ElementCollection* top = static_cast<ElementCollection*>(children.front());
		if (top->has_children()) {
			Element* first = top->first_element();
			if (first->get_type() == elementFormalComment &&
				first->has_name() &&
				first->get_name() == META_NODE_NAME) {

				metainfo_element = static_cast<Comment*>(first);
				CYB_ASSERT(metainfo_element);
				metainfo_element->set_body(new_meta_comment);
				return ;
			}
		}
//		Comment* comment = new Comment(sm, META_NODE_ID, new_meta_comment, META_NODE_NAME, false);
//		sm->add_first_element(comment);
//		metainfo_element = comment;
	}
}

CyberiadaMetainformation* Document::export_meta() const
{
	CyberiadaMetainformation* meta_info = cyberiada_new_meta();

	// cyberiada_new_meta() allocates the default version string
	if (meta_info->standard_version) {
		free(meta_info->standard_version);
		meta_info->standard_version = NULL;
		meta_info->standard_version_len = 0;
	}
	// an architecture has no standard version
	if (!is_architecture()) {
		cyberiada_copy_string(&(meta_info->standard_version),
							  &(meta_info->standard_version_len),
							  metainfo.standard_version.c_str());
	}

	CyberiadaMetaStringList* last = NULL;	
	
	for (std::vector<std::pair<String, String>>::const_iterator i = metainfo.strings.begin();
		 i != metainfo.strings.end();
		 i++) {
		CyberiadaMetaStringList* new_sl = cyberiada_new_meta_string(i->first.c_str(), i->second.c_str());
		if (last) {
			last->next = new_sl;
		} else {
			meta_info->strings = new_sl;
		}
		last = new_sl;
	}
	meta_info->transition_order_flag = char(metainfo.transition_order);
	meta_info->event_propagation_flag = char(metainfo.event_propagation);

	return meta_info;
}

void Document::to_document(CyberiadaDocument* doc) const
{
	CYB_ASSERT(doc);

	switch (geometry_format) {
	case geometryFormatNone:
		doc->node_coord_format = doc->edge_coord_format = doc->edge_pl_coord_format = coordNone;
		doc->edge_geom_format = edgeNone;
		break;
	case geometryFormatLegacyYED:
		doc->node_coord_format = coordAbsolute;
		doc->edge_coord_format = coordLocalCenter;
		doc->edge_pl_coord_format = coordAbsolute;
		doc->edge_geom_format = edgeCenter;
		break;
	case geometryFormatCyberiada10:
		doc->node_coord_format = doc->edge_coord_format = doc->edge_pl_coord_format = coordLeftTop;
		doc->edge_geom_format = edgeBorder;
		break;
	case geometryFormatQt:
		doc->node_coord_format = doc->edge_coord_format = doc->edge_pl_coord_format = coordLocalCenter;
		doc->edge_geom_format = edgeBorder;
		break;
	default:
		cyberiada_cleanup_sm_document(doc);
		throw ParametersException("Bad geometry format");
	}

	ConstStateMachineList state_machines = get_state_machines();
	bool arch = is_architecture();
	if (state_machines.empty() && !arch) {
		cyberiada_cleanup_sm_document(doc);
		throw ParametersException("At least one state machine required");
	}
	
	try {
		
		doc->meta_info = export_meta();

		if (arch) {
			// the format makes it an architecture for the C library
			cyberiada_copy_string(&(doc->format), &(doc->format_len), CYBERIADA_ARCH_FORMAT);
			for (ElementList::const_iterator i = children.begin(); i != children.end(); i++) {
				if ((*i)->get_type() != elementArchitecture) {
					continue;
				}
				CyberiadaSM* new_sm = static_cast<const Architecture*>(*i)->to_sm();
				if (doc->state_machines) {
					CyberiadaSM* sm = doc->state_machines;
					while(sm->next) sm = sm->next;
					sm->next = new_sm;
				} else {
					doc->state_machines = new_sm;
				}
			}
		}
		for (ConstStateMachineList::const_iterator i = state_machines.begin(); i != state_machines.end(); i++) {
			const StateMachine* orig_sm = *i;
			CYB_ASSERT(orig_sm);
			CyberiadaSM* new_sm = orig_sm->to_sm();
			if (doc->state_machines) {
				CyberiadaSM* sm = doc->state_machines;
				while(sm->next) sm = sm->next;
				sm->next = new_sm;
			} else {
				doc->state_machines = new_sm;
			}
		}	
	} catch (const Exception& e) {
		cyberiada_cleanup_sm_document(doc);
		throw AssertException("Internal convertion to SM document error: " + e.str());
	}

	if (geometry_format == geometryFormatQt) {
		// a summary of the content for the C document, never its frame: the
		// top level of a state machine without a rect is global (7.2.1)
		doc->bounding_rect = get_bound_rect().c_rect();
	}
}

bool Cyberiada::is_legacy_yed_format(DocumentFormat f)
{
	return f == formatLegacyYED || f == formatLegacyYEDOstranna || f == formatLegacyYEDBerloga16;
}

void Document::encode(String& res_buffer, DocumentFormat f, bool round,
					  bool skip_geometry, bool check_initial, bool strict_actions,
					  bool skip_empty_behavior) const
{
	CyberiadaDocument doc;
	int res;
	char* buffer = NULL;
	size_t buffer_size;
	
	bool arch = is_architecture();
	if (f == formatDetect) {
		throw ParametersException("Bad save format " + std::to_string(f));
	} else if (arch && f != formatCyberiada10) {
		throw ParametersException("An architecture is written only in the Cyberiada-GraphML format");
	} else if (is_legacy_yed_format(f)) {
		if (children_count() != 1) {
			throw ParametersException("Legacy Berloga-YED format supports single-SM documents only");
		}
		if (skip_geometry || geometry_format == geometryFormatNone) {
			throw ParametersException("Legacy Berloga-YED format requires the geometry");
		}
	}

	cyberiada_init_sm_document(&doc);
	to_document(&doc);

	if (!arch && (f == formatCyberiada10 || f == formatLapki)) {
		cyberiada_copy_string(&(doc.format), &(doc.format_len),
							  DEFAULT_GRAPHML_FORMAT.c_str());
	}
	
	int flags = 0;

	if (skip_geometry || geometry_format == geometryFormatNone) {
		/* the library allows no other flag beside the skipped geometry */
		flags = CYBERIADA_FLAG_SKIP_GEOMETRY;
	} else {
		if (round) {
			flags |= CYBERIADA_FLAG_ROUND_GEOMETRY;
		}
		// the state machine options do not apply to an architecture
		if (check_initial && !arch) {
			flags |= CYBERIADA_FLAG_CHECK_INITIAL;
		}
		if (strict_actions && !arch) {
			flags |= CYBERIADA_FLAG_STRICT_ACTION_ENTRIES;
		}
		if (skip_empty_behavior && !arch) {
			flags |= CYBERIADA_FLAG_SKIP_EMPTY_BEHAVIOR;
		}
	}

	res = cyberiada_encode_sm_document(&doc, &buffer, &buffer_size, CyberiadaXMLFormat(f), flags);
	if (res != CYBERIADA_NO_ERROR) {
		cyberiada_cleanup_sm_document(&doc);
		if (buffer) free(buffer);
		CYB_CHECK_RESULT(res);
	}

	res_buffer = buffer;
	
	cyberiada_cleanup_sm_document(&doc);
	if (buffer) free(buffer);
}

ConstStateMachineList Document::get_state_machines() const
{
	ConstStateMachineList result;
	for (ElementList::const_iterator i = children.begin(); i != children.end(); i++) {
		// the root of an architecture is no state machine
		if ((*i)->get_type() == elementArchitecture) {
			continue;
		}
		CYB_ASSERT2((*i)->get_type() == elementSM, "Bad element type " + std::to_string(int((*i)->get_type())));
		result.push_back(static_cast<const StateMachine*>(*i));
	}
	return result;
}

StateMachineList Document::get_state_machines()
{
	StateMachineList result;
	for (ElementList::const_iterator i = children.begin(); i != children.end(); i++) {
		if ((*i)->get_type() == elementArchitecture) {
			continue;
		}
		CYB_ASSERT2((*i)->get_type() == elementSM, "Bad element type " + std::to_string(int((*i)->get_type())));
		result.push_back(static_cast<StateMachine*>(*i));
	}
	return result;
}

const StateMachine* Document::get_parent_sm(const Element* element) const
{
	if (element != NULL) {
		ElementType element_type = element->get_type();
		if (element_type == elementRoot) {
			return NULL;
		} else if (element_type == elementSM) {
			return static_cast<const StateMachine*>(element);
		} else {
			CYB_ASSERT(element->get_parent());
			return get_parent_sm(element->get_parent());
		}
	} else {
		return NULL;
	}
}

StateMachine* Document::get_parent_sm(const Element* element)
{
	if (element != NULL) {
		ElementType element_type = element->get_type();
		if (element_type == elementRoot) {
			return NULL;
		} else if (element_type == elementSM) {
			return static_cast<StateMachine*>(const_cast<Element*>(element));
		} else {
			CYB_ASSERT(element->get_parent());
			return get_parent_sm(element->get_parent());
		}
	} else {
		return NULL;
	}
}

std::ostream& Document::dump(std::ostream& os) const
{
	Element::dump(os);
	os << ", geometry format: "; 
	switch(geometry_format) {
	case geometryFormatNone:        os << "none"; break;
	case geometryFormatLegacyYED:   os << "yed"; break;
	case geometryFormatCyberiada10: os << "cyb"; break;
	case geometryFormatQt:          os << "qt"; break;
	}
	os << ", meta: {";
	std::vector<String> params;
	if (!metainfo.standard_version.empty()) {
		params.push_back("standard version: '" + metainfo.standard_version + "'");
	}
	for (std::vector<std::pair<String, String>>::const_iterator i = metainfo.strings.begin();
		 i != metainfo.strings.end();
		 i++) {
		params.push_back(i->first + ": '" + i->second + "'");	
	}
	if (metainfo.transition_order != transitionOrderNone) {
		params.push_back(String("transition order: ") +
						 (metainfo.transition_order == transitionOrderExit ? "exit first": "action first"));
	}
	if (metainfo.event_propagation != docEventPropagationNone) {
		params.push_back(String("event propagation: ") +
						 (metainfo.event_propagation == docEventPropagationPropagate ?
						  "propagate events": "block events"));
	}
	for (std::vector<String>::const_iterator i = params.begin(); i != params.end(); i++) {
		os << *i;
		if (std::next(i) != params.end()) {
			os << ", ";
		}
	}
	os << "}";
	ElementCollection::dump(os);
	if (has_geometry()) {
		os << ", bounding rect: " << get_bound_rect();
	}
	os << "}";
	return os;
}

ID Document::generate_sm_id() const
{
	ConstStateMachineList sm = get_state_machines();
	size_t id_num = sm.size();
	ID result;
	do {
		std::ostringstream s;
		s << SM_ID_PREFIX << id_num;
		result = ID(s.str());
		id_num++;
	} while(find_element_by_id(result));	
	return result;
}

ID Document::generate_vertex_id(const Element* p) const
{
	size_t id_num = 0;
	ID result;
	String base_name;
	if (p != NULL && p->get_type() == elementRegion) {
		p = p->get_parent();
	}
	if (p != NULL && p->get_type() != elementRoot && p->get_type() != elementSM &&
		p->get_type() != elementArchitecture) {
		base_name = p->get_id();
	}
	do {
		std::ostringstream s;
		if (base_name.empty()) {
			s << VERTEX_ID_PREFIX << id_num;
		} else {
			s << base_name << QUALIFIED_NAME_SEPARATOR << VERTEX_ID_PREFIX << id_num;
		}
		result = ID(s.str());
		id_num++;
	} while(find_element_by_id(result));	
	return result;
}

ID Document::generate_region_id(const State* state, const ID& reserved) const
{
	size_t id_num = 0;
	ID result;
	do {
		std::ostringstream s;
		s << state->get_id() << REGION_ID_SEP << id_num << REGION_NAME_SUFFIX;
		result = ID(s.str());
		id_num++;
	} while (result == reserved || find_element_by_id(result));
	return result;
}

ID Document::generate_transition_id(const String& source_id, const String& target_id) const
{
	std::ostringstream s;
	size_t id_num = 0;
	String base_name;
	s << source_id << TRANTISION_ID_SEP << target_id;
	base_name = s.str();
	
	String result = ID(base_name);
	while (find_element_by_id(result)) {
		std::ostringstream s2;
		s2 << base_name << TRANTISION_ID_NUM_SEP << id_num;
		result = ID(s2.str());
		id_num++;
	}
	return result;
}

// a comment subject is serialized as an edge <comment>-<target>; a comment may
// carry several subjects to the same target (a link and a name/data fragment),
// so the id must also stay clear of the comment's existing subjects, which
// find_element_by_id does not see
ID Document::generate_subject_id(const Comment* comment, const String& target_id) const
{
	std::ostringstream s;
	s << comment->get_id() << TRANTISION_ID_SEP << target_id;
	String base_name = s.str();
	ID result = ID(base_name);
	size_t id_num = 0;
	bool clash = true;
	while (clash) {
		clash = (find_element_by_id(result) != NULL);
		if (!clash) {
			const std::vector<CommentSubject>& subs = comment->get_subjects();
			for (std::vector<CommentSubject>::const_iterator i = subs.begin(); i != subs.end(); i++) {
				if (i->get_id() == result) { clash = true; break; }
			}
		}
		if (clash) {
			std::ostringstream s2;
			s2 << base_name << TRANTISION_ID_NUM_SEP << id_num++;
			result = ID(s2.str());
		}
	}
	return result;
}

void Document::clean_geometry()
{
	geometry_format = geometryFormatNone;
	ElementCollection::clean_geometry();
	CYB_ASSERT(!has_geometry());
}

void Document::convert_geometry(DocumentGeometryFormat geom_format)
{
	CyberiadaDocument doc;

	CyberiadaGeometryCoordFormat new_node_coord_format, new_edge_coord_format, new_edge_pl_coord_format;
	CyberiadaGeometryEdgeFormat new_edge_geom_format;

	if (geometry_format == geom_format) return ;

	switch (geom_format) {
	case geometryFormatNone:
		new_node_coord_format = new_edge_coord_format = new_edge_pl_coord_format = coordNone;
		new_edge_geom_format = edgeNone;
		break;
	case geometryFormatLegacyYED:
		new_node_coord_format = coordAbsolute;
		new_edge_coord_format = coordLocalCenter;
		new_edge_pl_coord_format = coordAbsolute;
		new_edge_geom_format = edgeCenter;
		break;
	case geometryFormatCyberiada10:
		new_node_coord_format = new_edge_coord_format = new_edge_pl_coord_format = coordLeftTop;
		new_edge_geom_format = edgeBorder;
		break;
	case geometryFormatQt:
		new_node_coord_format = new_edge_coord_format = new_edge_pl_coord_format = coordLocalCenter;
		new_edge_geom_format = edgeBorder;
		break;
	default:
		throw ParametersException("Bad geometry format");
	}

	cyberiada_init_sm_document(&doc);
	to_document(&doc);

	int res = cyberiada_convert_document_geometry(&doc, new_node_coord_format, new_edge_coord_format,
												  new_edge_pl_coord_format, new_edge_geom_format);
	if (res != CYBERIADA_NO_ERROR) {
		cyberiada_cleanup_sm_document(&doc);
		CYB_CHECK_RESULT(res);
	}
	
	update_from_document(geom_format, &doc);

	cyberiada_cleanup_sm_document(&doc);
}

/* the layout options of the C library */
static CyberiadaLayoutOptions layout_options(LayoutRouting routing)
{
	CyberiadaLayoutOptions options;
	cyberiada_default_layout_options(&options);
	options.routing = routing == layoutRoutingOrthogonal ? htRoutingOrthogonal : htRoutingPolyline;
	return options;
}

void Document::reconstruct_geometry(bool reconstruct_sm)
{
	reconstruct_geometry(reconstruct_sm, layoutRoutingPolyline);
}

void Document::reconstruct_geometry(bool reconstruct_sm, LayoutRouting routing)
{
	/* the target format must be set before the export so the
	   reconstructed geometry comes back in this format */
	if (geometry_format == geometryFormatNone) {
		geometry_format = geometryFormatQt;
	}

	CyberiadaDocument doc;
	cyberiada_init_sm_document(&doc);
	to_document(&doc);

	CyberiadaLayoutOptions options = layout_options(routing);
	int res = cyberiada_reconstruct_document_geometry_with(&doc, int(reconstruct_sm), &options);
	if (res != CYBERIADA_NO_ERROR) {
		cyberiada_cleanup_sm_document(&doc);
		CYB_CHECK_RESULT(res);
	}

	update_from_document(geometry_format, &doc);
	
	cyberiada_cleanup_sm_document(&doc);
}

void Document::update_geometry(bool reconstruct_sm)
{
	update_geometry(reconstruct_sm, layoutRoutingPolyline);
}

void Document::update_geometry(bool reconstruct_sm, LayoutRouting routing)
{
	/* the existing geometry is the seed and stays: only the geometry-less
	   elements are laid out, in the document's format */
	if (geometry_format == geometryFormatNone) {
		geometry_format = geometryFormatQt;
	}

	CyberiadaDocument doc;
	cyberiada_init_sm_document(&doc);
	to_document(&doc);

	CyberiadaLayoutOptions options = layout_options(routing);
	int res = cyberiada_update_document_geometry_with(&doc, int(reconstruct_sm), &options);
	if (res != CYBERIADA_NO_ERROR) {
		cyberiada_cleanup_sm_document(&doc);
		CYB_CHECK_RESULT(res);
	}

	update_from_document(geometry_format, &doc);

	cyberiada_cleanup_sm_document(&doc);
}

void Document::arrange_geometry(bool reconstruct_sm)
{
	arrange_geometry(reconstruct_sm, layoutRoutingPolyline);
}

void Document::arrange_geometry(bool reconstruct_sm, LayoutRouting routing)
{
	/* the existing geometry is the seed: the document is laid out anew in
	   its format, arranged as the seed is */
	if (geometry_format == geometryFormatNone) {
		geometry_format = geometryFormatQt;
	}

	CyberiadaDocument doc;
	cyberiada_init_sm_document(&doc);
	to_document(&doc);

	CyberiadaLayoutOptions options = layout_options(routing);
	int res = cyberiada_arrange_document_geometry_with(&doc, int(reconstruct_sm), &options);
	if (res != CYBERIADA_NO_ERROR) {
		cyberiada_cleanup_sm_document(&doc);
		CYB_CHECK_RESULT(res);
	}

	update_from_document(geometry_format, &doc);

	cyberiada_cleanup_sm_document(&doc);
}

Element* Document::copy(Element*) const
{
	 return new Document(*this);
}

Rect Document::get_bound_rect() const
{
	return get_bound_rect(*this);
}

Rect Document::get_bound_rect(const Document& d) const
{
	Rect r;
	if (has_geometry()) {
		for (ElementList::const_iterator i = children.begin(); i != children.end(); i++) {
			r.expand((*i)->get_bound_rect(d), d);
		}
	}
	if (r.valid && center_point.valid) {
		r.x += center_point.x;
		r.y += center_point.y;
	}
	return r;
}

LocalDocument::LocalDocument():
	Document(), file_format(formatCyberiada10), file_format_str(DEFAULT_GRAPHML_FORMAT)
{
}

LocalDocument::LocalDocument(const Document& d, const String& path, DocumentFormat f):
	Document(d), file_path(path), file_format(f)
{
	file_format_str = get_file_format_str();
}

LocalDocument::LocalDocument(const LocalDocument& ld):
	Document(ld), file_path(ld.file_path), file_format(ld.file_format),
	file_format_str(ld.file_format_str)  
{
}

void LocalDocument::reset()
{
	Document::reset();
	file_format = formatCyberiada10;
	file_format_str = DEFAULT_GRAPHML_FORMAT;
	file_path = "";
}

String LocalDocument::get_file_format_str() const
{
	if (file_format == formatCyberiada10) {
		return is_architecture() ? String(CYBERIADA_ARCH_FORMAT) : DEFAULT_GRAPHML_FORMAT;
	} else if (file_format == formatLegacyYEDOstranna) {
		return DEFAULT_YED_FORMAT_OSTRANNA;
	} else if (file_format == formatLegacyYEDBerloga16) {
		return DEFAULT_YED_FORMAT_BERLOGA16;
	} else if (file_format == formatLapki) {
		return DEFAULT_LAPKI_FORMAT;
	} else {
		CYB_ASSERT(file_format == formatLegacyYED);
		return file_format_str;
	}
}

std::ostream& LocalDocument::dump(std::ostream& os) const
{
	os << "LocalDocument: {";
	Document::dump(os);
	if (!file_path.empty()) {
		os << ", file: '" << file_path << "'";
	}
	os << ", format: ";
	if (file_format == formatCyberiada10) {
		os << "cyberiada";
	} else if (file_format == formatLegacyYEDOstranna) {
		os << "yed-ostranna";
	} else if (file_format == formatLegacyYEDBerloga16) {
		os << "yed-berloga";
	} else if (file_format == formatLegacyYED) {
		os << "yed";
	} else if (file_format == formatLapki) {
		os << "lapki";
	} else {
		os << "unknown";
	}
	os << ", " << "format_str: '" << file_format_str << "'}";
	return os;
}

// fopen of a UTF-8 path: the narrow fopen of Windows takes the ANSI code page
static FILE* open_utf8_file(const String& path, const char* mode)
{
#ifdef _WIN32
	try {
		std::wstring_convert<std::codecvt_utf8_utf16<wchar_t>> conv;
		return _wfopen(conv.from_bytes(path).c_str(), conv.from_bytes(mode).c_str());
	} catch (const std::range_error&) {
		// not UTF-8: a path in the ANSI code page
	}
#endif
	return fopen(path.c_str(), mode);
}

void LocalDocument::open(const String& path,
						 DocumentFormat f,
						 DocumentGeometryFormat gf,
						 bool reconstruct,
						 bool reconstruct_sm,
						 bool skip_empty_events,
						 bool simplify_ids,
						 bool skip_meta_format,
						 bool strict)
{
	open(path, f, gf, reconstruct, reconstruct_sm, skip_empty_events, simplify_ids, skip_meta_format, strict, false);
}

void LocalDocument::open(const String& path,
						 DocumentFormat f,
						 DocumentGeometryFormat gf,
						 bool reconstruct,
						 bool reconstruct_sm,
						 bool skip_empty_events,
						 bool simplify_ids,
						 bool skip_meta_format,
						 bool strict,
						 bool architecture)
{
	FILE* file = open_utf8_file(path, "rb");
	if (!file) {
		throw FileException("Cannot open file " + path);
	}
	std::string content;
	char chunk[BUFSIZ];
	size_t n;
	while ((n = fread(chunk, 1, sizeof(chunk), file)) > 0) {
		content.append(chunk, n);
	}
	bool failed = ferror(file) != 0;
	fclose(file);
	if (failed) {
		throw FileException("Cannot read file " + path);
	}
	if (content.length() == 0) {
		throw FileException("File " + path + " is empty");
	}

	reset();	
	file_format = f;
	decode(content, file_format, file_format_str, gf, reconstruct, reconstruct_sm, skip_empty_events, simplify_ids,
		   skip_meta_format, strict, architecture);
	file_path = path;
}

void LocalDocument::save(bool round, bool skip_geometry, bool check_initial,
						 bool strict_actions, bool skip_empty_behavior)
{
	String buffer;
	encode(buffer, file_format, round, skip_geometry, check_initial,
		   strict_actions, skip_empty_behavior);

	FILE* file = open_utf8_file(file_path, "wb");
	if (!file) {
		throw FileException("Cannot open file " + file_path);
	}
	bool failed = fwrite(buffer.c_str(), 1, buffer.length(), file) != buffer.length();
	if (fclose(file) != 0 || failed) {
		throw FileException("Cannot write file " + file_path);
	}
}

void LocalDocument::save_as(const String& path,
							DocumentFormat f,
							bool round,
							bool skip_geometry,
							bool check_initial,
							bool strict_actions,
							bool skip_empty_behavior)
{
	String old_path = file_path;
	DocumentFormat old_format = file_format;
	String old_format_str = file_format_str;

	file_path = path;
	if (f != formatDetect) {
		file_format = f;
		file_format_str = get_file_format_str();
	}
	try {
		save(round, skip_geometry, check_initial, strict_actions, skip_empty_behavior);
	} catch (const Exception&) {
		/* the document keeps its file while the new one is not written */
		file_path = old_path;
		file_format = old_format;
		file_format_str = old_format_str;
		throw;
	}
}

void LocalDocument::set_file(const String& path, DocumentFormat f)
{
	file_path = path;
	file_format = f;
	file_format_str = get_file_format_str();
}

Element* LocalDocument::copy(Element*) const
{
	 return new LocalDocument(*this);
}

// -----------------------------------------------------------------------------
// Library lifecycle
// -----------------------------------------------------------------------------

void Cyberiada::cleanup_library()
{
	cyberiada_cleanup_library();
}
