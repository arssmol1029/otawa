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

#include <otawa/hard/Component.h>

namespace otawa { namespace hard {

/**
 * @class Component: public AbstractIdentifier
 * Base class of all hardware components.
 *
 * This class allows:
 *	* to have a unique identifier by component,
 * 	* for memory component, to have a depth in the memory hierarchy (starting at 0, the processor itself).
 *
 * @ingroup hard
 */

/**
 * Build a component.
 * @param public_name	Name used in the @ref AbstractIdentifier that makes
 * 						this component reachable from OTAWA's property system
 * 						(optional, default "").
 */
Component::Component(cstring public_name)
:	NamedObject(public_name),
	_id(-1),
	_depth(-1)
{
}

/**
 * @fn const string& Component::getName() const;
 * Get the name of the component.
 * @return	Name.
 */

/**
 * @fn t::uint Component::id() const;
 * Get the identifier of the component.
 * @return Identifier (or -1 if not assigned).
 */

/**
 * @fn t::uint Component::depth() const;
 * Get the depth of the component if it is involved in memory hierarchy.
 * @return	Depth of the component.
 */

}}	// otawa::hard

