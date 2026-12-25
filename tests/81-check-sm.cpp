/* -----------------------------------------------------------------------------
 * The Cyberiada GraphML C++ library implemention
 *
 * The check of the PNST 984 constraints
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

int main(int, char**)
{
	try {
		Document d;
		StateMachine* sm = d.new_state_machine("SM");
		InitialPseudostate* init = d.new_initial(sm);
		ChoicePseudostate* choice = d.new_choice(sm);
		State* s = d.new_state(sm, "S");
		d.new_transition(sm, transitionExternal, init, choice, Action());
		Transition* t = d.new_transition(sm, transitionExternal, choice, s, Action("", "else", ""));
		CYB_ASSERT(d.check_sm().empty());

		// a transition from a pseudostate has no event
		t->get_action().update("EVENT", "else", "");
		SMFindingList findings = d.check_sm();
		CYB_ASSERT(findings.size() == 1);
		CYB_ASSERT(findings[0].clause == "7.6.5");
		CYB_ASSERT(findings[0].element == t->get_id());
		CYB_ASSERT(!findings[0].message.empty());

		// the document is read and written as before
		String buffer, format_str;
		DocumentFormat format = formatCyberiada10;
		d.encode(buffer);
		Document read;
		read.decode(buffer, format, format_str);
		CYB_ASSERT(read.check_sm().size() == findings.size());
	} catch (const Cyberiada::Exception& e) {
		cerr << e.str() << endl;
		return 1;
	}
	return 0;
}
