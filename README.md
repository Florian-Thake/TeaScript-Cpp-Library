# TeaScript C++ Library
This is a snapshot of the latest Release of the **TeaScript C++ Library** for embed in C++ Applications.<br><br>
Extend your applications dynamically during runtime with TeaScript.<br>
Once your application has customization points for TeaScript each installation/distribution can be extended/modified without expensive re-compile and deployment procedure with arbitrary and individual functionality.

TeaScript is an embeddable and standalone **Multi-Paradigm script language** close to C++ syntax but easier to use.<br>
More information about TeaScript is available here: https://teascript.run-by-ai.cloud/teascript/overview-and-highlights/

This Library can be used as a **header only** library and can be **dependency free** for fully C++20 supporting compilers / C++ standard libraries (optional features require to include other free software libraries).

Provided with this Library is a demo app for illustrating the C++ API usage and a basic way for execute TeaScript files.

The full featured **TeaScript Host Application** for execute standalone script files, an interactive shell, a REPL, debugging capabilities, time measurement and more can be downloaded **for free** as a **pre-compiled** Windows and Linux bundle and with included source code here:<br>
https://teascript.run-by-ai.cloud/teascript/downloads/<br>

Also, a Library bundle with more example scripts is available in the download section as well.

## 🎉 TeaScript has a new home!
TeaScript moved to a new website — have a look:<br>
https://teascript.run-by-ai.cloud/ <br>
<br>
Read all about the re-launch in the corresponding blog post:<br>
https://teascript.run-by-ai.cloud/blog/relaunch-of-the-teascript-home-page/

