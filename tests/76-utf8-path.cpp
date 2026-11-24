/* -----------------------------------------------------------------------------
 * The Cyberiada GraphML C++ library implemention
 *
 * The UTF-8 file path test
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

// "-диаграмма.graphml": the paths are UTF-8 on every platform
#define UTF8_SUFFIX "-\xd0\xb4\xd0\xb8\xd0\xb0\xd0\xb3\xd1\x80\xd0\xb0\xd0\xbc\xd0\xbc\xd0\xb0.graphml"

int main(int, char** argv)
{
	String path = string(argv[0]) + UTF8_SUFFIX;
	Document d;
	StateMachine* sm = d.new_state_machine("SM");
	d.new_state(sm, "First state", Action(), Rect(50, 50, 100, 25));
	try {
		LocalDocument(d, path).save(true);
		LocalDocument ld;
		ld.open(path, formatDetect);
		CYB_ASSERT(ld.get_file_path() == path);
		CYB_ASSERT(ld.get_state_machines().size() == 1);
		ld.save();
	} catch (const Cyberiada::Exception& e) {
		cerr << e.str() << endl;
		return 1;
	}
	return 0;
}
