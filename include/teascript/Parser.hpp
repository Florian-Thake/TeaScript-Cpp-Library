/* === Part of TeaScript C++ Library ===
 * SPDX-FileCopyrightText:  Copyright (C) 2024 Florian Thake <contact |at| tea-age.solutions>.
 * SPDX-License-Identifier: MPL-2.0
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/
 */
#pragma once

#include "platformdefs.h"
#include "Content.hpp"
#include "ParsingState.hpp"
#include "ASTNode.hpp"
#include "ASTNodeTSVM.hpp"
#include "UtilContent.hpp"
#include "Exception.hpp"
#include "version.h"
#include <unordered_set>
#include <cctype> // isdigit
#include <charconv>


namespace teascript {

/// The Parser for TeaScript code.
class Parser
{
    std::shared_ptr<ParsingState> mState;

    static constexpr char LF  = '\n';
    static constexpr char NUL = '\0';

    static inline bool is_whitespace( unsigned char const c ) noexcept
    {
        // if all values in a switch are in (0..63) then it can be tested with one CPU instruction!
        // -> x64 asm: 'bt 4294976000, c' will test if bit 32 (space), 13 (\r) or 9 (\t) is set.
        switch( c ) {
        case ' ':
        case '\t':
        case '\r': // we handle \r as whitespace. only \n is line feed..
            return true;
        default:
            return false;
        }
    }

    static inline bool is_keyword( std::string_view const &s ) noexcept
    {
        struct KeywordLookup
        {
            std::unordered_set<std::string_view> table;

            KeywordLookup()
            {
                table.insert( "def" );
                table.insert( "undef" );
                table.insert( "const" );
                table.insert( "mutable" );  // (reserved)
                table.insert( "is_defined" );
                table.insert( "debug" ); //?
                //table.insert( "is" ); // binop, will be eaten before.
                table.insert( "as" ); // binop
                table.insert( "in" ); // binop
                table.insert( "if" );
                table.insert( "else" );
                table.insert( "stop" );
                table.insert( "with" ); // cannot occur solo so far...
                table.insert( "loop" );
                table.insert( "repeat" );
                table.insert( "return" );
                table.insert( "forall" );
                table.insert( "func" );
                table.insert( "typeof" );
                table.insert( "typename" );
                table.insert( "suspend" );
                table.insert( "yield" );
                table.insert( "catch" );
                table.insert( "try" );
                table.insert( "breakpoint" );
            }
        };

        static const auto kw_lookup = KeywordLookup();

        return kw_lookup.table.contains( s );
    }

    static bool CheckWord( std::string_view const sv, Content &rHere ) noexcept
    {
        if( rHere.Remaining() < sv.size() - 1 ) {
            return false;
        }
        if( 0 != std::memcmp( sv.data(), &(rHere.get()), sv.size() ) ) {
            return false;
        }
        // word boundary ?
        unsigned char const  c = static_cast<unsigned char>( rHere[sv.size()] );
        return !std::isalnum( c ) && c != '_';
    }

    static bool CheckWordAndMove( std::string_view const sv, Content &rHere ) noexcept
    {
        if( CheckWord( sv, rHere ) ) {
            rHere.MoveInLine_Unchecked( static_cast<int>(sv.size()) );
            return true;
        }
        return false;
    }

    // a simple string does not handle escapes and other special things. It is taken like it is. Inner " as well as tabs or line breaks are not possible.
    static bool SimpleString( std::string_view &rOut, Content &rHere ) noexcept
    {
        if( rHere[0] != '"' ) {
            return false;
        }
        Content cur = rHere + 1;
        for( std::size_t i = 0; i < cur.Remaining(); ++i ) {
            if( not std::isprint( static_cast<unsigned char>(cur[i]) ) ) {
                return false;
            }
            if( cur[i] == '"' ) {
                rHere.MoveInLine_Unchecked( static_cast<int>(i + 2) /* the 2 " */ );
                rOut = std::string_view( &cur.get(), i );
                return true;
            }
        }
        return false;
    }

    inline SourceLocation MakeSrcLoc( Content const &rHere ) const
    {
        return util::make_srcloc( mState->GetFilePtr(), rHere, mState->is_debug );
    }

    inline SourceLocation MakeSrcLoc( Content const &rStart, Content const &rEnd ) const
    {
        return util::make_srcloc( mState->GetFilePtr(), rStart, rEnd, mState->is_debug );
    }

    // checks for a valid parsing end or throws otherwise.
    void CheckPartialEnd() const
    {
        if( mState->is_in_comment ) {
            throw exception::parsing_error( mState->saved_loc, "multi line comment not closed! ( '*/' )" );
        }
        if( mState->is_in_rawstring > 0 ) {
            throw exception::parsing_error( mState->saved_loc, "raw string not closed! ( '\"\"\"' )" );
        }
        auto incomplete = mState->GetFirstIncompleteASTNode();
        if( incomplete ) {
            //FIXME: Better use exception from ASTNode. But that is an eval_error and can only obtained via call to Eval() actually!
            throw exception::parsing_error( incomplete->GetSourceLocation(), "Parsing error: " + incomplete->GetInfoStr() + " is not complete!" );
        }
    }

public:
    /// Default construct the Parser with a default parsing state.
    Parser() : mState( std::make_shared<ParsingState>() ) {}
    Parser( std::shared_ptr<ParsingState> &rState ) : mState( rState ) {};

    /// clears the parsing state.
    void ClearState()
    {
        mState->Clear();
    }

    /// Enables normal parsing mode (parsing complete TeaScript syntax). default: enabled.
    void SetEnabled() noexcept
    {
        mState->disabled = false;
    }

    /// Disables normal parsing mode.
    /// Then only hash lines are parsed until parsing mode will be enabled again. All other lines are skipped.
    void SetDisabled() noexcept
    {
        mState->disabled = true;
    }

    /// enables or disables debug mode (default: off).
    /// \note enabled debug mode will preserve the source code for the ASTNodes. Thus, the parsing will take slightly longer and the ASTNodes use more memory.
    void SetDebug( bool const enabled ) noexcept
    {
        mState->is_debug = enabled;
    }

    /// Sets a TeaScript language dialect object for this parser.
    /// \note this should be done before parsing. Also, there might be other objects (e.g. the Context) which must use the same dialect.
    /// \warning: A non default dialect will create an inofficial and unsupported dialect of the language. Read also in Dialect.hpp.
    /// \warning EXPERIMENTAL: This is an experimental interface which may change often or be removed entirely!
    void OverwriteDialect( Dialect const dialect ) noexcept
    {
        mState->dialect = dialect;
    }

    /// Parses one complete code block / script file in once. It must be at least one complete toplevel block/statement/entity.
    /// This function does not suppport partial parsing. The content is not allowed to end in the middle of one statement/expression/block. 
    /// For line-by-line parsing \see ParsePartial()
    /// \returns the moved out ASTNodes (if any) inside an ASTNodeFile instance. The shared pointer is always valid. 
    ASTNodePtr Parse( Content const &rContent, std::string const &rFile = "_EVAL_" )
    {
        ClearState();

        ParsePartial( rContent, rFile );
        return ParsePartialEnd();
    }