# About TeaScript
**🎂 4 years TeaScript:** On the 12th December in 2022 the first public release of TeaScript (0.8.0) was published. For the 4th anniversary, the patch release 0.17.2 is published.<br>
<br>**Patch Release 0.17.2:** TeaScript 0.17.2 fixes a possible wrong jump address for an else with optimization level O1 or higher and several parsing edge cases (e.g., a closing `)` or `]` on a distinct new line, strings with in-string evaluation inside expressions).<br>
It already contains the fixes of the previous patch release 0.17.1: a regression of 0.17.0 in the forall loop for one element sized Tuples/Maps, issues with the O2 optimization and some more bugs.<br>
It is available in the [download section](https://teascript.run-by-ai.cloud/teascript/downloads/), as [GitHub Release](https://github.com/Florian-Thake/TeaScript-Cpp-Library/releases/tag/v0.17.2) and on the branch [patch/0.17.2](https://github.com/Florian-Thake/TeaScript-Cpp-Library/tree/patch/0.17.2). (The main branch contains all fixes as well.)<br>
<br>**What is new in TeaScript 0.17.0?** TeaScript 0.17 comes with a new Map type, a try statement for convenient error propagation, the reflection extension for C++ structs and more.<br>
<br>Get all infos in the **latest blog post**:<br>
https://teascript.run-by-ai.cloud/blog/release-of-teascript-0-17-0/ <br>
<br>**What was new in TeaScript 0.16.0?** TeaScript 0.16 comes with a distinct Error type, a catch statement, default shared params, BSON support and more.<br>
<br>Read all infos in the corresponding blog post:<br>
https://teascript.run-by-ai.cloud/blog/release-of-teascript-0-16-0/ <br>
<br>**What was new in TeaScript 0.15.0?** TeaScript 0.15 comes with a Web Server / Web Client module preview, full JSON read/write support and more.<br>
<br>**Watch the web feature demo on YouTube:** <br>
https://youtu.be/31_5-IrHcaE <br>
<br>Read all infos in the corresponding blog post:<br>
https://teascript.run-by-ai.cloud/blog/release-of-teascript-0-15-0/ <br>

## Summary of the last releases
### TeaScript 0.17.0
- a new **Map** type for map arbitrary keys to arbitrary values (ordered by key, not limited to String keys).
- a **try** statement for convenient and efficient error propagation (roughly equivalent to `stmt catch( err ) { return err }`).
- the **reflection extension** for convert C++ structs from/to TeaScript (Named Tuples) without macros or registration.
### TeaScript 0.16.0
- a new and distinct **Error** type
- a **catch** statement similar as in and highly inspired by [Zig](https://ziglang.org/documentation/master/#catch).
- Function parameters are **shared assign** by default now.
- experimental **BSON** support.
### TeaScript 0.15.0
- **Web module** as a preview for **http client / server** functionality with enhanced build-in **JSON** support.
- Full **JSON** support for read and write operations (String/File ⟷ (Named) Tuple).
- Provided C++ JSON adapter for nlohmann::json, RapidJSON, Boost.Json and PicoJson.
- Added missing write support for TOML (now TOML is complete as well).
- Import/export of C++ JSON / TOML objects from/to ValueObject of TeaScript (as a Named Tuple)

### Example Files for the last releases
[Map and try example](demo/example_v0.17.tea), [Map UnitTest](demo/corelibrary_test07.tea), [C++ Reflection Demo](demo/reflectcpp_demo.cpp), [web_client.tea](demo/web_client.tea), [web_server.tea](demo/web_server.tea), [JSON Support UnitTest](demo/corelibrary_test05.tea), [Json C++ Import/Export](https://github.com/Florian-Thake/TeaScript-Cpp-Library/blob/6a7f348a7d8c959187b6f7ddcb5ed0c4e0e092c9/demo/teascript_demo.cpp#L90), [Error and Catch UnitTest](demo/corelibrary_test06.tea), [Catch and BSON example](demo/example_v0.16.tea)

**Hint:** Better syntax highlighting is on the TeaScript home page, in Notepad++ with the provided [SyntaxHighlighting.xml](TeaScript_SyntaxHighlighting_Notepad%2B%2B.xml), or via the [Pygments lexer](tools/syntax/README.md) (e.g. for rendering TeaScript code on web pages and in documentation).

## Example Reflection of C++ structs
**Note:** Reflection is available starting with **0.17.0**. It is an opt-in feature and needs the [reflect-cpp](https://github.com/getml/reflect-cpp) library (see optional feature section below).<br>
Try the [Reflection Demo](demo/reflectcpp_demo.cpp) by yourself with the help of the demo project. This file also contains a usage instruction.

Imagine you have the following C++ struct and instance:
```cpp
// some C++ struct (note the self reference in children)
struct Person
{
    std::string first_name;
    std::string last_name;
    int age{0};
    std::vector<Person> children;
};

// create an example instance of the C++ struct.
auto  homer = Person{.first_name = "Homer",
                     .last_name = "Simpson",
                     .age = 45};
homer.children.emplace_back( Person{"Maggie", "Simpson", 1} );
homer.children.emplace_back( Person{"Bart", "Simpson", 10} );
```
If you want to use a copy of homer in TeaScript you can reflect it in without macros, registratrion or other prerequisites like this:
```cpp
// create the default teascript engine.
teascript::Engine engine;

// import the C++ struct instance into TeaScript.
teascript::reflect::into_teascript( engine, "homer", homer );

// nothing more to to, thats all!
```
Now, within TeaScript we can use 'homer':
```cpp
tuple_print( homer, "homer", 10 )  // prints all (nested) elements with name and value

// access some fields
homer.first_name    // "Homer"
homer.age           // 45
homer["last_name"]  // "Simpson" (alternative way of accessing elements by key, by index and ."key name" is also possible)
homer.children[0].first_name  // Maggie
homer.children[1].first_name  // Bart

// NOW modifying it by adding Lisa as a child
_tuple_append( homer.children, _tuple_named_create( ("first_name", "Lisa"), ("last_name", "Simpson"), ("age", 8), ("children", json_make_array() ) ) )
// create a shared reference to Lisa
def lisa @= homer.children[2]
```
Now we can reflect Lisa back into a new C++ Person struct instance via this code:
```cpp
// exporting from TeaScript into a new C++ struct instance!
// !!!
Person lisa = teascript::reflect::from_teascript<Person>( engine, "lisa" );
// !!! - Thats all !
```
Use lisa in C++ freely now. This is possible with the current supported minimum compiler versions (see below) in <nobr>C++20</nobr>.

## Example HTTP GET
**Please, note:** The pre-compiled Windows and Linux packages of the TeaScript Host Application have this feature enabled by default (download link above).<br>
For the TeaScript C++ Library it is an opt-in feature and must be enabled first before compilation (see optional feature section below).
```cpp
// issue a http GET request (here to a test page for JSON as payload)
def reply := web_get( "headers.jsontest.com" )
 
// access http status code and its reason (may print "200: OK")
println( reply.code % ": " % reply.reason )
 
// print all header entries of the reply
tuple_print( reply.header, "header", 1 )
 
// the above may print:
// [...]
// header.Date: "Sat, 31 Aug 2024 13:34:26 GMT"
// header.Server: "Google Frontend"
// header.Content-Length: "236"
 
// If the payload was sent as Content-Type "application/json" TeaScript automatically
// builds a Tuple out of it. Then all elements/objects can be accessed directly.
// In this example the server just echoed the header of the request back as a json
// formatted string and TeaScript created a Json compatible Tuple from it:
     
// print the Host value
println( reply.json.Host )
// print the User-Agent
println( reply.json["User-Agent"] )
// dot access possible as well!
println( reply.json."User-Agent" )
```
## Example for convenient error handling with the catch and try statement
More information to the Error type can be found here https://teascript.run-by-ai.cloud/blog/release-of-teascript-0-16-0/#error_type
```cpp
// _strtonum returns an Error if the String cannot be parsed to an integer.
// Here catch is used for yielding default values on error.
def x := _strtonum( "3" ) catch -1    // no Error, x is 3
 
def y := _strtonum( "xyz" ) catch -1  // Error, y is -1
 
// catch can be chained
def z := _strtonum( "xyz" ) catch _strtonum( "3" ) catch -1 // z is 3
 
 
// catch the error and do sth. with it.
def a := _strtonum( "uvw" ) catch( err ) { 
    println("Error: %(err)\nReturning default: 100!" )
    100 
} 
 
// catch can be used for early return on errors
func test(s1, s2)
{
    def n1 := _strtonum( s1 ) catch( err ) return err
    def n2 := _strtonum( s2 ) catch( err ) return err
    if( n2 == 0 ) { return "n2 is zero!" as Error }
 
    // reaching here only if no Error occurred!
    n1 / n2
}
 
def baz := test( "4", "2" )     // baz is 2
def foo := test( "10", "xyz" )  // foo is Error
 
// handle error by exiting script
def bar := test( "qwert", "2" ) catch (err) {
    fail_with_message( err ) // prints err and exit
}
```
The new **try** statement of 0.17.0 is the convenient (and more efficient) way for the early return on errors.
More information to the try statement can be found here https://teascript.run-by-ai.cloud/blog/release-of-teascript-0-17-0/#try_statement
```cpp
// try is roughly equivalent to 'stmt catch( err ) { return err }',
// but the Error does not need to be stored in a variable.
func get_number_from_file( file )
{
    def content := try readtextfile( file )  // returns the Error of readtextfile on error
    def number  := try _strtonum( content )  // returns the Error of _strtonum on error
 
    // reaching here only if no Error occurred!
    abs( number )
}
 
// the caller can handle the propagated Error as usual, e.g. with catch
def num := get_number_from_file( "/path/to/file.txt" ) catch( err ) {
    println( "Error: %(err)" )
    0
}
```

## General information
Get a very nice overview with the most **impressive highlights** here:<br>
https://teascript.run-by-ai.cloud/teascript/overview-and-highlights/ <br>
<br>
Read nice introductions of every new language and library feature in the release blog post collection:<br>
[Release blog posts](https://teascript.run-by-ai.cloud/teascript/downloads/#all_release_articles) <br>

TeaScript language documentation:<br>
https://teascript.run-by-ai.cloud/teascript/language-documentation/ <br>
Integrated Core Library Documentation:<br>
https://teascript.run-by-ai.cloud/teascript/core-library-documentation/<br>
<br>
Read a comparison between TeaScript and other C++ scripting libraries:<br>
https://teascript.run-by-ai.cloud/blog/script-language-comparison-for-embed-in-cpp/

# Example Usage

The first example will do the classic "Hello World" with the TeaScript C++ Library.
```cpp
// TeaScript includes
#include "teascript/Engine.hpp"

int main()
{
    // create a TeaScript default engine.
    teascript::Engine  engine;  
    
    // add a const string variable (just for illustrating variable usage)
    engine.AddConst( "mytext", "Hello, World!" );    // variable mytext is a const string.
    
    engine.ExecuteCode( "println( mytext )" ); // print the text to stdout - thats all!
    
    return 0;
}
```

The next example will use variables and do a computation.
```cpp
// TeaScript includes
#include "teascript/Engine.hpp"

// create a TeaScript default engine (e.g. in the main() function).
teascript::Engine  engine;

// add 2 integer variables a and b.
engine.AddVar( "a", 2 );   // variable a is mutable with value 2
engine.AddVar( "b", 3 );   // variable b is mutable with value 3    

// execute the script code passed as string. it computes new variable c based on values a and b.
// if c is greater 3 it prints a message to stdout.
// finally it returns the value of variable c.
auto const res = engine.ExecuteCode(    "const c := a + b\n"
                                        "if( c > 3 ) {\n"
                                        "    println( \"c is greater 3.\" )\n"
                                        "}\n"
                                        "c\n" 
                                    );
// print the result.
std::cout << "c is " << res.GetAsInteger() << std::endl;
```

The next example illustrates how to invoke TeaScript files stored on disk/storage.
```cpp
// std includes
#include <iostream>
#include <filesystem>

// TeaScript includes
#include "teascript/Engine.hpp"

// somewhere in the code...
// create a TeaScript default engine (e.g. in the main() function).
teascript::Engine  engine;

// and execute the script file.
auto const res = engine.ExecuteScript( std::filesystem::path( "/path/to/some/script.tea" ) );

// print the result...
std::cout << "result: " << res.PrintValue() << std::endl;
```

The next example shows how to use a C++ callback function from the script
```cpp
// TeaScript includes
#include "teascript/Engine.hpp"

// this is our simple callback function which we will call from TeaScript code.
// The callback function signature is always ValueObject (*)( Context & )
// We want to compute the square of the passed parameter.
teascript::ValueObject calc_square( teascript::Context &rContext )
{
    if( rContext.CurrentParamCount() != 1 ) { // this check could be relaxed also...
        // in case of wrong parameter count, throw eval error with current source code location.
        throw teascript::exception::eval_error( rContext.GetCurrentSourceLocation(), "Calling calc_square: Wrong amount of parameters! Expecting 1.");
    }
    
    // get the operand for the calculation.
    auto const op = rContext.ConsumeParam();
    
    // calculate the square and return the result.
    return teascript::ValueObject( op.GetAsInteger() * op.GetAsInteger() );
}


// somewhere in the code...
// create a TeaScript default engine (e.g. in the main() function).
teascript::Engine  engine;

// register a function as a callback. can use arbitrary names.
// PRO TIPP: use a capturing lambda or std::bind to carry any user context with you.
engine.RegisterUserCallback( "squared", calc_square );

// execute the script which will call our function
auto const res = engine.ExecuteCode( "squared( 2 )" );

// print the result.
std::cout << "square is " << res.GetAsInteger() << std::endl;
```
The last example is a code snippet from [coroutine_demo.cpp](demo/coroutine_demo.cpp) and shows one of the coroutine like usage possibilities.
```cpp
#include "teascript/CoroutineScriptEngine.hpp"

// coroutine like TeaScript code
// calculate factorial starting at 1!
constexpr char factorial_code[] = R"_SCRIPT_(
def fac := 1
def n   := 2
repeat {
    yield fac
    fac := fac * n
    n   := n + 1
}
)_SCRIPT_";

// somewhere in the code...
// setup the Coroutine engine with the factorial calculation coroutine.
teascript::CoroutineScriptEngine  coro_engine( teascript::CoroutineScriptEngine::Build( factorial_code, teascript::eOptimize::O1, "factorial" ) );

// lets calculate some values and print them...
std::cout << "next factorial number: " << coro_engine() << std::endl;
std::cout << "next factorial number: " << coro_engine() << std::endl;
std::cout << "next factorial number: " << coro_engine() << std::endl;
std::cout << "next factorial number: " << coro_engine() << std::endl;
std::cout << "next factorial number: " << coro_engine() << std::endl;
```

## More C++ examples

More examples are in the [teascript_demo.cpp](demo/teascript_demo.cpp), [suspend_thread_demo.cpp](demo/suspend_thread_demo.cpp) and [coroutine_demo.cpp](demo/coroutine_demo.cpp) of this repo.

# Example TeaScript Code

**Hint:** Better syntax highlighting is on the TeaScript home page, in Notepad++ with the provided [SyntaxHighlighting.xml](TeaScript_SyntaxHighlighting_Notepad%2B%2B.xml), or via the [Pygments lexer](tools/syntax/README.md) (e.g. for rendering TeaScript code on web pages and in documentation).

```cpp
def    age  := 42u8   // mutable variable of type u8
const  year := 2022   // const variable of type i64 (i64 is the default for Numbers)

// output: Thomas is 42 years old and born in 1980.
println( "Thomas is %(age) years old and born in %(year - age)." )

// or use the string format feature (must link with libfmt for be available!)
// all formatting options of libfmt are possible except named arguments.
println( format( "Thomas is {} years old and born in {}.", age, year - age ) )


// result of a loop can be direct assigned to a variable. (can do this with any code blocks, like if, etc.)
// illustrating this by computing the gcd (greatest common divisor) with a loop and store the result directly in a variable:
def x1 := 48
def x2 := 18
def gcd := repeat {         // assign the result of the repeat loop
    if( x1 == x2 ) {
        stop with x1        // the result of the loop
    } else if( x1 > x2 ) {
        x1 := x1 - x2
    } else /* x2 > x1 */ {
        x2 := x2 - x1
    }
}

// gcd will be 6


// easy loop control - loops are addressable
def c := 10
repeat "this" {         // loop is named "this"
    repeat "that" {     // loop is named "that"
        c := c – 1
        if( c > 6 ) {
            loop "that" // loop to the head (start) of the inner loop (the "that"-loop)
        }
        stop "this"     // stop the outer loop (the "this"-loop) directly from within the inner loop with one statement!
    }
    // This code will never be reached!
    c := 0
}
   
// c will be 6 here.


// === Tuples and Named Tuples as C-like structs ===

def tup := (1,3,5,7)     // tuple with 4 elements
tup.0                    // 1    (or use tup[0] or _tuple_val( tup, 0 ))
tup.1                    // 3
// can append with the Uniform Definition Syntax (or use _tuple_append())
def tup.4 := 9
tup.4                    // 9
// and delete as well (or use _tuple_remove())
undef tup.0              // now all remaining elements are down one index
tup.0                    // 3 now
tup.1 := 6               // 6 now    (or use tup[1] := 6 or _tuple_set( tup, 1, 6 ))

// types can be mixed (and nested)
def mixed_tup := (true, "Peter", 3.123, 0xffffu64, ("nested", 123u8))
mixed_tup.1              // "Peter"
mixed_tup[4][1]          // 123

// easy iterating over all tuple elements
forall( idx in mixed_tup ) {
    println( mixed_tup[ idx ] )
}


// -- NAMED TUPLES as C-like structs --

// most easy with the Uniform Definition Syntax
// (have a look at the battery of utility functions for more possibilities!)
def root := _tuple_create()           // start with empty tuple
def root.name  := "Peter"             // add element "name" with value "Peter"
def root.email := "peter@mail.com"    // add element "email"
def root.birth := _tuple_create()     // sub tuple
def root.birth.year  := 1980          // add element "year" to tuple "birth" with value 1980
def root.birth.month := 10            // add element "month" to tuple "birth"
def root.birth.day   := 27            // add element "day" to tuple "birth"

// PRO TIP: use a factory function for act as a constructor for same Named Tuple structures.

root.name       // "Peter"
root.1          // "peter@mail.com" (access by index still possible)
root.birth      // (1980, 10, 27)
root.birth.day  // 27
// alternatives:
root[0]         // "Peter"   (of course the Number could be a variable here)
root["name"]    // "Peter"   (of course the string could be a variable here)
root."name"     // "Peter"
// access way can be changed for each level, e.g.:
root["birth"].0 // 1980   (or root[2]."year", ... )

// There are more features and possibilities available for Tuples / Named Tuples
// which can be found in the various release blog posts (especially version 0.10.0 / 0.11.0) and documentation pages.

// === Lambdas and higher order functions:

// classical way to define a function.
func call( f, arg )
{
    f( arg ) // calling f. f must be sth. callable, e.g., a function
    // NOTE: return value of f will be implicit returned.
}

def squared := func ( x ) { x * x } // This is the Uniform Definition Syntax for define functions.

call( squared, 3 )  // passing function as parameter. result: 9

call( func (z) { z + z }, 3 ) // passing lambda as parameter. result: 6
```
## More TeaScript code examples

More impressive **highlights** on:<br>
https://teascript.run-by-ai.cloud/teascript/overview-and-highlights/<br>
and in the provided example files in the demo directory:<br> 
[demo](demo/) <br>
as well as in the collection of release blog posts which are also introducing the new language and library features:<br>
[Release blog posts](https://teascript.run-by-ai.cloud/teascript/downloads/#all_release_articles)


# Supported compiler (tested with)

Visual Studio 2022 (17.2 or newer)<br><br>
Depending of the code size it might be required to add the /bigobj flag to the additional settings.<br>
For details see on [StackOverflow](https://stackoverflow.com/questions/15110580/penalty-of-the-msvs-compiler-flag-bigobj)
- Visual Studio 2019 also works (starting from 16.11.14)

g++ 11.3
- Use g++ 13 for all linux specific known issues are solved (see Known_Issues.txt)

clang 14 (with libstdc++ or libc++)
- There are clang and/or libc++ specific known issues (see Known_Issues.txt)

Newer compilers should work in general.<br>
All compilers are compiling in **C++20** and for **x86_64**.<br>
<br>
**Warning free** on Visual Studio for Level 4 and gcc/clang for -Wall

# Dependencies

**None** -- for fully C++20 supporting compilers / C++ standard libraries.

**Libfmt (as header only)** -- for gcc 11 / clang 14 (tested with **libfmt 12.1.0**, **libfmt 11.1.4**, **libfmt 11.0.2**, **libfmt 10.2.1** and **libfmt 10.1.1**)<br>
- Libfmt can be downloaded here https://fmt.dev/latest/index.html <br>
You only need to set the include path in your project(s) / for compilation. Detection is then done automatically.

HINT: For Windows with C++20 it is also recommended to use libfmt for the best possible Unicode support for print to stdout.

## Optional Features

**Web Preview** - In order to enable the Web Preview module the following steps have to be done:<br>
1.) Add include <TeaScriptRoot>/modules/include/<br>
2.) Add include to the Boost Library. *(You don’t need to compile Boost, TeaScript is using only header only libs from there)*<br>
3.) Add modules/WebPreview.cpp to your project compilation.<br>
4.) (Optional) If you want the default Engine loads the WebPreview module set the define TEASCRIPT_ENGINE_USE_WEB_PREVIEW to 1.<br>

**TOML Support** - for the integrated TOML Support you need the toml++ Library. (tested with **3.4.0**) <br>
You can find the toml++ library here: https://github.com/marzer/tomlplusplus <br>
You only need to set the include path in your project(s) / for compilation. Detection is then done automatically. <br>
See include/teascript/TomlSupport.hpp for some more details.

**Color and Format String Support** - for colorful output and the format string feature you need the libfmt library.<br>
See Libfmt section above.

**JsonAdapter** - You can change the Json library which is used by TeaScript to one of nlohmann::json, RapidJson or Boost.Json.
Per default PicoJson is used and is enabled by default.<br>
For use a different adapter you must do the following steps:<br>
1.) Add include to <TeaScriptRoot>/extensions/include/.<br>
2.) Add the corresponding JsonAdapter.cpp to your project, e.g., extenstions/JsonAdapterNlohmann.cpp<br>
3.) Add include for the json library of use, e.g., <rootpath>/nlohmann_3.11.3/single_inlude/<br>
4.) Set the define TEASCRIPT_JSON_FLAVOR to the desired Json flavor, e.g., TEASCRIPT_JSON_NLOHMANN<br>

