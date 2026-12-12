/***************************************************************************
 * xml.h
 *
 * Copyright (C) 2026 the smc maintainers
 ***************************************************************************/
/*
   This program is free software; you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation; either version 3 of the License, or
   (at your option) any later version.

   You should have received a copy of the GNU General Public License
   along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

#ifndef SMC_XML_H
#define SMC_XML_H

#include <cstddef>
#include <map>
#include <ostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace SMC {

/* The game's own XML files (levels, worlds, savegames, preferences,
 * campaigns, editor item lists), read with pugixml.
 *
 * The three classes reproduce the CEGUI 0.7.9 XML classes the game was
 * written against (XMLAttributes, XMLHandler, XMLSerializer): the same
 * method names, the same value conversions and the same output bytes, so
 * files written by older versions read the same and files written now are
 * identical to what CEGUI wrote.
 */

// A malformed file, a missing file, or an attribute that does not convert.
class cXml_Error : public std::runtime_error {
 public:
  using std::runtime_error::runtime_error;
};

// Attribute name to value, ordered by name.
class cXml_Attributes {
 public:
  // Sets an attribute, replacing any value it had
  void add(const std::string& name, const std::string& value);
  // Removes an attribute if it exists
  void remove(const std::string& name);
  bool exists(const std::string& name) const;
  std::size_t getCount(void) const;
  // The name of the attribute at index, in name order; throws cXml_Error
  // past the end
  const std::string& getName(std::size_t index) const;
  // The value of an attribute; throws cXml_Error if it does not exist
  const std::string& getValue(const std::string& name) const;
  // The value of the attribute at index, in name order; throws cXml_Error
  // past the end
  const std::string& getValue(std::size_t index) const;

  // Each returns def when the attribute does not exist. The converters
  // read like an istream (leading whitespace skipped, trailing text
  // ignored) and throw cXml_Error when nothing converts; the bool
  // converter takes only "true", "1", "false" and "0".
  std::string getValueAsString(const std::string& name,
                               const std::string& def = "") const;
  bool getValueAsBool(const std::string& name, bool def = false) const;
  int getValueAsInteger(const std::string& name, int def = 0) const;
  float getValueAsFloat(const std::string& name, float def = 0.0f) const;

 private:
  std::map<std::string, std::string> m_attributes;
};

// Receives a document's elements in document order.
class cXml_Handler {
 public:
  virtual ~cXml_Handler(void) = default;
  virtual void elementStart(const std::string& element,
                            const cXml_Attributes& attributes) {}
  virtual void elementEnd(const std::string& element) {}
};

/* Parses a file and calls the handler for each element.
 * Throws cXml_Error if the file cannot be read or is not well-formed; an
 * exception from the handler passes through.
 */
void Parse_Xml_File(cXml_Handler& handler, const std::string& filename);

// A float as the game's files have always stored it: printf's %g
std::string float_to_xml_string(float value);

// Writes an XML document to a stream, indenting nested tags by 4 spaces.
class cXml_Serializer {
 public:
  // Writes the XML declaration
  explicit cXml_Serializer(std::ostream& out);
  // Ends the document with a newline
  ~cXml_Serializer(void);
  cXml_Serializer(const cXml_Serializer&) = delete;
  cXml_Serializer& operator=(const cXml_Serializer&) = delete;

  cXml_Serializer& openTag(const std::string& name);
  // Writes an attribute of the tag just opened; a newline in the value is
  // written as the two characters \n
  cXml_Serializer& attribute(const std::string& name, const std::string& value);
  cXml_Serializer& closeTag(void);

 private:
  void Indent_Line(void);

  std::ostream& m_stream;
  std::vector<std::string> m_tag_stack;
  bool m_error = false;
  bool m_need_close = false;
};

}  // namespace SMC

#endif