    /// Line-By-Line parsing. The given content must consists of 1 to N complete lines including line ending (or be completely empty). 
    /// Parsing of incomplete lines is not supported. Line offsets are maintained by this function.
    /// \note If the last character of content is NUL it is not interpreted as script end, but as valid new line.
    void ParsePartial( Content const &rContent, std::string const &rFile = "_EVAL_PARTIAL_" )
    {
        Content content = rContent;

        if( mState->CheckAndChangeFile( rFile ) ) { // new file!
            // remove possible UTF-8 BOM ( \xEF \xBB \xBF ) (for new files only!)
            Content tmp( rContent );
            if( tmp.Remaining() >= 2 /*cur char + 2 remainig = 3 chars */ && *tmp++ == '\xEF' && *tmp++ == '\xBB' && *tmp++ == '\xBF' ) {
                content = tmp.SubContent();
                mState->utf8_bom_removed = true;
            }
        }

        // apply possible line offset of previous partial parse
        if( mState->saved_loc.IsSet() ) {
            content.SetLineOffset( mState->saved_loc.GetEndLine() );
        }

        if( !ParseStatements( content ) ) {
            if( content.HasMore() && content != NUL ) {
                //util::debug_print( content );
                //util::debug_print_currentline( content );
                util::throw_parsing_error( content, mState->GetFilePtr(), "Unknown content at current position! Don't know how to parse!" );
            } else if( content != LF && content != NUL ) {
                util::throw_parsing_error( content, mState->GetFilePtr(), "All parsable content must either end with \\n (line feed) or \\0 (nul)!" );
            }
        }

        // update and memorize current position for possible next partial parse.
        // NOTE: content might be in the next (empty) line already. With that we accumulate an off-by-one error with each call if content ends with \n\0 .
        auto  const  correct_offset = (content == NUL && content[-1] == LF) ? 1LL : 0LL;
        auto  const  line = content.CurrentLine() - correct_offset;
        // NOTE: In case of correct_offset CurrentColumn() always points to 1 instead of the last col of previous line!
        if( mState->saved_loc.IsSet() ) { // NOTE: Start line / column is also updated by still open multi-line comments in Comment()
            if( line == mState->saved_loc.GetStartLine() ) { // Be aware of GetStartColumn() > CurrentColumn() !!!
                mState->saved_loc.SetEnd( line, std::max( content.CurrentColumn(), mState->saved_loc.GetEndColumn() ) );
            } else {
                mState->saved_loc.SetEnd( line, content.CurrentColumn() );
            }
        } else {
            mState->saved_loc = SourceLocation( line, content.CurrentColumn() );
        }
    }

    /// Checks for leftovers after several ParsePartial() calls, e.g. unfinished multi-line comments or incomplete ASTNode...
    /// This function should be called after the complete content was passed to 1 to N ParsePartial() calls. \throws if there are leftovers.
    /// \returns the moved out ASTNodes (if any) inside an ASTNodeFile instance. The shared pointer is always valid. 
    ASTNodePtr ParsePartialEnd()
    {
        CheckPartialEnd();
        return std::make_shared<ASTNode_File>( mState->GetFileName(), mState->MoveOutASTCollection() );
    }

    /// Interface for partial evaluation. Get available complete top level ASTNodes for partial evaluation.
    /// This function can be called after 1 .. N calls to ParsePartial().
    /// \param want specifies the amount of wanted ASTNodes, 0 means all available.
    /// \throws exeception::out_of_range if want is greater than the available top level ast nodes.
    /// IMPORTANT: You must use GetFinalPartialParsedASTNodes() instead of ParsePartialEnd() after the last ParsePartial()/GetPartialParsedASTNodes() call.
    ASTNode_FilePart_Ptr GetPartialParsedASTNodes( size_t const want = 0 )
    {
        return std::make_shared<ASTNode_FilePart>( mState->GetFileName(), mState->GetPartialASTNodes(want) );
    }

    /// Interface for partial evaluation. Gets the final part of the partial parsed ASTNodes (if any).
    /// This function must be used in combination with ParsePartial() and GetPartialParsedASTNodes().
    /// Call this function after all content was passed to 1 .. N ParsePartial calls.
    /// IMPORTANT: This function must be used instead of ParsePartialEnd() when GetPartialParsedASTNodes() was used.
    /// \throws if there are left overs like not closed multi-line comments or inclomplete ast nodes.
    ASTNode_FilePart_Ptr GetFinalPartialParsedASTNodes()
    {
        CheckPartialEnd();
        return std::make_shared<ASTNode_FilePart>( mState->GetFileName(), mState->MoveOutASTCollection() );
    }

    // INTERNAL low level access to the last available top level ASTNode. ASTNodePtr might be a nullptr! (internal use only, might be reomved without further notice!)
    ASTNodePtr GetLastToplevelASTNode() const
    {
        return mState->GetLastToplevelASTNode();
    }

    static inline void SkipToNextLine( Content &rHere ) noexcept
    {
        // advance to line feed
        rHere.MoveToLineFeed();
        ++rHere; // skip it.
    }

    static inline void SkipWhitespace( Content &rHere ) noexcept
    {
        while( is_whitespace( static_cast<unsigned char>(*rHere) ) && rHere.HasMore() ) rHere.IncInLine_Unchecked();
    }

    /// tries to scan a version number in the form major[.minor[.patch]] from the current position. \throws if nothing found or illformed.
    /// \return the combined version number for easy compare.
    unsigned int ScanVersionNumber( Content &rHere )
    {
        unsigned int major = 0, minor = 0, patch = 0, reserved = 0;
#if defined(_MSC_VER)
        auto const scanned = sscanf_s( &(*rHere), "%u.%u.%u.%u", &major, &minor, &patch, &reserved );
#else
        auto const scanned = sscanf( &(*rHere), "%u.%u.%u.%u", &major, &minor, &patch, &reserved );
#endif
        if( scanned < 1 || scanned > 3 ) {
            util::throw_parsing_error( rHere, mState->GetFilePtr(), "Parser option: Invalid version specification! Must be \"major[.minor[.patch]]\"" );
        }
        return TEASCRIPT_BUILD_VERSION_NUMBER( major, minor, patch );
    }