**BSON Support** - Currently BSON support is only available if the used JsonAdapter is nlohmann::json (see above how to change).

**Reflection of C++ structs** - for the reflection extension you need the reflect-cpp library. (tested with **0.23.0** and **0.25.0**) <br>
You can find the reflect-cpp library here: https://github.com/getml/reflect-cpp <br>
1.) Add include to &lt;TeaScriptRoot&gt;/extensions/include/.<br>
2.) Add the 'include' directory of reflect-cpp to your include paths. Detection is then done automatically.<br>
3.) Either add the 'src' directory of reflect-cpp to your include paths and add extensions/source/Reflection.cpp to your project, or link against a compiled reflect-cpp library.<br>
See extensions/include/teascript/ext/Reflection.hpp and [reflectcpp_demo.cpp](demo/reflectcpp_demo.cpp) for the detailed usage instruction.

# Building the demo app

**Windows:** Use the provided VS-project or the settings in compile.props.
If you make a new project, you only need to add the files teascript_demo.cpp, suspend_thread_demo.cpp and coroutine_demo.cpp and
set the include path to /include/

**Linux:** Use the compile_gcc.sh or compile_clang.sh with prior updated include path to libfmt.

**Other:** Try the way described for Linux. Maybe it will work.

You can test the demo app by invoking it via the provided gcd.tea:<br>
Windows:<br>
`./teascript_demo.exe gcd.tea 18 42`

