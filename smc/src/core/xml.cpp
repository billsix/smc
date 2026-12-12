/***************************************************************************
 * xml.cpp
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

#include "../core/xml.h"

#include <array>
#include <cstdio>
#include <sstream>

#include "pugixml.hpp"

namespace SMC {

void cXml_Attributes::add(const std::string& name, const std::string& value) {
  m_attributes[name] = value;
}

void cXml_Attributes::remove(const std::string& name) {
  m_attributes.erase(name);
}

bool cXml_Attributes::exists(const std::string& name) const {
  return m_attributes.contains(name);
}

std::size_t cXml_Attributes::getCount(void) const {
  return m_attributes.size();
}

const std::string& cXml_Attributes::getName(std::size_t index) const {
  if (index >= m_attributes.size()) {
    throw cXml_Error("cXml_Attributes::getName - index out of range");
  }
  return std::next(m_attributes.begin(), static_cast<std::ptrdiff_t>(index))
      ->first;
}

const std::string& cXml_Attributes::getValue(const std::string& name) const {
  const auto found = m_attributes.find(name);
  if (found == m_attributes.end()) {
    throw cXml_Error("cXml_Attributes::getValue - no attribute named '" + name +
                     "'");
  }
  return found->second;
}

const std::string& cXml_Attributes::getValue(std::size_t index) const {
  if (index >= m_attributes.size()) {
    throw cXml_Error("cXml_Attributes::getValue - index out of range");
  }
  return std::next(m_attributes.begin(), static_cast<std::ptrdiff_t>(index))
      ->second;
}

std::string cXml_Attributes::getValueAsString(const std::string& name,
                                              const std::string& def) const {
  return exists(name) ? getValue(name) : def;
}

bool cXml_Attributes::getValueAsBool(const std::string& name, bool def) const {
  if (!exists(name)) {
    return def;
  }
  const std::string& value = getValue(name);
  if (value == "false" || value == "0") {
    return false;
  }
  if (value == "true" || value == "1") {
    return true;
  }
  throw cXml_Error("cXml_Attributes::getValueAsBool - attribute '" + name +
                   "' with value '" + value + "' is not a bool");
}

namespace {

// Reads a number the way CEGUI 0.7.9 did: an istringstream extraction,
// which skips leading whitespace and ignores whatever follows the number.
template <class Number>
Number Convert(const cXml_Attributes& attributes,
               const std::string& name,
               const char* type_name) {
  Number value{};
  std::istringstream stream(attributes.getValue(name));
  stream >> value;
  if (stream.fail()) {
    throw cXml_Error("cXml_Attributes - attribute '" + name + "' with value '" +
                     attributes.getValue(name) + "' is not " + type_name);
  }
  return value;
}

}  // namespace

int cXml_Attributes::getValueAsInteger(const std::string& name, int def) const {
  return exists(name) ? Convert<int>(*this, name, "an integer") : def;
}

float cXml_Attributes::getValueAsFloat(const std::string& name,
                                       float def) const {
  return exists(name) ? Convert<float>(*this, name, "a float") : def;
}

namespace {

void Walk(cXml_Handler& handler, const pugi::xml_node& element) {
  cXml_Attributes attributes;
  for (const pugi::xml_attribute& attribute : element.attributes()) {
    attributes.add(attribute.name(), attribute.value());
  }
  const std::string name = element.name();
  handler.elementStart(name, attributes);
  for (const pugi::xml_node& child : element.children()) {
    if (child.type() == pugi::node_element) {
      Walk(handler, child);
    }
  }
  handler.elementEnd(name);
}

}  // namespace

void Parse_Xml_File(cXml_Handler& handler, const std::string& filename) {
  pugi::xml_document document;
#ifdef _WIN32
  // the narrow overload would read the UTF-8 name in the ANSI code page
  const pugi::xml_parse_result result =
      document.load_file(pugi::as_wide(filename).c_str());
#else
  const pugi::xml_parse_result result = document.load_file(filename.c_str());
#endif
  if (!result) {
    throw cXml_Error("Parse_Xml_File - " + filename + ": " +
                     result.description() + " at offset " +
                     std::to_string(result.offset));
  }
  for (const pugi::xml_node& element : document.children()) {
    if (element.type() == pugi::node_element) {
      Walk(handler, element);
    }
  }
}

std::string float_to_xml_string(float value) {
  std::array<char, 64> buffer{};
  std::snprintf(buffer.data(), buffer.size(), "%g", static_cast<double>(value));
  return buffer.data();
}

namespace {

std::string Escape_Attribute(const std::string& value) {
  std::string escaped;
  escaped.reserve(value.size() * 2);
  for (const char character : value) {
    switch (character) {
      case '<':
        escaped += "&lt;";
        break;
      case '>':
        escaped += "&gt;";
        break;
      case '&':
        escaped += "&amp;";
        break;
      case '\'':
        escaped += "&apos;";
        break;
      case '"':
        escaped += "&quot;";
        break;
      case '\n':
        escaped += "\\n";
        break;
      default:
        escaped += character;
    }
  }
  return escaped;
}

}  // namespace

cXml_Serializer::cXml_Serializer(std::ostream& out) : m_stream(out) {
  m_stream << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>" << std::endl;
  m_error = !m_stream;
}

cXml_Serializer::~cXml_Serializer(void) {
  if (!m_error || !m_tag_stack.empty()) {
    m_stream << std::endl;
  }
}

cXml_Serializer& cXml_Serializer::openTag(const std::string& name) {
  if (!m_error) {
    if (m_need_close) {
      m_stream << '>';
    }
    m_stream << std::endl;
    Indent_Line();
    m_stream << '<' << name << ' ';
    m_tag_stack.push_back(name);
    m_need_close = true;
    m_error = !m_stream;
  }
  return *this;
}

cXml_Serializer& cXml_Serializer::attribute(const std::string& name,
                                            const std::string& value) {
  if (!m_need_close) {
    m_error = true;
  }
  if (!m_error) {
    m_stream << name << "=\"" << Escape_Attribute(value) << "\" ";
    m_error = !m_stream;
  }
  return *this;
}

cXml_Serializer& cXml_Serializer::closeTag(void) {
  if (!m_error) {
    const std::string name = m_tag_stack.back();
    m_tag_stack.pop_back();
    if (m_need_close) {
      m_stream << "/>";
    } else {
      m_stream << std::endl;
      Indent_Line();
      m_stream << "</" << name << '>';
    }
    m_need_close = false;
    m_error = !m_stream;
  }
  return *this;
}

void cXml_Serializer::Indent_Line(void) {
  m_stream << std::string(m_tag_stack.size() * 4, ' ');
}

}  // namespace SMC