    bool HashLine( Content &rHere )
    {
        if( rHere.CurrentColumn() == 1 && *rHere == '#' ) {

            // ## is an option/command for the Parser or Engine.
            if( rHere.Remaining() > 1 && rHere[1] == '#' ) {
                rHere.MoveInLine_Unchecked( 2 ); // skip ##

                // minimum_version is directly checked here.
                if( CheckWordAndMove( "minimum_version", rHere ) ) {
                    SkipWhitespace( rHere );
                    unsigned int const combined = ScanVersionNumber( rHere );
                    if( teascript::version::combined_number() < combined ) {
                        std::string const min_version = std::to_string( TEASCRIPT_VERSION_EXTRACT_MAJOR(combined) ) 
                                                      + "." + std::to_string( TEASCRIPT_VERSION_EXTRACT_MINOR(combined) ) 
                                                      + "." + std::to_string( TEASCRIPT_VERSION_EXTRACT_PATCH(combined) );
                        util::throw_parsing_error( rHere, mState->GetFilePtr(), "Minimum version requirement not met: Need at least version " + min_version );
                    }
                } else if( CheckWordAndMove( "disable", rHere ) ) {
                    SetDisabled();
                } else if( CheckWordAndMove( "enable", rHere ) ) {
                    SetEnabled();
                } else if( CheckWord( "enable_if", rHere ) || CheckWord( "disable_if", rHere ) ) {
                    bool const  enable_if = CheckWordAndMove( "enable_if", rHere );
                    if( not enable_if ) {
                        rHere.MoveInLine_Unchecked( static_cast<int>(strlen( "disable_if" )) );
                    }

                    SkipWhitespace( rHere );
                    // version compare. In the form of 'version OP major[.minor[.patch]]'.
                    // We interpret it as a boolean expression.
                    if( CheckWordAndMove( "version", rHere ) ) {
                        // we make sub parser for build the expression
                        Parser p;
                        p.SetDebug( mState->is_debug );
                        // put our version hardcoded
                        p.mState->AddASTNode( std::make_shared<ASTNode_Constant>( TEASCRIPT_VERSION ) );
                        SkipWhitespace( rHere );
                        // now we need an operator
                        auto res = p.Symbol( rHere );
                        if( res == eSymFound::BinaryOperator ) {
                            SkipWhitespace( rHere );
                            // extract given version number.
                            auto const  v = ScanVersionNumber( rHere );
                            p.mState->AddASTNode( std::make_shared<ASTNode_Constant>( static_cast<long long>( v ) ) );
                            auto node = p.mState->GetLastToplevelASTNode();
                            if( node.get() != nullptr ) {
                                Context dummy;
                                bool const cond = node->Eval( dummy ).GetAsBool();
                                if( (cond && enable_if) || (not cond && not enable_if) ) {
                                    SetEnabled();
                                } else {
                                    SetDisabled();
                                }
                            }
                        }
                    }
                } else if( CheckWordAndMove( "tsvm_mode", rHere ) ) {
                    // just toggle
                    mState->tsvm_mode = not mState->tsvm_mode;
                } else if( CheckWordAndMove( "tsvm", rHere ) && mState->tsvm_mode ) {

                    // add the tsvm ast node
                    mState->AddASTNode( std::make_shared<ASTNode_TSVM>() );
                    // then parse for its childs (id + Constant)
                    SkipWhitespace( rHere );
                    if( ID( rHere ) != IDResultID ) {
                        util::throw_parsing_error( rHere, mState->GetFilePtr(), "expecting an identifier for the TSVM instruction." );
                    }
                    SkipWhitespace( rHere );
                    // special case: unfinished RawString literal
                    bool ok = RawString( rHere );
                    if( ok && mState->is_in_rawstring > 0 ) {
                        return true;
                    }
                    
                    ok = ok || Num( rHere ) || String( rHere, false );

                    if( not ok ) {
                        auto const id_res = ID( rHere ); // for Bool!
                        if( id_res == IDResultBinaryOperator || id_res == IDResultUnaryOperator ) { // the ASTNode_TSM should throw already...
                            util::throw_parsing_error( rHere, mState->GetFilePtr(), "expecting an constant value for the TSVM payload." );
                        } else if( id_res == IDNotFound ) {
                            mState->AddASTNode( std::make_shared<ASTNode_Constant>(ValueObject()) );
                        }
                    }

                } // if CheckWordAndMove
            }

            SkipToNextLine( rHere );
            return true;
        }
        return false;
    }


    bool Comment( Content &rHere )
    {
        if( mState->is_in_comment ) {
            // search for the end of the multi line comment.
            while( rHere.HasMore() ) {
                if( rHere == '*' && rHere[1] == '/' ) {
                    ++rHere; // skip '*'
                    ++rHere; // skip '/'
                    mState->is_in_comment = false;
                    return true;
                }
                ++rHere;
            }
            return true;
        } else {
             // single line comment (counts until end of line)
            if( rHere.Remaining() > 0 && rHere == '/' && rHere[1] == '/' ) {
                rHere.MoveToLineFeed(); // don't skip it here, otherwise NewLine() won't be executed and that can lead to unexpected syntax misbehaviors!
                return true;
            }

            /* multi line comment (counts until end marker found) */
            if( rHere.Remaining() > 0 && rHere == '/' && rHere[1] == '*' ) {
                Content const  saved( rHere );
                ++rHere; // skip '/'
                ++rHere; // skip '*'
                while( rHere.HasMore() ) {
                    if( rHere == '*' && rHere[1] == '/' ) {
                        ++rHere; // skip '*'
                        ++rHere; // skip '/'
                        return true;
                    }
                    ++rHere;
                }

                // end not found
                mState->saved_loc = MakeSrcLoc( saved );
                mState->is_in_comment = true;
                return true;
            }

            return false;
        }
    }

    /// Parses a (possible) multi-line raw string (no escaping). 
    /// There must be at least 3 quote signs (or more) to start a raw string. The amount of starting " must match the amount of end ".
    /// If direct after the start is a new line, the new line is not included to the string.
    bool RawString( Content &rHere )
    {
        bool start = false;
        if( 0 == mState->is_in_rawstring ) {
            if( rHere.Remaining() > 1 ) {
                if( rHere[0] == '"' && rHere[1] == '"' && rHere[2] == '"' ) {
                    start = true;
                }
            }
            if( not start ) { // early bail out.
                return false;
            }
        }
        Content const saved( rHere );
        if( start ) {
            rHere.MoveInLine_Unchecked( 3 );
            mState->is_in_rawstring = 3;
            // count possible additional quotes.
            while( rHere.HasMore() && rHere == '"' ) {
                ++mState->is_in_rawstring;
                ++rHere;
            }
            // check for immediate new line (NOTE: Here we must take care of '\r' as well!!!)
            if( rHere.HasMore() && (rHere == LF || (rHere == '\r' && rHere[1] == LF)) ) {
                SkipToNextLine( rHere );
            }
        }

        Content const raw_start( rHere );
        while( rHere.HasMore() ) {
            if( rHere != '"' ) {
                ++rHere;
            } else {
                if( rHere.Remaining() >= (mState->is_in_rawstring - 1) ) {
                    bool end_found = true;
                    for( auto i = mState->is_in_rawstring - 1; i > 0; --i ) {
                        if( rHere[i] != '"' ) {
                            end_found = false;
                            break;
                        }
                    }
                    if( end_found ) {
                        std::string_view const  str{&(*raw_start), &(*rHere)};
                        mState->raw_string += str;

                        // Add the String
                        mState->AddASTNode( std::make_shared<ASTNode_Constant>( mState->raw_string ) );

                        rHere += mState->is_in_rawstring; // skip all the quotes.

                        // we are done with this string.
                        mState->is_in_rawstring = 0;
                        mState->raw_string.clear();

                        return true;
                    }
                    // end not found yet.
                } // if Remaining()

                //NOTE: for the case \"\n\"\"\" and similar we can only increment by one in order to not pass the end by accident!
                ++rHere;
            }
        }

        // reaching here end was not found (yet).
        // save actual parsed string 
        std::string_view const  str{&(*raw_start), &(*rHere)};
        mState->raw_string += str;

        if( start ) {
            mState->saved_loc = MakeSrcLoc( saved );
        }

        return true;
    }