Linux:<br>
`./teascript_demo gcd.tea 18 42`

If you see **6** as the result everything is functional.

## Opt-out header only usage

The TeaScript C++ Library will be compiled as a header only library per default.
For save includes and compile time it is possible to opt-out header only compilation.

Please, read the instruction in the related release blog post here:
https://teascript.run-by-ai.cloud/blog/release-of-teascript-0-14-0/#opt-out_header_only_usage

# API stability

TeaScript is pre-mature and many things will probably change in some new release.<br>
However, the public methods of the `teascript::Engine` class as well as the public getters of the `teascript::ValueObject` class are considered stable (if not otherwise documented in the code).<br> 
This means that I will try to ensure backward compatibility if possible or provide a smooth transition - except if major issues are detected or at very rare circumstances.<br>
This also counts for the headers version.h / Exception.hpp / SourceLocation.hpp.<br>
All other classes / structures / types (including all its methods and members), and free functions are considered unstable and may change often or might be even removed entirely.

Methods / Functions marked with 
- **DEPRECATED**: Try to migrate to the new available way as soon as possible. This method will be removed within some next (pre-)release.
- **INTERNAL**: Don't use these methods. They are reserved for internal usage and may render your program unstable / unusable. You cannot rely on the functionality / behavior / existence.
- **EXPERIMENTAL**: This is a new functionality / technique and might be changed/modified after some feedback from practical usage before it becomes stable (or it might be removed/created in a new way from scratch, if some issue raised up.)

