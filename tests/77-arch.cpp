/* -----------------------------------------------------------------------------
 * The Cyberiada GraphML C++ library implemention
 *
 * The EXT-ARCH documents: the opt-in reading, the model, the records, the
 * check, the writer, the diff and the factory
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

static void open_document(LocalDocument& d, const String& path, bool strict, bool architecture)
{
	d.open(path, formatCyberiada10, geometryFormatCyberiada10, false, false, false, false, false,
		   strict, architecture);
}

static void decode_document(Document& d, const String& buffer)
{
	DocumentFormat f = formatCyberiada10;
	String format_str;
	d.decode(buffer, f, format_str, geometryFormatCyberiada10, false, false, false, false, false, true, true);
}

static const ElementDiff* find_diff(const DocumentDiff& diff, const ID& id)
{
	for (size_t i = 0; i < diff.machines.size(); i++) {
		const ElementDiffList& elements = diff.machines[i].elements;
		for (size_t j = 0; j < elements.size(); j++) {
			if (elements[j].second == id) {
				return &(elements[j]);
			}
		}
	}
	return NULL;
}

template <class E> static bool throws(E e)
{
	try {
		e();
	} catch (const Exception&) {
		return true;
	}
	return false;
}

int main(int, char** argv)
{
	try {
		String prefix = string(argv[0]) + "-";
		DiffOptions geometry;
		geometry.geometry = true;

		// a program reading state machines never takes an architecture for one
		try {
			LocalDocument plain;
			open_document(plain, prefix + "links.graphml", false, false);
			return 1;
		} catch (const CybMLException& e) {
			CYB_ASSERT(e.str().find("architecture") != String::npos);
		}

		// the model of an architecture
		LocalDocument links;
		open_document(links, prefix + "links.graphml", true, true);
		CYB_ASSERT(links.is_architecture());
		CYB_ASSERT(links.get_state_machines().empty());
		CYB_ASSERT(links.get_file_format_str() == CYBERIADA_ARCH_FORMAT);
		CYB_ASSERT(links.meta().standard_version.empty());
		CYB_ASSERT(links.meta().get_string("platform") == "ArduinoUno");
		CYB_ASSERT(links.get_name() == "Links");
		const Architecture* arch = links.get_architecture();
		CYB_ASSERT(arch && arch->get_id() == "G");
		CYB_ASSERT(links.get_meta_element() && links.get_meta_element()->get_parent() == arch);
		const Level* level = static_cast<const Level*>(links.find_element_by_id("lScenario"));
		CYB_ASSERT(level->get_type() == elementLevel);
		CYB_ASSERT(level->get_level_kind() == "scenario" && level->get_time() == "10 ms");
		const ArchElement* uno = static_cast<const ArchElement*>(links.find_element_by_id("uno"));
		CYB_ASSERT(uno->get_type() == elementArchElement && uno->get_parent() == level);
		CYB_ASSERT(uno->get_element_type() == "arduino-uno-r3" && uno->get_run() == "main.graphml");
		CYB_ASSERT(uno->get_title().empty());
		CYB_ASSERT(uno->get_ports().size() == 3 && uno->get_ports()[2]->get_name() == "USB");
		const ArchElement* robot = static_cast<const ArchElement*>(links.find_element_by_id("robot"));
		CYB_ASSERT(robot->get_title() == "Robot computer");
		CYB_ASSERT(robot->get_records().size() == 4 && robot->get_records()[2].name == "colour");
		CYB_ASSERT(links.find_element_by_id("j1")->get_type() == elementJunction);
		CYB_ASSERT(arch->get_connections().size() == 4);
		const Connection* d1 = static_cast<const Connection*>(links.find_element_by_id("d1"));
		CYB_ASSERT(d1->get_label() == "CSV" && d1->source_element_id() == "uno:USB");
		CYB_ASSERT(d1->has_polyline() && d1->has_geometry_label_point());
		const Comment* note = static_cast<const Comment*>(links.find_element_by_id("cNote"));
		CYB_ASSERT(note->get_subjects().size() == 5 && note->get_subjects()[3].get_element() == d1);
		CYB_ASSERT(links.check_arch().empty());
		cout << links << endl;

		// written in its dialect and read back strictly, the same document
		String buffer;
		links.encode(buffer);
		CYB_ASSERT(buffer.find(CYBERIADA_ARCH_FORMAT) != String::npos);
		CYB_ASSERT(buffer.find("standardVersion") == String::npos);
		Document back;
		decode_document(back, buffer);
		CYB_ASSERT(!links.diff(back, geometry).changed());
		CYB_ASSERT(throws([&]() { String b; links.encode(b, formatLapki); }));
		CYB_ASSERT(throws([&]() { String b; links.encode(b, formatLegacyYED); }));

		// the coordinates of the editor and back
		LocalDocument copy(links);
		CYB_ASSERT(!links.diff(copy, geometry).changed());
		copy.convert_geometry(geometryFormatQt);
		copy.convert_geometry(geometryFormatCyberiada10);
		CYB_ASSERT(!links.diff(copy, geometry).changed());

		// the records: in place or appended, a change is a RECORDS difference
		ArchElement* edited = static_cast<ArchElement*>(copy.find_element_by_id("robot"));
		edited->set_record("colour", "blue");
		edited->set_record("weight", "2 kg");
		CYB_ASSERT(edited->get_records()[2].value == "blue" && edited->get_records()[4].name == "weight");
		CYB_ASSERT(edited->has_record("weight") && edited->get_record("weight") == "2 kg");
		edited->remove_record("weight");
		CYB_ASSERT(throws([&]() { edited->remove_record("weight"); }));
		CYB_ASSERT(throws([&]() { edited->get_record("weight"); }));
		CYB_ASSERT(throws([&]() { edited->set_record("", "x"); }));
		static_cast<Connection*>(copy.find_element_by_id("d1"))->set_record("label", "JSON");
		DocumentDiff diff = links.diff(copy);
		const ElementDiff* robot_diff = find_diff(diff, "robot");
		const ElementDiff* d1_diff = find_diff(diff, "d1");
		CYB_ASSERT(robot_diff && robot_diff->kind == diffKindNode && robot_diff->flags == diffRecords);
		CYB_ASSERT(d1_diff && d1_diff->kind == diffKindConnection && d1_diff->flags == diffRecords);
		CYB_ASSERT(find_diff(diff, "uno")->flags == 0);

		// no layout of an architecture yet
		CYB_ASSERT(throws([&]() { copy.reconstruct_geometry(false); }));

		// a draft: refused by the strict mode, listed by the check
		try {
			LocalDocument strict_draft;
			open_document(strict_draft, prefix + "port-in-root.graphml", true, true);
			return 1;
		} catch (const ArchException&) {
		}
		LocalDocument draft;
		open_document(draft, prefix + "port-in-root.graphml", false, true);
		ArchFindingList findings = draft.check_arch();
		CYB_ASSERT(findings.size() == 1);
		CYB_ASSERT(findings[0].requirement == "CGML-ARCH-5.1-1" && findings[0].rule == "ARCH-5");
		CYB_ASSERT(!findings[0].element.empty() && !findings[0].message.empty());

		// the option leaves a state machine as it is
		LocalDocument machine;
		open_document(machine, prefix + "machine.graphml", true, true);
		CYB_ASSERT(!machine.is_architecture() && !machine.get_architecture());
		CYB_ASSERT(machine.get_state_machines().size() == 1 && machine.check_arch().empty());

		// the factory
		LocalDocument built;
		CYB_ASSERT(throws([&]() { built.reset_architecture("", "ArduinoUno"); }));
		built.reset_architecture("Systems", "");
		CYB_ASSERT(built.is_architecture() && built.meta().get_string("platform").empty() && built.check_arch().empty());
		built.reset_architecture("Built", "ArduinoUno");
		Architecture* root = built.get_architecture();
		CYB_ASSERT(root && built.is_architecture());
		CYB_ASSERT(throws([&]() { built.new_state_machine("SM"); }));
		ArchElement* board = built.new_arch_element(root, "uno", "arduino-uno-r3", Rect(20, 40, 200, 120));
		board->set_record("run", "main.graphml");
		Port* d2 = built.new_port(board, "D2", Point(60, -60));
		CYB_ASSERT(d2->get_id() == "uno:D2");
		CYB_ASSERT(throws([&]() { built.new_port(board, "D2"); }));
		Level* scenario = built.new_level(root, "Scenario", "scenario", Rect(300, 0, 200, 160));
		scenario->set_record("time", "10 ms");
		ArchElement* ok = built.new_arch_element(scenario, "ok", "button", Rect(20, 40, 70, 40));
		Port* ok1 = built.new_port(ok, "1", Point(35, 0));
		CYB_ASSERT(throws([&]() { built.new_arch_element(ok, "bad", "button"); }));
		Junction* j = built.new_junction(root, Point(250, 20));
		CYB_ASSERT(throws([&]() { built.new_connection(root, ok, d2); }));
		built.new_connection(root, ok1, j);
		Connection* wire = built.new_connection(root, j, d2);
		wire->set_record("label", "wire");
		Comment* comment = built.new_comment(root, "The button starts the game.", Rect(20, 200, 160, 40));
		built.add_comment_to_element(comment, wire);
		built.add_comment_to_element(comment, scenario);
		CYB_ASSERT(built.check_arch().empty());
		built.save_as(string(argv[0]) + ".graphml", formatCyberiada10);
		LocalDocument reread;
		open_document(reread, string(argv[0]) + ".graphml", true, true);
		CYB_ASSERT(reread.get_name() == "Built" && reread.check_arch().empty());
	} catch (const Cyberiada::Exception& e) {
		cerr << e.str() << endl;
		return 1;
	}
	return 0;
}