    /// Parses and integer (long long default) only.
    bool Integer( Content &rHere )
    {
        return Num( rHere, true );
    }

    /// Parses an integer (long long default) or decimal (double)
    bool Num( Content &rHere, bool integers_only = false )
    {
        bool sign = false;
        unsigned char const  first = static_cast<unsigned char>(*rHere);
        if( !std::isdigit( first ) ) {
            if( (first == '-' || first == '+') && std::isdigit( static_cast<unsigned char>(rHere[1]) ) ) {
                sign = true;
            } else {
                return false;
            }
        }

        Content const origin_pos = rHere;

        Content  start = first == '+' ? rHere + 1 : rHere; // skip unary +
        if( sign ) ++rHere; // advance to digit

        bool hex = false;
        if( rHere == '0' && rHere[1] == 'x' ) {
            hex = true;
            rHere += 2;
            start = rHere; // 0x cannot be parsed by from_chars(), therefor we must also handle a - sign by our self in such a case.
            while( rHere.HasMore() && std::isxdigit( static_cast<unsigned char>(*rHere) ) ) ++rHere;
        } else {
            while( rHere.HasMore() && std::isdigit( static_cast<unsigned char>(*rHere) ) ) ++rHere;
        }


        // floating point number?
        if( not integers_only && not hex && (rHere == '.' || rHere == 'e' || CheckWord("f64", rHere )) ) {
            //NOTE: Must support . _and_ e same time, e.g. 123.456e-12
            if( rHere == '.' ) {
                ++rHere;
                while( rHere.HasMore() && std::isdigit( static_cast<unsigned char>(*rHere) ) ) ++rHere;
            }
            if( rHere == 'e' ) {
                if( rHere[1] == '-' || rHere[1] == '+' ) {
                    ++rHere;
                }
                ++rHere;
                while( rHere.HasMore() && std::isdigit( static_cast<unsigned char>(*rHere) ) ) ++rHere;
            }

            Content const end = rHere;
            if( std::isalpha( static_cast<unsigned char>(*rHere) ) ) {
                if( not CheckWordAndMove( "f64", rHere ) ) {
                    util::throw_parsing_error( rHere, mState->GetFilePtr(), "Invalid suffix for float. Must be f64." );
                }
            }

            double val = -1.;
#if !_LIBCPP_VERSION // libc++14 fails here            
            auto const  res = std::from_chars( &(*start), (&(*end)), val );
            if( std::errc::result_out_of_range == res.ec ) {
                util::throw_parsing_error( start, mState->GetFilePtr(), "Double constant too big!" );
            } else if( std::errc::invalid_argument == res.ec ) { // huh? safety...
                rHere = origin_pos; // rollback
                return false;
            }
#else
            std::string const copy( &(*start), (&(*end)) );
            val = std::stod( copy ); // may throw ...
#endif

            mState->AddASTNode( std::make_shared<ASTNode_Constant>( val, util::make_srcloc( mState->GetFilePtr(), origin_pos, rHere ) ) );

            return true;
        }


        if( first == '-' ) {
            // here we must handle the minus by our self for the hex case, e.g. for -0xff only ff can be passed to from_chars.
            // but for streamlining the code we also do it for the not hex case.
            if( not hex ) { start += 1; } // skip -
            unsigned long long val = 0ULL;
            auto const  res = std::from_chars( &(*start), (&(*rHere)), val, hex ? 16 : 10 );
            if( std::errc::result_out_of_range == res.ec 
                || static_cast<unsigned long long>(std::numeric_limits<long long>::max()) < val 
                || 0ULL - std::numeric_limits<long long>::min() < val ) {
                util::throw_parsing_error( start, mState->GetFilePtr(), "Integer constant too big!" );
            } else if( std::errc::invalid_argument == res.ec ) { // huh? safety...
                rHere = origin_pos; // rollback
                return false;
            }

            if( std::isalpha( static_cast<unsigned char>(*rHere) ) ) {
                if( not CheckWordAndMove( "i64", rHere ) ) {
                    util::throw_parsing_error( rHere, mState->GetFilePtr(), "Invalid suffix for integer. Must be i64 for negative numbers." );
                }
            }

            signed long long int const  sval = -static_cast<long long>(val);
            mState->AddASTNode( std::make_shared<ASTNode_Constant>( sval, util::make_srcloc( mState->GetFilePtr(), origin_pos, rHere ) ) );
        } else {
            unsigned long long val = 0ULL;
            auto const  res = std::from_chars( &(*start), (&(*rHere)), val, hex ? 16 : 10 );
            if( std::errc::result_out_of_range == res.ec ) {
                util::throw_parsing_error( start, mState->GetFilePtr(), "Integer constant too big!" );
            } else if( std::errc::invalid_argument == res.ec ) { // huh? safety...
                rHere = origin_pos; // rollback
                return false;
            }

            ValueObject  v{val};

            if( std::isalpha( static_cast<unsigned char>(*rHere) ) ) {
                if( CheckWordAndMove( "i64", rHere ) ) {
                    mState->AddASTNode( std::make_shared<ASTNode_Constant>( util::ArithmeticFactory::Convert<I64>(v), util::make_srcloc( mState->GetFilePtr(), origin_pos, rHere ) ) );
                } else if( CheckWordAndMove( "u8", rHere ) ) {
                    // Convert() will allow defined overflow for unsigned.
                    // but for explicit u8 types we don't want this behavior!
                    if( val > std::numeric_limits<U8>::max() ) {
                        util::throw_parsing_error( start, mState->GetFilePtr(), "Integer constant too big!" );
                    }
                    mState->AddASTNode( std::make_shared<ASTNode_Constant>( util::ArithmeticFactory::Convert<U8>( v ), util::make_srcloc( mState->GetFilePtr(), origin_pos, rHere ) ) );
                } else if( CheckWordAndMove( "u64", rHere ) ) {
                    mState->AddASTNode( std::make_shared<ASTNode_Constant>( std::move(v), util::make_srcloc( mState->GetFilePtr(), origin_pos, rHere ) ) );
                } else {
                    util::throw_parsing_error( rHere, mState->GetFilePtr(), "Invalid suffix for integer. Must be u8, u64 or i64." );
                }
            } else {
                //special case: 0x1.1 --> hexdouble not allowed! check for dot and throw.
                if( hex && rHere == '.' ) {
                    util::throw_parsing_error( rHere, mState->GetFilePtr(), "floating point numbers are not allowed in hexadecimal notation!" );
                }
                mState->AddASTNode( std::make_shared<ASTNode_Constant>( util::ArithmeticFactory::Convert<I64>( v ), util::make_srcloc( mState->GetFilePtr(), origin_pos, rHere ) ) );
            }
        }

        return true;
    }

