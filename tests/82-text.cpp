/* -----------------------------------------------------------------------------
 * The Cyberiada GraphML C++ library implemention
 *
 * The text notation CyberiadaML-Text and its references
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

template <typename E> static bool throws(Document& d, const String& reference)
{
	try {
		d.find_element_by_reference(reference);
	} catch (const E&) {
		return true;
	}
	return false;
}

int main(int, char**)
{
	try {
		Document d;
		StateMachine* sm = d.new_state_machine("Lift");
		InitialPseudostate* init = d.new_initial(sm);
		State* idle = d.new_state(sm, "Idle", Action(actionEntry, "lamp_off();"));
		State* moving = d.new_state(sm, "Moving");
		State* up = d.new_state(moving, "Up");
		State* down = d.new_state(moving, "Down");
		d.new_transition(sm, transitionExternal, init, idle, Action());
		Transition* call = d.new_transition(sm, transitionExternal, idle, up, Action("CALL", "floor > 0", "go();"));
		Comment* note = d.new_comment(sm, "The lift serves the calls.");
		d.add_comment_to_element(note, call);

		const String text = d.encode_text(true);
		CYB_ASSERT(text ==
				   "sm Lift\n"
				   "  initial -> Idle\n"
				   "  state Idle\n"
				   "    entry/ lamp_off();\n"
				   "    CALL [floor > 0] -> Up / go();\n"
				   "  state Moving\n"
				   "    state Up\n"
				   "    state Down\n"
				   "  comment on Idle CALL [floor > 0] -> Up\n"
				   "    The lift serves the calls.\n");
		const String full = d.encode_text();
		CYB_ASSERT(full.find("format: CyberiadaML-Text-") == 0);
		CYB_ASSERT(full.find("  standardVersion/ 1.0\n") != String::npos);
		CYB_ASSERT(full.find(text) == full.size() - text.size());

		const Document& cd = d;
		CYB_ASSERT(cd.find_element_by_reference("Lift::Moving::Up") == up);
		CYB_ASSERT(d.find_element_by_reference("Down") == down);
		CYB_ASSERT(d.find_element_by_reference("Lift") == sm);
		CYB_ASSERT(d.find_element_by_reference("#initial") == init);
		CYB_ASSERT(d.find_element_by_reference("#comment") == note);
		CYB_ASSERT(d.find_element_by_reference("Idle -> Up") == call);
		CYB_ASSERT(d.reference_to_element(up) == "Moving::Up");
		CYB_ASSERT(d.reference_to_element(note) == "#comment");
		CYB_ASSERT(d.reference_to_element(call) == "Idle CALL [floor > 0] -> Up");

		CYB_ASSERT(throws<NotFoundException>(d, "Stopped"));
		CYB_ASSERT(throws<ParametersException>(d, "Moving::"));
		d.new_state(idle, "Up");
		CYB_ASSERT(throws<AmbiguousReferenceException>(d, "Up"));
		CYB_ASSERT(d.find_element_by_reference("Moving::Up") == up);

		Document arch;
		arch.reset_architecture("Board", "");
		CYB_ASSERT(throws<NotImplementedException>(arch, "Board"));
	} catch (const Cyberiada::Exception& e) {
		cerr << e.str() << endl;
		return 1;
	}
	return 0;
}
