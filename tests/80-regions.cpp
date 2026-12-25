/* -----------------------------------------------------------------------------
 * The Cyberiada GraphML C++ library implemention
 *
 * Several regions of a state: read, written, edited, copied, compared,
 * their geometry
 *
 * Copyright (C) 2026 Alexey Fedoseev <aleksey@fedoseev.net>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see https://www.gnu.org/licenses/
 * ----------------------------------------------------------------------------- */

#include <iostream>
#include "cyberiadamlpp.h"
#include "testutils.h"

using namespace Cyberiada;
using namespace std;

template<typename F>
static bool refused(F f)
{
	try {
		f();
	} catch (const ParametersException&) {
		return true;
	}
	return false;
}

static const State* find_state(const Document& d, const ID& id)
{
	return dynamic_cast<const State*>(d.find_element_by_id(id));
}

static void check_read(const String& path)
{
	LocalDocument d;
	d.open(path, formatCyberiada10, geometryFormatNone, false, false, false, false, false, true);
	const StateMachine* sm = d.get_state_machines().front();
	const State* p = find_state(d, "p0");
	CYB_ASSERT(p && p->is_composite_state() && p->has_regions());
	vector<const Region*> regions = p->get_regions();
	CYB_ASSERT(regions.size() == 2);
	CYB_ASSERT(p->children_count() == regions.size());
	CYB_ASSERT(regions[0]->get_id() == "p0-0:");
	CYB_ASSERT(regions[1]->get_id() == "p0-1:");
	CYB_ASSERT(!regions[0]->has_name());
	CYB_ASSERT(regions[0]->has_initial() && regions[1]->has_initial());
	CYB_ASSERT(p->get_substates().size() == 2);
	const State* left = find_state(d, "r1s");
	CYB_ASSERT(left->get_parent() == regions[0]);
	CYB_ASSERT(left->qualified_name() == "Parallel::Left");
	CYB_ASSERT(d.get_parent_sm(left) == sm);

	// written and read again, copied, compared
	String buffer, format_str;
	DocumentFormat format = formatCyberiada10;
	d.encode(buffer);
	Document again;
	again.decode(buffer, format, format_str);
	CYB_ASSERT(again.dump_to_str() == Document(d).dump_to_str());
	CYB_ASSERT(d.diff(again).flags == 0);
	CYB_ASSERT(sm->check_isomorphism(*again.get_state_machines().front(), false) & smiIdentical);
	again.find_element_by_id("r2s")->set_name("Other");
	CYB_ASSERT(d.diff(again).flags != 0);
}

static void check_edit()
{
	const double state_size = 400, region_size = 150, child_size = 50, shift = 10;
	Document d(geometryFormatCyberiada10);
	StateMachine* sm = d.new_state_machine("SM");
	State* s = d.new_state(sm, "s", "S", Action(), Rect(shift, shift, state_size, state_size),
						   Rect(shift, shift, region_size, region_size));
	State* a = d.new_state(s, "a", "A", Action(), Rect(shift, shift, child_size, child_size));
	CYB_ASSERT(!s->has_regions() && s->get_regions().empty());

	// the children and the rect of the only region get a region of their own
	Region* second = d.new_region(s, Rect(shift, region_size, region_size, region_size));
	CYB_ASSERT(s->has_regions() && s->get_regions().size() == 2);
	Region* first = s->get_regions().front();
	CYB_ASSERT(first->get_id() == "s-0:" && second->get_id() == "s-1:");
	CYB_ASSERT(a->get_parent() == first);
	CYB_ASSERT(first->get_geometry_rect().width == region_size);
	CYB_ASSERT(!s->has_region_geometry());

	State* b = d.new_state(second, "B", Action(), Rect(shift, shift, child_size, child_size));
	CYB_ASSERT(b->get_id() == "s::n0");

	CYB_ASSERT(refused([&]() { d.new_state(s, "C"); }));
	CYB_ASSERT(refused([&]() { d.new_comment(s, "C"); }));
	CYB_ASSERT(refused([&]() { d.new_region(s, "s-0:"); }));
	CYB_ASSERT(refused([&]() { d.new_region(NULL); }));
	CYB_ASSERT(refused([&]() { d.new_region(d.new_submachine_state(sm, sm->get_id())); }));
	CYB_ASSERT(refused([&]() { d.new_transition(sm, transitionExternal, a, second, Action("E")); }));
	CYB_ASSERT(refused([&]() { d.new_transition(sm, transitionExternal, first, b, Action("E")); }));
	CYB_ASSERT(refused([&]() { d.add_comment_to_element(d.new_comment(sm, "C"), first); }));

	Polyline bend;
	bend.push_back(Point(shift, state_size));
	d.new_transition(sm, transitionExternal, a, b, Action("E"), bend);

	// the geometry keeps through the formats and the file
	const DocumentGeometryFormat formats[] = {geometryFormatQt, geometryFormatCyberiada10};
	Document converted(d);
	for (size_t i = 0; i < sizeof(formats) / sizeof(*formats); i++) {
		converted.convert_geometry(formats[i]);
		CYB_ASSERT(find_state(converted, "s")->get_regions().size() == 2);
		CYB_ASSERT(converted.get_bound_rect().width == d.get_bound_rect().width);
		CYB_ASSERT(converted.get_bound_rect().height == d.get_bound_rect().height);
	}
	CYB_ASSERT(find_state(converted, "a")->get_geometry_rect().almost_equal(a->get_geometry_rect()));
	CYB_ASSERT(find_state(converted, "s")->get_regions()[1]->get_geometry_rect().almost_equal(
				   second->get_geometry_rect()));

	Document cleaned(d);
	cleaned.clean_geometry();
	CYB_ASSERT(!find_state(cleaned, "s")->get_regions().front()->has_geometry());
	cleaned.reconstruct_geometry(true);
	CYB_ASSERT(find_state(cleaned, "a")->has_geometry());

	// a state with the last region is written as a state with one region
	s->remove_element(first->get_id());
	CYB_ASSERT(s->has_regions() && s->get_regions().size() == 1);
	d.get_state_machines().front()->remove_element("a-" + b->get_id());
	String buffer, format_str;
	DocumentFormat format = formatCyberiada10;
	d.encode(buffer);
	Document again;
	again.decode(buffer, format, format_str, geometryFormatCyberiada10);
	const State* one = find_state(again, "s");
	CYB_ASSERT(!one->has_regions() && one->children_count() == 1);
	CYB_ASSERT(one->get_region_geometry_rect().almost_equal(second->get_geometry_rect()));
}

int main(int, char** argv)
{
	try {
		check_read(string(argv[0]) + "-input.graphml");
		check_edit();
	} catch (const Cyberiada::Exception& e) {
		cerr << e.str() << endl;
		return 1;
	}
	return 0;
}