    /// Parses a string connstant or a string with in-string evaluation.
    bool String( Content &rHere, bool const in_string_eval_enabled )
    {
        if( rHere != '"' ) {
            return false;
        }
        Content const  start = rHere;
        ++rHere;
        bool finish = false;
        bool in_string_eval = false;
        bool at_least_one_in_string_eval = false;
        while( !finish ) {
            if( !in_string_eval ) {
                std::string  str;
                while( rHere.HasMore() && rHere != '"' && !in_string_eval ) {
                    switch( *rHere ) {
                    case '\\':  /* all escape sequences */
                        switch( rHere[1] ) {
                        case 't':  str.push_back( '\t' ); break;
                        case 'r':  str.push_back( '\r' ); break;
                        case 'n':  str.push_back( '\n' ); break;
                        case '"':  str.push_back( '"' );  break;
                        case '\\': str.push_back( '\\' ); break;
                        case '%':  str.push_back( '%' );  break;
                        default:
                            util::throw_parsing_error( rHere, mState->GetFilePtr(), "Invalid string escape sequence!" );
                        }
                        ++rHere;
                        break;
                    case '%':  /* in string eval ? */
                        if( in_string_eval_enabled ) {
                            if( rHere[1] == '(' ) {
                                in_string_eval = true;
                                if( !at_least_one_in_string_eval ) {
                                    at_least_one_in_string_eval = true;
                                    // the whole string will form one expression, e.g., ("test %(val)?!")
                                    mState->StartPlainExpression( MakeSrcLoc( start ) );
                                }
                                break;
                            }
                        }
                        [[fallthrough]];
                    default:
                        str.push_back( *rHere );
                    }
                    ++rHere;
                } // end while inner
                if( !rHere.HasMore() ) {
                    util::throw_parsing_error( start, mState->GetFilePtr(), "End of string not found!" );
                }
                // add the until here parsed string.
                mState->AddASTNode( std::make_shared<ASTNode_Constant>( std::move(str) ) );
                if( !in_string_eval ) {
                    if( at_least_one_in_string_eval ) {
                        mState->EndExpression( MakeSrcLoc( rHere ) );
                    }
                    ++rHere;
                    finish = true;
                }
            } else {
                assert( rHere == '(' );
                Content const  start_eval = rHere;
                std::string expr;
                expr.reserve( 32 );
                // We are finish when we found the outer closing bracket ).
                // Open brackets are counted with nested.
                // Don't count brackets inside a string literal!
                // Handle escape \" in string literal to not end the string too early!
                bool in_string = false;
                int nested = 0;
                while( rHere.HasMore() ) {
                    switch( *rHere ) {
                    case '(': if( !in_string ) ++nested; break;
                    case ')': if( !in_string ) --nested; break;
                    case '"': in_string = not in_string; break;
                    case '\\': /* possible escape sequence */
                        if( in_string ) {
                            // add escape and advance to next char which will be added unchecked.
                            expr.push_back( *rHere++ );
                        }
                        break;
                    default: break;
                    }
                    expr.push_back( *rHere );
                    ++rHere;
                    if( 0 == nested ) {
                        break;
                    }
                } // end while

                if( !rHere.HasMore() && nested > 0 ) {
                    util::throw_parsing_error( start_eval, mState->GetFilePtr(), "End of in-string-eval expression not found!" );
                }

                // add binary string concatenation operator first.
                mState->AddASTNode( std::make_shared<ASTNode_Binary_Operator>( "%" ) );

                // then parse and add the in-string expression.
                Content in_string_expr( expr );
                auto const old_size = mState->IndexStackSize();
                bool const completed = ParseStatements( in_string_expr );
                // check if expr left an odd state...
                if( not completed || mState->is_in_comment || mState->is_in_rawstring > 0 || mState->IndexStackSize() != old_size ) {
                    util::throw_parsing_error( start_eval, rHere - 1, mState->GetFilePtr(), "Invalid in-string-eval expression!" );
                }
                // add binary string concatenation operator for the rest of the string.
                mState->AddASTNode( std::make_shared<ASTNode_Binary_Operator>( "%" ) );

                in_string_eval = false;
            } // if
        } // end while outer
        return true;
    }

    enum eIDResult
    {
        IDNotFound = 0,
        IDResultBinaryOperator,
        IDResultUnaryOperator,
        IDResultID
    };

    eIDResult ID( Content &rHere )
    {
        // first char must be alpha or _, all others alpha, _ or number
        if( rHere != '_' && !std::isalpha( static_cast<unsigned char>(*rHere) ) ) {
            return IDNotFound;
        }
        Content const start = rHere++;
        while( rHere.HasMore() && (rHere == '_' || std::isalnum(static_cast<unsigned char>(*rHere))) ) ++rHere;

        std::string_view const id{&(*start), &(*rHere)};

        // check for constants first (this is more like a workaround, could be done anywhere else also...)
        if( id == "true" ) {
            mState->AddASTNode( std::make_shared<ASTNode_Constant>( true, util::make_srcloc( mState->GetFilePtr(), start ) ) );
            return IDResultID; // same effect
        } else if( id == "false" ) {
            mState->AddASTNode( std::make_shared<ASTNode_Constant>( false, util::make_srcloc( mState->GetFilePtr(), start ) ) );
            return IDResultID; // same effect
        } else if( id == "and" || id == "or" || id == "mod" // logical and / or, arithmetic modulo
                || id == "lt"  || id == "le" || id == "gt" || id == "ge" || id == "ne" || id == "eq" ) { // comparison
            mState->AddASTNode( std::make_shared<ASTNode_Binary_Operator>( std::string( id ), MakeSrcLoc( start ) ) );
            return IDResultBinaryOperator;
        } else if( id == "not" || id == "bit_not" ) { // logical not / bit not
            mState->AddASTNode( std::make_shared<ASTNode_Unary_Operator>( std::string( id ), MakeSrcLoc( start ) ) );
            return IDResultUnaryOperator;
        } else if( id == "bit_and" || id == "bit_or" || id == "bit_xor" || id == "bit_lsh" || id == "bit_rsh" ) { // bit and|or|xor, lsh|rsh
            mState->AddASTNode( std::make_shared<ASTNode_Bit_Operator>( std::string( id ), MakeSrcLoc( start ) ) );
            return IDResultBinaryOperator;
        } else if( id == "is" ) { // is type operator
            mState->AddASTNode( std::make_shared<ASTNode_Is_Type>( MakeSrcLoc( start, rHere ) ) );
            return IDResultBinaryOperator;
        } else if( id == "as" ) { // is type operator
            mState->AddASTNode( std::make_shared<ASTNode_As_Type>( MakeSrcLoc( start, rHere ) ) );
            return IDResultBinaryOperator;
        }

        // NOTE: With the actual design kind of superfluous. Only for somebody calls this function from outside directly.
        if( is_keyword( id ) ) {
            util::throw_parsing_error( start, mState->GetFilePtr(), "Keyword not allowed as identifier!" );
        }
     
        mState->AddASTNode( std::make_shared<ASTNode_Identifier>( id, MakeSrcLoc( start, rHere ) ) );

        return IDResultID;
    }

    enum class eSymFound
    {
        Nothing = 0,
        BinaryOperator,
        UnaryOperator,
        OpenExpr,
        CloseExpr,
        OpenBlock,
        CloseBlock,
        OpenSubscr,
        CloseSubscr,
    };

