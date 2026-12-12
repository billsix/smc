/***********************************************************************
    created:    Mon Jul 27 2009
    author:     Paul D Turner <paul@cegui.org.uk>
*************************************************************************/
/***************************************************************************
 *   Copyright (C) 2004 - 2009 Paul D Turner & The CEGUI Development Team
 *
 *   Permission is hereby granted, free of charge, to any person obtaining
 *   a copy of this software and associated documentation files (the
 *   "Software"), to deal in the Software without restriction, including
 *   without limitation the rights to use, copy, modify, merge, publish,
 *   distribute, sublicense, and/or sell copies of the Software, and to
 *   permit persons to whom the Software is furnished to do so, subject to
 *   the following conditions:
 *
 *   The above copyright notice and this permission notice shall be
 *   included in all copies or substantial portions of the Software.
 *
 *   THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
 *   EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
 *   MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.
 *   IN NO EVENT SHALL THE AUTHORS BE LIABLE FOR ANY CLAIM, DAMAGES OR
 *   OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE,
 *   ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR
 *   OTHER DEALINGS IN THE SOFTWARE.
 ***************************************************************************/
#ifndef _CEGUIPCRERegexMatcher_h_
#define _CEGUIPCRERegexMatcher_h_

#include "CEGUI/RegexMatcher.h"
#include "CEGUI/String.h"
#include <regex>

// Start of CEGUI namespace section
namespace CEGUI
{
/*!
/brief
    Implementation of RegexMatcher using the C++ standard library's std::regex
    (ECMAScript syntax), kept under the PCRE name so the rest of CEGUI is
    unchanged. A string either matches the whole pattern (MS_VALID) or does not
    (MS_INVALID); std::regex has no partial matching, so MS_PARTIAL is never
    returned.
*/
class PCRERegexMatcher : public RegexMatcher
{
public:
    //! Constructor.
    PCRERegexMatcher();
    //! Destructor.
    ~PCRERegexMatcher();

    // implement required interface
    void setRegexString(const String& regex);
    const String& getRegexString() const;
    MatchState getMatchStateOfString(const String& str) const;

private:
    //! free the compiled PCRE regex, if any.
    void release();

    //! Copy of the regex string assigned.
    String d_string;
    //! The compiled regex.
    std::regex d_regex;
    //! Whether d_regex holds a successfully compiled d_string.
    bool d_haveRegex;
};

} // End of  CEGUI namespace section

#endif  // end of guard _CEGUIPCRERegexMatcher_h_
