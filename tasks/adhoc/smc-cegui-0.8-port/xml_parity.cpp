// Parity check: CEGUI 0.7.9's XML classes against the game's core/xml layer.
//
//   bash tasks/adhoc/smc-cegui-0.8-port/run_xml_parity.sh   (in the smc container)
//
// For every file named on the command line:
//   1. parse it with CEGUI's parser (expat) and with Parse_Xml_File, recording
//      each element start (name and attributes in name order) and end, and
//      require the two event lists to be equal;
//   2. for every attribute, require getValueAsInteger/Float/Bool to give the
//      same result in both (a float compared bit for bit; "throws" counts as a
//      result), and float_to_xml_string to match PropertyHelper::floatToString
//      for every value that converts;
//   3. replay the events into CEGUI::XMLSerializer and cXml_Serializer and
//      require the output bytes to be equal;
//   4. parse that output again with Parse_Xml_File and require the events to
//      equal the originals (the save/load round trip), except where a value
//      holds a newline, which both serializers write as the two characters \n.
// Prints one line per failure and a summary; exits 1 on any failure.

#include <algorithm>
#include <bit>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "CEGUI.h"
#include "CEGUIXMLAttributes.h"
#include "CEGUIXMLHandler.h"
#include "CEGUIXMLParser.h"
#include "CEGUIXMLSerializer.h"
#include "RendererModules/Null/CEGUINullRenderer.h"
#include "core/xml.h"

namespace {

struct Event {
  bool start;
  std::string name;
  std::vector<std::pair<std::string, std::string>> attributes;
  bool operator==(const Event&) const = default;
};

class Cegui_Recorder : public CEGUI::XMLHandler {
 public:
  std::vector<Event> events;
  void elementStart(const CEGUI::String& element,
                    const CEGUI::XMLAttributes& attributes) override {
    Event event{true, element.c_str(), {}};
    for (size_t i = 0; i < attributes.getCount(); ++i) {
      event.attributes.emplace_back(attributes.getName(i).c_str(),
                                    attributes.getValue(i).c_str());
    }
    events.push_back(event);
  }
  void elementEnd(const CEGUI::String& element) override {
    events.push_back({false, element.c_str(), {}});
  }
};

class Smc_Recorder : public SMC::cXml_Handler {
 public:
  std::vector<Event> events;
  void elementStart(const std::string& element,
                    const SMC::cXml_Attributes& attributes) override {
    Event event{true, element, {}};
    for (size_t i = 0; i < attributes.getCount(); ++i) {
      event.attributes.emplace_back(attributes.getName(i),
                                    attributes.getValue(i));
    }
    events.push_back(event);
  }
  void elementEnd(const std::string& element) override {
    events.push_back({false, element, {}});
  }
};

template <class Function>
std::string Result(Function function) {
  try {
    return function();
  } catch (...) {
    return "throws";
  }
}

int failures = 0;

void Fail(const std::string& file, const std::string& what) {
  ++failures;
  std::printf("FAIL %s: %s\n", file.c_str(), what.c_str());
}

void Check_Conversions(const std::string& file, const Event& event) {
  CEGUI::XMLAttributes cegui;
  SMC::cXml_Attributes smc;
  for (const auto& [name, value] : event.attributes) {
    cegui.add(name, value);
    smc.add(name, value);
  }
  for (const auto& [name, value] : event.attributes) {
    const CEGUI::String cegui_name = name;
    const std::pair<std::string, std::string> results[] = {
        {Result([&] {
           return std::to_string(cegui.getValueAsInteger(cegui_name));
         }),
         Result([&] { return std::to_string(smc.getValueAsInteger(name)); })},
        {Result([&] {
           return std::to_string(
               std::bit_cast<unsigned>(cegui.getValueAsFloat(cegui_name)));
         }),
         Result([&] {
           return std::to_string(
               std::bit_cast<unsigned>(smc.getValueAsFloat(name)));
         })},
        {Result([&] {
           return std::string(cegui.getValueAsBool(cegui_name) ? "1" : "0");
         }),
         Result([&] {
           return std::string(smc.getValueAsBool(name) ? "1" : "0");
         })},
        {Result([&] {
           return std::string(CEGUI::PropertyHelper::floatToString(
                                  cegui.getValueAsFloat(cegui_name))
                                  .c_str());
         }),
         Result([&] {
           return SMC::float_to_xml_string(smc.getValueAsFloat(name));
         })},
    };
    const char* kinds[] = {"integer", "float", "bool", "float text"};
    for (int i = 0; i < 4; ++i) {
      if (results[i].first != results[i].second) {
        Fail(file, std::string(kinds[i]) + " of " + name + "=\"" + value +
                       "\": cegui " + results[i].first + ", smc " +
                       results[i].second);
      }
    }
  }
}

// A CEGUI::String decoded from UTF-8. CEGUI's std::string constructor would
// take each byte as a Latin-1 code point, which is how the old game's
// Write_Property double-encoded non-ASCII text; the check here is that the
// serializers agree on correctly decoded text.
CEGUI::String Utf8(const std::string& text) {
  return CEGUI::String(reinterpret_cast<const CEGUI::utf8*>(text.c_str()));
}

std::string Serialize_Cegui(const std::vector<Event>& events) {
  std::ostringstream out;
  {
    CEGUI::XMLSerializer stream(out);
    for (const Event& event : events) {
      if (!event.start) {
        stream.closeTag();
        continue;
      }
      stream.openTag(Utf8(event.name));
      for (const auto& [name, value] : event.attributes) {
        stream.attribute(Utf8(name), Utf8(value));
      }
    }
  }
  return out.str();
}

std::string Serialize_Smc(const std::vector<Event>& events) {
  std::ostringstream out;
  {
    SMC::cXml_Serializer stream(out);
    for (const Event& event : events) {
      if (!event.start) {
        stream.closeTag();
        continue;
      }
      stream.openTag(event.name);
      for (const auto& [name, value] : event.attributes) {
        stream.attribute(name, value);
      }
    }
  }
  return out.str();
}

}  // namespace