    /// parses all non alpha-numeric symbols (except strings)
    eSymFound Symbol( Content &rHere )
    {
        Content const start = rHere;
        switch( *rHere ) {
        case '-':
        case '+': 
            {
                eSymFound res = eSymFound::Nothing;
                char const op = *rHere;
                if( mState->CanAddNodeWhichNeedLHS() ) {
                    mState->AddASTNode( std::make_shared<ASTNode_Binary_Operator>( std::string( 1, op ), MakeSrcLoc( start ) ) );
                    res = eSymFound::BinaryOperator;
                } else if( std::isdigit( static_cast<unsigned char>(rHere[1])) ) {
                    // parse as -Num/+Num constant!
                    return res;
                } else {
                    // unary operator +/-
                    mState->AddASTNode( std::make_shared<ASTNode_Unary_Operator>( std::string( 1, op ), MakeSrcLoc( start ) ) );
                    res = eSymFound::UnaryOperator;
                }
                ++rHere;
                return res;
            }
        case '*':
        case '/':
        case '%':
            {
                char const op = *rHere;
                mState->AddASTNode( std::make_shared<ASTNode_Binary_Operator>( std::string( 1, op ), MakeSrcLoc( start ) ) );
                ++rHere;
                return eSymFound::BinaryOperator;
            }
        case '.':
            {
                mState->AddASTNode( std::make_shared<ASTNode_Dot_Operator>( MakeSrcLoc( start ) ) );
                ++rHere;
                return eSymFound::BinaryOperator;
            }
        case '<':
        case '>':
            {
                std::string op( 1, *rHere );
                ++rHere;
                if( rHere == '=' ) {
                    op += '=';
                    ++rHere;
                }
                mState->AddASTNode( std::make_shared<ASTNode_Binary_Operator>( op, MakeSrcLoc( start ) ) );
                return eSymFound::BinaryOperator;
            }
        case '=':
            if( rHere[1] == '=' ) {
                rHere += 2;
                mState->AddASTNode( std::make_shared<ASTNode_Binary_Operator>( "==", MakeSrcLoc( start ) ) );
                return eSymFound::BinaryOperator;
            }
            return eSymFound::Nothing;
        case '!':
            if( rHere[1] == '=' ) {
                rHere += 2;
                mState->AddASTNode( std::make_shared<ASTNode_Binary_Operator>( "!=", MakeSrcLoc( start ) ) );
                return eSymFound::BinaryOperator;
            }
            return eSymFound::Nothing;
        case ':':
            if( rHere[1] == '=' ) {
                rHere += 2;
                mState->AddASTNode( std::make_shared<ASTNode_Assign>( false /*not shared / copy*/, MakeSrcLoc( start ) ) );
                return eSymFound::BinaryOperator;
            }
            return eSymFound::Nothing;
        case '@':
            switch( rHere[1] ) {
            case '@':
                rHere += 2;
                mState->AddASTNode( std::make_shared<ASTNode_Binary_Operator>( "@@", MakeSrcLoc( start ) ) ); // shared_with
                return eSymFound::BinaryOperator;
            case '=':
                rHere += 2;
                mState->AddASTNode( std::make_shared<ASTNode_Assign>( true /* shared*/, MakeSrcLoc( start ) ) );
                return eSymFound::BinaryOperator;
            case '?':
                rHere += 2;
                mState->AddASTNode( std::make_shared<ASTNode_Unary_Operator>( "@?", MakeSrcLoc( start ) ) ); // share_count
                return eSymFound::UnaryOperator;
            }
            return eSymFound::Nothing;
        case '[':
            if( mState->CanAddNodeWhichNeedLHS() ) {
                mState->StartSubscript( MakeSrcLoc( start ) );
                ++rHere;
                return eSymFound::OpenSubscr;
            } else {
                return eSymFound::Nothing;
            }
        case ']':
            mState->EndSubscript( MakeSrcLoc( start ) );
            ++rHere;
            return eSymFound::CloseSubscr;
        case '(':
            mState->StartExpression( MakeSrcLoc( start ) );
            ++rHere;
            return eSymFound::OpenExpr;
        case ')':
            mState->EndExpression( MakeSrcLoc( start ) );
            ++rHere;
            return eSymFound::CloseExpr;
        case '{':
            mState->StartBlock( MakeSrcLoc( start ) );
            ++rHere;
            return eSymFound::OpenBlock;
        case '}':
            mState->EndBlock( MakeSrcLoc( start ) );
            ++rHere;
            return eSymFound::CloseBlock;
        case LF:  // we handle \r as whitespace. only \n is line feed!
        case ',': // like new line
            mState->NewLine();
            ++rHere;
            return eSymFound::BinaryOperator; // same effect.
        default:
            return eSymFound::Nothing;
        }   
    }

    bool Var_Def_Undef( Content &rHere )
    {
        Content const start = rHere;
        if( CheckWordAndMove( "def", rHere ) ) {
            mState->AddASTNode( std::make_shared<ASTNode_Var_Def_Undef>( ASTNode_Var_Def_Undef::eType::Def, MakeSrcLoc( start, rHere ) ) );
            return true;
        } else if( CheckWordAndMove( "const", rHere ) ) {
            mState->AddASTNode( std::make_shared<ASTNode_Var_Def_Undef>( ASTNode_Var_Def_Undef::eType::Const, MakeSrcLoc( start, rHere ) ) );
            return true;
        } else if( CheckWordAndMove( "undef", rHere ) ) {
            mState->AddASTNode( std::make_shared<ASTNode_Var_Def_Undef>( ASTNode_Var_Def_Undef::eType::Undef, MakeSrcLoc( start, rHere ) ) );
            return true;
        } else if( CheckWordAndMove( "is_defined", rHere ) ) {
            mState->AddASTNode( std::make_shared<ASTNode_Var_Def_Undef>( ASTNode_Var_Def_Undef::eType::IsDef, MakeSrcLoc( start, rHere ) ) );
            return true;
        } else if( CheckWordAndMove( "debug", rHere ) ) {
            mState->AddASTNode( std::make_shared<ASTNode_Var_Def_Undef>( ASTNode_Var_Def_Undef::eType::Debug, MakeSrcLoc( start, rHere ) ) );
            return true;
        }
        return false;
    }

    bool Typeof_Typename( Content &rHere )
    {
        Content const start = rHere;
        if( CheckWordAndMove( "typename", rHere ) ) {
            mState->AddASTNode( std::make_shared<ASTNode_Typeof_Typename>( true, MakeSrcLoc( start, rHere ) ) );
            return true;
        } else if( CheckWordAndMove( "typeof", rHere ) ) {
            mState->AddASTNode( std::make_shared<ASTNode_Typeof_Typename>( false, MakeSrcLoc( start, rHere ) ) );
            return true;
        }
        return false;
    }


    /// return value of Parsing functions which must signal more than just a 'found',
    /// e.g. if/else, stop, loop, return
    enum eFound
    {
        NotFound = 0,
        FoundOpen,     // obsolete now (handled by Symbol())
        FoundClose,    // obsolete now (handled by Symbol())
        FoundIf      = FoundOpen,
        FoundElse    = FoundClose,
        FoundControl = FoundOpen,
        FoundWith    = FoundClose,
        FoundTry     = FoundOpen,
        FoundCatch   = FoundClose,
    };