## Can TeaScript be used for production already?

Yes, it can. I explain why and what is the best practice:

First, although the 1.0 release is not done yet, every release has 3 levels of quality assurance:

* UnitTests – on C++ as well as on TeaScript level (TeaScript files testing TeaScript features).
* Functional tests with scripts.
* Manual testing.

This ensures a high level of quality already.

Second, the TeaScript syntax and language features which are present already will stay compatible and are covered by the tests mentioned above. In new versions new syntax and new language features will be added, but old written scripts will still be functional in 99% of the cases (only if the script used some quirks or rely on broken functionality or if really big issues are addressed, this backward compatibility might not be hold.)

Third, usage of the high-level C++ API only. This API will stay backward compatible or a soft migration will be provided – except if major issues are detected or at very rare circumstances.
The high-level API consists of the classes teascript::Engine / teascript::EngineBase, all public getters in teascript::ValueObject as well as everything in Exception.hpp / SourceLocation.hpp and version.h (except if otherwise noted).

# License
TeaScript is 100% Open Source and Free Software and the **C++ Library** is licensed under the Mozilla Public License 2.0.<br>

The Mozilla Public License can be read here https://www.mozilla.org/en-US/MPL/2.0/ <br>

This license has the following advantages for TeaScript and for its users:<br>