int main(int argc, char** argv) {
  CEGUI::System::create(CEGUI::NullRenderer::create(), nullptr, nullptr,
                        nullptr, nullptr, "", "/dev/null");
  int files = 0;
  size_t elements = 0;
  size_t attributes = 0;
  size_t newline_files = 0;
  size_t non_ascii_values = 0;
  for (int i = 1; i < argc; ++i) {
    const std::string file = argv[i];
    ++files;
    Cegui_Recorder cegui;
    Smc_Recorder smc;
    const std::string cegui_error = Result([&] {
      CEGUI::System::getSingleton().getXMLParser()->parseXMLFile(
          cegui, file, "", "");
      return std::string();
    });
    const std::string smc_error = Result([&] {
      SMC::Parse_Xml_File(smc, file);
      return std::string();
    });
    if (cegui_error != smc_error) {
      Fail(file, "parse: cegui '" + cegui_error + "', smc '" + smc_error + "'");
      continue;
    }
    if (cegui.events != smc.events) {
      Fail(file, "element events differ");
      continue;
    }
    bool has_newline = false;
    for (const Event& event : smc.events) {
      elements += event.start ? 1 : 0;
      attributes += event.attributes.size();
      for (const auto& attribute : event.attributes) {
        has_newline |= attribute.second.find('\n') != std::string::npos;
        non_ascii_values += std::ranges::any_of(attribute.second, [](char c) { return static_cast<unsigned char>(c) >= 0x80; }) ? 1 : 0;
      }
      Check_Conversions(file, event);
    }
    newline_files += has_newline ? 1 : 0;
    const std::string written = Serialize_Smc(smc.events);
    if (const std::string expected = Serialize_Cegui(cegui.events);
        expected != written) {
      Fail(file, "serializer output differs (both written to /tmp/xml_parity_{cegui,smc}.xml)");
      std::ofstream("/tmp/xml_parity_cegui.xml") << expected;
      std::ofstream("/tmp/xml_parity_smc.xml") << written;
      continue;
    }
    const std::string copy = "/tmp/xml_parity_copy.xml";
    std::ofstream(copy) << written;
    Smc_Recorder again;
    SMC::Parse_Xml_File(again, copy);
    if (!has_newline && again.events != smc.events) {
      Fail(file, "round trip changed the element events");
    }
  }
  std::printf(
      "%d files, %zu elements, %zu attributes, %zu with a newline in a "
      "value, %zu non-ASCII values; %d failures\n",
      files, elements, attributes, newline_files, non_ascii_values, failures);
  CEGUI::System::destroy();
  return failures == 0 ? 0 : 1;
}
