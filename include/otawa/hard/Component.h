/*
 *	Component class interface
 *
 *	This file is part of OTAWA
 *	Copyright (c) 2025, IRIT UPS.
 *
 *	OTAWA is free software; you can redistribute it and/or modify
 *	it under the terms of the GNU General Public License as published by
 *	the Free Software Foundation; either version 2 of the License, or
 *	(at your option) any later version.
 *
 *	OTAWA is distributed in the hope that it will be useful,
 *	but WITHOUT ANY WARRANTY; without even the implied warranty of
 *	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *	GNU General Public License for more details.
 *
 *	You should have received a copy of the GNU General Public License
 *	along with OTAWA; if not, write to the Free Software
 *	Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
 */
#ifndef OTAWA_HARD_COMPONENT_H
#define OTAWA_HARD_COMPONENT_H

#include <otawa/prop/AbstractIdentifier.h>

namespace otawa { namespace hard {

class Component: public NamedObject {
public:
	Component(cstring public_name = "");
	virtual const string& getName() const = 0;
	inline t::uint id() const { return _id; }
	inline t::uint depth() const { return _depth; }
private:
	t::uint _id, _depth;
};

}}	// otawa::hard

#endif	// OTAWA_HARD_COMPONENT_H