- it can be linked statically (if all conditions are fulfilled).
- it is explicit compatible with AGPL, GPL and LGPL.
- it is compatible with Apache, MIT, BSD, Boost licenses (and others).
- Larger works (means Applications using TeaScript) can be distributed closed source (or under a compatible license) as long as the conditions are fulfilled.
- For the upcoming module system it means that a new first- or third-party module for TeaScript may use any compatible license like MPL-2.0, (A)GPL, MIT, Apache and so on.
<br>
Many questions regarding the MPL are also answered in the official FAQ:<br>
https://www.mozilla.org/en-US/MPL/2.0/FAQ/<br>
<br>
If you have further questions regarding the license don’t hesitate to contact me.

# Disclaimer
This software is provided “as-is” without any express or implied warranty. In no event shall the author be held liable for any damages arising from the use of this software.

See also the included COPYRIGHT.TXT and LICENSE.TXT for license ifnormation, usage conditions and permissions.

This software is a pre-release.
The behavior, API/ABI, command line arguments, contents of the package, usage conditions + permissions and any other aspects of the software and the package may change in a non backwards compatible or a non upgradeable way without prior notice with any new (pre-)release.

# Support my work
If you want to support my work, especially to further develop TeaScript and to run its website, you can do this by a donation of your choice via Paypal:

https://paypal.me/FlorianThake

The donation will be for covering the monthly and yearly costs as well as for free personal use. All donations will help me to put more time and effort into TeaScript and its webpage. Thank you very much! 🙂

# Copyright
Copyright (C) 2026 Florian Thake <contact |at| tea-age.solutions>.

This file:
Copyright (C) 2026 Florian Thake. All rights reserved.
