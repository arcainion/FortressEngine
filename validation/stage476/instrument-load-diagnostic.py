# Diagnostic only; never qualifies production source.
import pathlib,sys
p=pathlib.Path(sys.argv[1])
s=p.read_text()
needle='void require(bool ok){if(!ok)throw std::runtime_error("invalid save");}'
assert s.count(needle)==1
s='#include <cstdio>\n'+s.replace(needle,needle+'\n#define require(...) do { if (!(__VA_ARGS__)) { std::fprintf(stderr,"LOAD_REQUIRE line=%d expr=%s\\n",__LINE__,#__VA_ARGS__); throw std::runtime_error("invalid save"); } } while(false)')
p.write_text(s)
