/* -----------------------------------------------------------------------------
 * The Cyberiada GraphML C++ library implemention
 *
 * The do activity and the formal names: written, read again, copied
 * and compared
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
		sm->set_formal_name("machine");
		InitialPseudostate* init = d.new_initial(sm);
		State* s = d.new_state(sm, "S");
		s->set_formal_name("state");
		s->set_collapsed(true);
		d.new_transition(sm, transitionExternal, init, s, Action());
		s->add_action(Action(actionEntry, "start()"));
		s->add_action(Action(actionDo, "spin()"));
		CYB_ASSERT(s->get_actions().back().get_type() == actionDo);
		CYB_ASSERT(s->get_actions().back().to_str() == "do, behavior: 'spin()'");

		// neither a guard on the activity nor a transition with it
		try {
			Action guarded(actionDo);
			guarded.update("", "ready", "spin()");
			s->add_action(guarded);
			return 1;
		} catch (const ParametersException&) {
			CYB_ASSERT(s->get_actions().size() == 2);
		}
		try {
			d.new_transition(sm, transitionExternal, s, s, Action(actionDo, "spin()"));
			return 1;
		} catch (const ParametersException&) {
		}

		// written and read again, with the formal names of the machine and the state
		String buffer, format_str;
		DocumentFormat format = formatCyberiada10;
		d.encode(buffer);
		CYB_ASSERT(buffer.find("do/\nspin()") != String::npos);
		Document read;
		read.decode(buffer, format, format_str);
		const StateMachine* read_sm = read.get_state_machines().front();
		CYB_ASSERT(read_sm->get_formal_name() == "machine");
		const State* read_s = static_cast<const State*>(read_sm->find_element_by_id(s->get_id()));
		CYB_ASSERT(read_s && read_s->get_formal_name() == "state");
		CYB_ASSERT(read_s->get_actions().size() == 2);
		CYB_ASSERT(read_s->get_actions().back().get_type() == actionDo);
		CYB_ASSERT(read_s->get_actions().back().get_behavior() == "spin()");
		CYB_ASSERT(read_s->compare_actions(*s) == 0);

		// a copy keeps the actions, the formal names and the flag
		Document copy(d);
		const State* copy_s = static_cast<const State*>(copy.find_element_by_id(s->get_id()));
		CYB_ASSERT(copy_s->get_formal_name() == "state");
		CYB_ASSERT(copy_s->is_collapsed());
		CYB_ASSERT(copy_s->compare_actions(*s) == 0);

		// another activity is a difference
		State* other = d.new_state(sm, "Other");
		other->add_action(Action(actionEntry, "start()"));
		other->add_action(Action(actionDo, "stop()"));
		CYB_ASSERT(s->compare_actions(*other) & adiffActions);

		// two activities are joined into one
		other->add_action(Action(actionDo, "spin()"));
		d.encode(buffer);
		read.decode(buffer, format, format_str);
		const State* joined = static_cast<const State*>(read.find_element_by_id(other->get_id()));
		CYB_ASSERT(joined->get_actions().size() == 2);
		CYB_ASSERT(joined->get_actions().back().get_behavior() == "stop()\nspin()");
	} catch (const Cyberiada::Exception& e) {
		cerr << e.str() << endl;
		return 1;
	}
	return 0;
}
