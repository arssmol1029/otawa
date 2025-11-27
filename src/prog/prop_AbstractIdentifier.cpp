/*
 * OTAWA -- WCET computation framework
 * Copyright (C) 2003-08  IRIT - UPS <casse@irit.fr>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program; if not, write to the Free Software Foundation, Inc.,
 * 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.package ojawa;
 */

#include <elm/io.h>
#include <elm/data/HashMap.h>
#include <elm/util/Initializer.h>
#include <elm/sys/Plugger.h>

#include <otawa/prop/info.h>
#include <otawa/prog/Manager.h>
#include "../../include/otawa/prop.h"

using namespace elm;

#define TRACE(txt) //cerr << txt << io::endl;

namespace otawa {

/**
 * @class DuplicateIdentifierException
 * This exception is thrown when two identifier with the same name are
 * declared.
 * @ingroup prop
 */


/**
 * Build a new exception.
 * @param name	Name of identifier causing the exception.
 */
DuplicateIdentifierException::DuplicateIdentifierException(String name)
: otawa::Exception(_ << "identifier \"" << name << "\" is already declared") {
}


/**
 * @class StringConversionException;
 * Exception raised by AbstractIdentifier::fromString() if the given string
 * does not match the type of the property.
 * @ingroup prop
 */

///
StringConversionException::StringConversionException()
: otawa::Exception(_ << "string conversion error") {
}

///
static class Init {
public:
	Init(void): init(false) { init.startup(); }
	HashMap<string, NamedObject *> map;
	Initializer<NamedObject> init;
	Initializer<p::abstract_alias> aliases;
} ids;


/**
 * @class NamedObject
 * Base class of objects that can be retrieved by name.
 * @ingroup prop
 */

/**
 * Anonymous named object.
 */
NamedObject::NamedObject() {}

/**
 * A named object with the provided name. It is automatically added to the map
 * of named objects.
 */
NamedObject::NamedObject(const string& name): _name(name) {
	if(name)
		ids.init.record(this);
}

///
NamedObject::~NamedObject() {
}

/**
 * Find a named object by its name.
 * @param name	Name of looked object.
 * @return		Found object or null.
 */
NamedObject *NamedObject::find(const string& name) {
	return ids.map.get(name, 0);
}


/**
 * For internal use only.
 */
void NamedObject::initialize() {
	ASSERT(_name != "");
	TRACE("initialize(" << (void *)this << ", " << _name << ")");
	if(ids.map.get(_name)) {
		cerr << "FATAL ERROR: identifier \"" << _name << "\" defined multiple times." << io::endl;
		throw DuplicateIdentifierException(_name);
	}
	ids.map.add(_name, this);
}


/**
 * Get a named object from a plug-in.
 * @param name	Name of the object.
 * @return		Found object or null.
 */
NamedObject *NamedObject::getPluginObject(string name) {
	auto res = find(name);
	if(!res) {
		initPaths();
		plugger.setVerbose(true);

		// build the plug-in path
		StringBuffer buf;
		int start = 0, end = name.indexOf("::");
		while(end > -1) {
			buf << name.substring(start, end - start) << '/';
			start = end + 2;
			end = name.indexOf("::", start);
		}
		buf << name.substring(start);
		auto cname = buf.toString();

		// iterates on components
		while(true) {
			int pos = cname.lastIndexOf('/');
			auto *plugin = plugger.plug(cname);
			if(plugin) {
				cerr << "INFO: plugged " << plugin->name() << " (" << plugin->path() << ")" << io::endl;
				break;
			}
			if(pos < 0) {
				cerr << "ERROR: " << "cannot resolve " << name << io::endl;
				break;
			}
			cname = cname.substring(0, pos);
		}

		// get the final symbol
		res = find(name);
	}
	return res;
}

/**
 * Initialize the paths used to retrieve plug-ins.
 */
void NamedObject::initPaths() {
	static bool initialized = false;
	if(initialized)
		return;
	initialized = true;
	plugger.resetPaths();
	plugger.addPath(sys::Path::current() / ".otawa");
	plugger.addPath(sys::Path::home().append(".otawa"));
	plugger.addPath(MANAGER.prefixPath() / "lib/otawa");
}

///
sys::Plugger NamedObject::plugger(OTAWA_PLUGIN_NAME, OTAWA_PLUGIN_VERS);


/**
 * @class AbstractIdentifier
 * Represents a unique identifier used by the annotation system.
 * Identifier pointers may be compared for testing equality.
 *
 * @par Information on identifiers
 *
 * To have nice display of identifier and their value, one can provide
 * to the OTAWA identifier system informations for human reading.
 * As an identifier is also a property list, one may attach properties
 * with the following identifier:
 * @ref otawa::IDENTIFIER_LABEL -- a short label to display in front of
 * 		the property value,
 * @ref otawa::IDENTIFIER_DESC -- a more precise description of the identifier.
 *
 * Both information may be set using some dedicated macros:
 * @code
 * #include <otawa/prop/info.h>
 *
 * Identifier<int> MY_ID("MY_ID", 111);
 * SET_LABEL(MY_ID, "my identifier");
 * SET_DESC(MY_ID, "this is my identifier !");
 * @endcode
 *
 * @ingroup prop
 */


/**
 * Find an abstract identifier by its name.
 * @param name	Name of the looked identifier.
 * @return	Found identifier or null.
 */
/*AbstractIdentifier *AbstractIdentifier::find(const string& name) {
	return ids.map.get(name, 0);
}*/


/**
 * Build an anonymous identifier.
 */
AbstractIdentifier::AbstractIdentifier() {
}


/**
 * Build a new identifier. Only one identifier may exists in the OTAWA with
 * a given name. If there is a name clash, the framework will immediately be
 * stopped.
 * @param name		Name of the identifier.
 * @param parent	Parent namespace.
 */
AbstractIdentifier::AbstractIdentifier(cstring name): NamedObject(name) {
}


/**
 * Build an identifier with the given name and properties read from
 * the given arguments that must be a list of @ref Property * pointer
 * (1) ended by a null identifier pointer and (2) and will be released
 * by the current identifier.
 * @param name		Name of the identifier ("" for anonymous)
 * @param prop		First property.
 * @param args		Arguments to derive identifier properties.
 */
AbstractIdentifier::AbstractIdentifier(cstring name, Property *prop, VarArg& args)
: NamedObject(name) {
	initProps(prop, args);
}


/**
 * Initialize an identifier with a property list (mainly useful for named
 * object deriving from AbstractIdentifier).
 *
 * @param name	Identifier name (possibly empty).
 * @param props	Configuration properties.
 */
AbstractIdentifier::AbstractIdentifier(cstring name, const PropList& props)
: NamedObject(name) {
	initProps(props);
}


/**
 */
AbstractIdentifier::~AbstractIdentifier(void) {
}


/**
 */
const rtti::Type& AbstractIdentifier::getType(void) const {
	return __type;
}


/**
 */
rtti::Class<AbstractIdentifier> AbstractIdentifier::__type("otawa::AbstractIdentifier");


/**
 * Add the properties found in the arguments (list of
 * @ref Property * ended by null) to the identifier properties.
 * @param prop	First property.
 * @param args	Null-ended properties to scan.
 */
void AbstractIdentifier::initProps(Property *prop, VarArg& args) {
	while(prop) {
		addProp(prop);
		prop = args.next<Property *>();
	}
}


/**
 * Initialize properties coming from the constructor.
 */
void AbstractIdentifier::initProps(const PropList& props) {
	cstring new_name = IDENTIFIER_ID(props);
	ASSERT(new_name == "");
	/*if(new_name)
		nam = new_name;*/
}


/**
 * @fn const elm::String& AbstractIdentifier::name(void) const;
 * Get the string name of the identifier.
 * @return	Identifier name.
 */


/**
 * Print the identifier.
 * @param out	Output stream.
 */
void AbstractIdentifier::print(elm::io::Output& out) const {
	out << "ID(";
	if(name())
		out << name();
	else
		out << (void *)this;
	out << ')';
}


/**
 * Print the value of the given property (accordint the property matches
 * the given identifier). It is an error to call this method with a property
 * matching a different identifier.
 *
 * Use the print() method of a property instead.
 */
void AbstractIdentifier::print(io::Output& out, const Property *prop) const {
	out << "<not printable>";
}


/**
 * Print the value of the given property in a formatted way, that is, possibly
 * to perform re-scanning after. For example, string are quoted and special
 * character escaped.
 * @param out	Output to use.
 * @param prop	Property to display.
 */
void AbstractIdentifier::printFormatted(io::Output& out, const Property *prop) const {
	out << "<not printable>";
}


/**
 * @fn void AbstractIdentifier::print(elm::io::Output& output, const Property *prop) const;
 * Print the value of the given property (accordint the property matches
 * the given identifier). It is an error to call this method with a property
 * matching a different identifier.
 *
 * Use the print() method of a property instead.
 */


/**
 * Get the identifier of data linked with this property. It may return @ref
 * Type::no_type ever meaning that the identifier does not support type system
 * or that it is just a flag without associated data.
 * @return	Type of the associated data.
 */
const Type& AbstractIdentifier::type(void) const {
	return Type::no_type;
}


/**
 * Get value of an identifier from a string and store it in the given
 * property list.
 * @param props	Property list to store result into.
 * @param str	String to get value from.
 */
void AbstractIdentifier::fromString(PropList& props, const string& str) const {
	throw StringConversionException();
}


// Specialisation for types
template <>
#if defined(__unix) || defined(__APPLE__)
const Type& Identifier<bool>::type(void) const { return Type::bool_type; }
#elif defined(__WIN32) || defined(__WIN64)
inline const Type& Identifier<bool>::type(void) const { return Type::bool_type; }
#endif

template <>
#if defined(__unix) || defined(__APPLE__)
const Type& Identifier<char>::type(void) const { return Type::char_type; }
#elif defined(__WIN32) || defined(__WIN64)
inline const Type& Identifier<char>::type(void) const { return Type::char_type; }
#endif

template <>
#if defined(__unix) || defined(__APPLE__)
const Type& Identifier<int>::type(void) const { return Type::int32_type; }
#elif defined(__WIN32) || defined(__WIN64)
inline const Type& Identifier<int>::type(void) const { return Type::int32_type; }
#endif

template <>
#if defined(__unix) || defined(__APPLE__)
const Type& Identifier<long long>::type(void) const { return Type::int64_type; }
#elif defined(__WIN32) || defined(__WIN64)
inline const Type& Identifier<long long>::type(void) const { return Type::int64_type; }
#endif

template <>
#if defined(__unix) || defined(__APPLE__)
const Type& Identifier<char *>::type(void) const { return Type::cstring_type; }
#elif defined(__WIN32) || defined(__WIN64)
inline const Type& Identifier<char *>::type(void) const { return Type::cstring_type; }
#endif


/**
 * Configuration identifier for objects inheriting from @ref AbstractIdentifier
 * to customize the name and make the object reachable by this name.
 *
 * @ingroup prop
 */
Identifier<cstring> IDENTIFIER_ID("otawa::IDENTIFIER_ID", "");


/**
 * Property of this identifier is put on identifier to give a more
 * human-readable name to the identifier.
 *
 * @par Hooks
 * @li @ref AbstractIdentifier
 * @li @ref Identifier
 *
 * @ingroup prop
 */
Identifier<cstring> IDENTIFIER_LABEL("otawa::IDENTIFIER_LABEL", "");


/**
 * Property of this identifier is put on identifier to give a more
 * precise description of the identifier.
 *
 * @par Hooks
 * @li @ref AbstractIdentifier
 * @li @ref Identifier
 *
 * @ingroup prop
 */
Identifier<cstring> IDENTIFIER_DESC("otawa::IDENTIFIER_DESC", "");


/**
 * Test if two properties are equal.
 * @param prop1		First property.
 * @param prop2		Second property.
 * @return			True if they are equal, false else.
 */
bool AbstractIdentifier::equals(const Property *prop1, const Property *prop2) const {
	return prop1 == prop2;
}


/**
 * Build a copy of the given property.
 * @param prop	Property to copy.
 * @return		Copy of the property.
 */
Property *AbstractIdentifier::copy(Property& prop) const {
	return 0;
}


/**
 * @fn Property *AbstractIdentifier::copy(Property *prop);
 * Build a copy of the given property.
 * @param prop	Property to copy.
 * @return		Copy of the property.
 */


/**
 * Serialize the workspace to the current serializer.
 * In the default implementation, do nothing.
 * @param prop			Property containing the value to serialize.
 * @param serializer	Serializer to serialize to.
 */
void AbstractIdentifier::serialize(Property *prop, elm::serial2::Serializer& serializer) {
}


/**
 * Unserialize the workspace to the current unserializer.
 * In the default implementation, do nothing.
 * @param unserializer	Unserializer to unserialize to.
 * @return				Property result of unserialization, null if the property cannot be unserialized.
 *
 */
Property * AbstractIdentifier::unserialize(elm::serial2::Unserializer& unserializer) {
	return 0;
}

namespace p {

/**
 * @class abstract_alias
 * Class Managing the declaration of identifier aliases.
 * @ingroup prop
 */

///
abstract_alias::abstract_alias(cstring name, AbstractIdentifier& id)
: _name(name), _id(id) {
	if(_name != "")
		ids.aliases.record(this);
}

/**
 * @fn cstring abstract_alias::name() const;
 * Get the name of the alias.
 * @return	Alias name.
 */

/**
 * @fn AbstractIdentifier& abstract_alias::id() const;
 * Get the aliased identifier.
 * @return	Aliased identifier.
 */

///
void abstract_alias::initialize() {
	TRACE("initialize alias(" << _name << ", " << id.name() << ")");
	if(ids.map.get(_name)) {
		cerr << "FATAL ERROR: identifier \"" << _name << "\" defined multiple times.";
		throw DuplicateIdentifierException(_ << _name);
	}
	ids.map.add(_name, &_id);
}


/**
 * @class alias
 * Class providing support for aliasing an existing identifier.
 * @param T		Type of identifier values.
 * @ingroup prop
 */

} // p

} // otawa