    eFound Control_Stop_Loop( Content &rHere )
    {
        Content const start = rHere;
        if( CheckWordAndMove( "stop", rHere ) ) {
            SkipWhitespace( rHere );
            std::string_view sv;
            std::string label = "";
            if( SimpleString( sv, rHere ) ) {
                label = sv;
            }
            bool with_statement = false;
            SkipWhitespace( rHere );
            if( CheckWordAndMove( "with", rHere ) ) {
                with_statement = true;
            }
            mState->AddASTNode( std::make_shared<ASTNode_StopLoop_Statement>( label, with_statement, MakeSrcLoc( start ) ) );
            return with_statement ? FoundWith : FoundControl;
        } else if( CheckWordAndMove( "loop", rHere ) ) {
            SkipWhitespace( rHere );
            std::string_view sv;
            std::string label = "";
            if( SimpleString( sv, rHere ) ) {
                label = sv;
            }
            mState->AddASTNode( std::make_shared<ASTNode_LoopToHead_Statement>( label, MakeSrcLoc( start ) ) );
            return FoundControl;
        }
        return NotFound;
    }

    eFound Return_Exit( Content &rHere )
    {
        Content const start = rHere;
        if( CheckWordAndMove( "return", rHere ) ) {
            // for the time being a statement/expression is mandatory!
            mState->AddASTNode( std::make_shared<ASTNode_Return_Statement>( true, MakeSrcLoc( start ) ) );
            return FoundWith;
        } else if( CheckWordAndMove( "_Exit", rHere ) ) {
            // for the time being a statement/expression is mandatory!
            mState->AddASTNode( std::make_shared<ASTNode_Exit_Statement>( true, MakeSrcLoc( start ) ) );
            return FoundWith;
        }
        return NotFound;
    }

    eFound Suspend_Yield_Breakpoint( Content &rHere )
    {
        Content const start = rHere;
        if( CheckWordAndMove( "suspend", rHere ) ) {
            mState->AddASTNode( std::make_shared<ASTNode_Suspend_Statement>( MakeSrcLoc( start ) ) );
            return FoundWith;
        } else if( CheckWordAndMove( "yield", rHere ) ) {
            mState->AddASTNode( std::make_shared<ASTNode_Yield_Statement>( MakeSrcLoc( start ) ) );
            return FoundWith;
        } else if( CheckWordAndMove( "breakpoint", rHere ) ) {
            SkipWhitespace( rHere );
            std::string_view sv;
            std::string label = "";
            if( SimpleString( sv, rHere ) ) {
                label = sv;
            }
            mState->AddASTNode( std::make_shared<ASTNode_Breakpoint>( std::move(label), MakeSrcLoc( start ) ) );
            return FoundWith;
        }

        return NotFound;
    }

    eFound If_Else( Content &rHere )
    {
        if( CheckWord( "if", rHere ) ) {
            mState->StartIf( MakeSrcLoc( rHere ) );
            rHere += 2;
            return FoundIf;
        } else if( CheckWord( "else", rHere ) ) {
            mState->StartElse( MakeSrcLoc( rHere ) );
            rHere.MoveInLine_Unchecked( 4 );
            return FoundElse;
        }
        return NotFound;
    }

    bool Repeat( Content &rHere )
    {
        if( CheckWordAndMove( "repeat", rHere ) ) {
            Content const start = rHere;
            SkipWhitespace( rHere );
            std::string_view sv;
            std::string label = "";
            if( SimpleString( sv, rHere ) ) {
                label = sv;
            }
            mState->StartRepeat( label, MakeSrcLoc( start ) );
            return true;
        }
        return false;
    }

    bool Forall( Content &rHere )
    {
        if( CheckWordAndMove( "forall", rHere ) ) {
            Content const start = rHere;
            SkipWhitespace( rHere );
            std::string_view sv;
            std::string label = "";
            if( SimpleString( sv, rHere ) ) {
                label = sv;
            }
            mState->StartForall( label, MakeSrcLoc( start ) );
            return true;
        } else if( CheckWord( "in", rHere ) ) {  // special handling of 'in' keyqord inside forall condition.
            if( mState->IsInForallCondition() ) {
                // create a dummy for allow a third ast node without complaining...
                mState->AddASTNode( std::make_shared<ASTNode_Dummy>( "in", "in", MakeSrcLoc(rHere)));
                rHere += 2;
                return true;
            }
        }
        return false;
    }

    bool Func( Content &rHere )
    {
        if( CheckWordAndMove( "func", rHere ) ) {
            mState->StartFunc( MakeSrcLoc( rHere ) );
            return true;
        }
        return false;
    }

    eFound Try_Catch( Content &rHere )
    {
        Content const start = rHere;
        if( CheckWordAndMove( "catch", rHere ) ) {
            // check for " ( <errname> ) ", whereby errname is optinal as well as the brackets.
            // note: we do a shortcut here for now and not parse it as an expression but directly...
            SkipWhitespace( rHere );
            std::string errname;
            if( rHere == '(' ) {
                Content const start_bracket = rHere;
                ++rHere;
                SkipWhitespace( rHere );
                
                if( std::isalpha( static_cast<unsigned char>(*rHere) ) ) {
                    Content const start_name = rHere;
                    while( rHere.HasMore() && (rHere == '_' || std::isalnum( static_cast<unsigned char>(*rHere) )) ) ++rHere;
                    errname = std::string_view{&(*start_name), &(*rHere)};
                }
                SkipWhitespace( rHere );
                if( rHere != ')' ) {
                    util::throw_parsing_error( start_bracket, mState->GetFilePtr(), "Closing bracket for catch not found!" );
                }
                ++rHere;
            }

            mState->AddASTNode( std::make_shared<ASTNode_Catch>( errname, MakeSrcLoc( start, rHere ) ) );

            return FoundCatch;
        } else if( CheckWordAndMove( "try", rHere ) ) {
            mState->AddASTNode( std::make_shared<ASTNode_Try>( MakeSrcLoc( start, rHere ) ) );
            return FoundTry;
        }
        return NotFound;
    }


