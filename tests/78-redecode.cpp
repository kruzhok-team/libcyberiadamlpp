/* -----------------------------------------------------------------------------
 * The Cyberiada GraphML C++ library implemention
 *
 * The document bounds under the Qt geometry: an overhang the C bound misses
 * keeps the frame, a document read again forgets the origin of the one it
 * replaces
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

// the links of test 77: a stored polyline outside the C bounding rect
static const char* const OVERHANG_INPUT = "77-arch.test-links.graphml";

static void decode_qt(Document& d, const String& buffer)
{
	DocumentFormat f = formatCyberiada10;
	String format_str;
	d.decode(buffer, f, format_str, geometryFormatQt, false, false, false, false, false, false, true);
}

static void open_document(LocalDocument& d, const String& path, DocumentGeometryFormat gf)
{
	d.open(path, formatCyberiada10, gf, false, false, false, false, false, false, true);
}

static bool same(const Rect& a, const Rect& b, const char* what)
{
	if (a.almost_equal(b)) return true;
	cerr << what << ": " << a << " instead of " << b << endl;
	return false;
}

int main(int, char** argv)
{
	try {
		String path(argv[0]);
		size_t slash = path.find_last_of("/\\");
		String folder = slash == String::npos ? String() : path.substr(0, slash + 1);

		// the overhang: the Qt bounds are the left-top ones centred
		LocalDocument left_top, centred;
		open_document(left_top, folder + OVERHANG_INPUT, geometryFormatCyberiada10);
		open_document(centred, folder + OVERHANG_INPUT, geometryFormatQt);
		Rect lt = left_top.get_bound_rect();
		if (!same(centred.get_bound_rect(), Rect(lt.x + lt.width / 2, lt.y + lt.height / 2, lt.width, lt.height),
				  "an overhang")) {
			return 1;
		}

		LocalDocument arch;
		arch.reset_architecture("Plain", "ArduinoUno");
		// off the origin: a kept origin would double its centre
		arch.new_arch_element(arch.get_architecture(), "R1", "resistor", Rect(300, 200, 80, 30));
		String arch_buffer;
		arch.encode(arch_buffer, formatCyberiada10);
		LocalDocument fresh;
		decode_qt(fresh, arch_buffer);

		// the undo of an editor: the document read again over the overhang one
		LocalDocument again;
		open_document(again, folder + OVERHANG_INPUT, geometryFormatQt);
		decode_qt(again, arch_buffer);
		if (!same(again.get_bound_rect(), fresh.get_bound_rect(), "read again")) {
			return 1;
		}
	} catch (const Cyberiada::Exception& e) {
		cerr << e.str() << endl;
		return 1;
	}
	return 0;
}