    /// Parses all of content in \param rHere. Every line must be complete including the line ending. 
    /// Partial parsing is supported (rHere must not be the complete script, but at least one line (or empty).).
    bool ParseStatements( Content &rHere )
    {
        // Helper struct to check required line break after a statement is complete.
        // Otherwise whitespace as statement separator would be enough.
        struct NextLineRequired_Helper
        {
            bool is_set = false;
            long long line = -1;

            void Unset()
            {
                is_set = false;
            }

            void Set( Content const &r )
            {
                line = r.CurrentLine();
                is_set = true;
            }

            bool HasViolation( Content const &r )
            {
                if( is_set ) {
                    is_set = false;
                    return !(r.CurrentLine() > line);
                }
                return false;
            }

            [[noreturn]] void Throw( Content const &rHere, std::shared_ptr<std::string> const &rFile ) const
            {
                util::throw_parsing_error( rHere, rFile, "More than one statement/expression per line! '\\n' (line feed) missing!" );
            }

        } next_line_required;

        // the loop tries to parse all until HasMore() of given input content returns false.
        // one loop iteration is one symbol with one prior skipped whitespace.

        do {

            Content const  pos1 = rHere; // save current pos.

            // first parse until not in multi-line comment anymore.
            if( mState->is_in_comment ) {
                Comment( rHere );
                if( mState->is_in_comment ) { // still in comment ...
                    return not rHere.HasMore();
                }
            } else if( mState->is_in_rawstring > 0 ) {
                RawString( rHere );
                if( mState->is_in_rawstring > 0 ) { // still in raw string ...
                    return not rHere.HasMore();
                }
                next_line_required.Set( rHere );
            } else if( HashLine( rHere ) ) {

            } else if( mState->disabled || mState->tsvm_mode ) {
                // in disabled or tsvm mode we only parse hash lines until enabled again.
                SkipToNextLine( rHere );
            } else {
                SkipWhitespace( rHere );

                Content const  pos2 = rHere; // save current pos
                if( Comment( rHere ) ) {
                    if( mState->is_in_comment ) {
                        return not rHere.HasMore();
                    }
                } else if( RawString( rHere ) ) {
                    if( next_line_required.HasViolation( pos2 ) ) {
                        next_line_required.Throw( pos2, mState->GetFilePtr() );
                    }
                    if( mState->is_in_rawstring > 0 ) { // still in raw string ...
                        return not rHere.HasMore();
                    }
                    next_line_required.Set( rHere );
                } else if( eSymFound const symfound = Symbol( rHere ); symfound != eSymFound::Nothing ) {
                    switch( symfound ) {
                    case eSymFound::BinaryOperator:
                        next_line_required.Unset();
                        break;
                    case eSymFound::OpenExpr:
                        if( mState->IsInCall() ) {
                            next_line_required.Unset();
                        } else if( next_line_required.HasViolation( rHere ) ) {
                            next_line_required.Throw( pos2, mState->GetFilePtr() );
                        }
                        break;
                    case eSymFound::CloseExpr:
                        if( mState->IsInIf() || mState->IsInFunc() || mState->IsInForall() ) {
                            next_line_required.Unset();
                        } else {
                            next_line_required.Set( rHere );
                        }
                        break;
                    case eSymFound::UnaryOperator:
                    case eSymFound::OpenBlock:
                        if( next_line_required.HasViolation( rHere ) ) {
                            next_line_required.Throw( pos2, mState->GetFilePtr() );
                        }
                        break;
                    case eSymFound::CloseBlock:
                        next_line_required.Set( rHere );
                        break;
                    case eSymFound::OpenSubscr:
                        next_line_required.Unset();
                        break;
                    case eSymFound::CloseSubscr:
                        next_line_required.Set( rHere );
                        break;
                    case eSymFound::Nothing:
                        break;
                    default:
                        //TODO: use std::unreachable in C++23
#if defined( _MSC_VER ) // MSVC
                        __assume(false);
#else // GCC, clang, ...
                        __builtin_unreachable();
#endif
                    }
                } else if( Var_Def_Undef( rHere ) ) {
                    if( next_line_required.HasViolation( rHere ) ) {
                        next_line_required.Throw( pos2, mState->GetFilePtr() );
                    }
                } else if( Typeof_Typename( rHere ) ) {
                    if( next_line_required.HasViolation( rHere ) ) {
                        next_line_required.Throw( pos2, mState->GetFilePtr() );
                    }
                } else if( eFound const found_return = Return_Exit( rHere ) ) {
                    if( next_line_required.HasViolation( rHere ) ) {
                        next_line_required.Throw( pos2, mState->GetFilePtr() );
                    }
                    if( found_return != FoundWith ) {
                        next_line_required.Set( rHere );
                    }
                } else if( eFound const found_suspend = Suspend_Yield_Breakpoint( rHere ) ) {
                    if( next_line_required.HasViolation( rHere ) ) {
                        next_line_required.Throw( pos2, mState->GetFilePtr() );
                    }
                    if( found_suspend != FoundWith ) {
                        next_line_required.Set( rHere );
                    }
                } else if( eFound const found_control = Control_Stop_Loop( rHere ) ) {
                    if( next_line_required.HasViolation( rHere ) ) {
                        next_line_required.Throw( pos2, mState->GetFilePtr() );
                    }
                    if( found_control != FoundWith ) {
                        next_line_required.Set( rHere );
                    }
                } else if( Func( rHere ) ) {
                    if( next_line_required.HasViolation( rHere ) ) {
                        next_line_required.Throw( pos2, mState->GetFilePtr() );
                    }
                } else if( eFound const found_try = Try_Catch( rHere ) ) {
                    if( found_try == FoundTry ) {
                        if( next_line_required.HasViolation( rHere ) ) {
                            next_line_required.Throw( pos2, mState->GetFilePtr() );
                        }
                    } else {
                        next_line_required.Unset();
                    }
                } else if( Repeat( rHere ) ) {
                    if( next_line_required.HasViolation( rHere ) ) {
                        next_line_required.Throw( pos2, mState->GetFilePtr() );
                    }
                } else if( Forall( rHere ) ) {
                    if( mState->IsInForallCondition() ) {
                        next_line_required.Unset();
                    } else if( next_line_required.HasViolation( rHere ) ) {
                        next_line_required.Throw( pos2, mState->GetFilePtr() );
                    }
                } else if( eFound const found_if = If_Else( rHere ) ) {
                    if( found_if == FoundIf && next_line_required.HasViolation( rHere ) ) {
                        next_line_required.Throw( pos2, mState->GetFilePtr() );
                    } else if( found_if == FoundElse ) {
                        next_line_required.Unset();
                    }
                } else if( eIDResult const resid = ID( rHere ) ) {
                    if( resid == IDResultID ) {
                        if( next_line_required.HasViolation( rHere ) ) {
                            next_line_required.Throw( pos2, mState->GetFilePtr() );
                        }
                        if( !mState->IsInFunc() ) {
                            next_line_required.Set( rHere );
                        }
                    } else if( resid == IDResultUnaryOperator ) {
                        if( next_line_required.HasViolation( rHere ) ) {
                            next_line_required.Throw( pos2, mState->GetFilePtr() );
                        }
                    } else { // BinaryOperator
                        next_line_required.Unset();
                    }
                } else if( String( rHere, true ) ) {
                    if( next_line_required.HasViolation( pos2 ) ) {
                        next_line_required.Throw( pos2, mState->GetFilePtr() );
                    }
                    next_line_required.Set( rHere );
                } else if( Num( rHere ) ) {
                    if( next_line_required.HasViolation( rHere ) ) {
                        next_line_required.Throw( pos2, mState->GetFilePtr() );
                    }
                    next_line_required.Set( rHere );
                }
            }

            // check if there was progress in the last run or we reached EOS.
            if( pos1.Processed() == rHere.Processed() || rHere == NUL ) {
                break;
            }

        } while( rHere.HasMore() );

        return not rHere.HasMore();
    }

};


} // namespace teascript

