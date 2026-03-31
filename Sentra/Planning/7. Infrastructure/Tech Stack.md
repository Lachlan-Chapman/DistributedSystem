C++23 + CMake w/ (Clang>=16 + GCC>=13)
the modern features of chrono and std::variant are going to be useful. Its also now the standard for industry. 23 has massively shifted the legacy paradigms of cpp IE supporting cleaner error handling.

Cmake over my regular custom python build is to shared code across multiple separate binaries WITH external dependencies is where cmake will shine. There's less friction once all setup. Is a little different to get used too but it beats make files, its quick and a common standard

Clang over GCC for its better error messaging. The clang tooling gives far better static analysis in vscode which we will happily take. Supports the full suite of c++23 and people say it works better with templates and concepts which i use. Then using GCC for its mature optimiser. Also GCC as a secondary compiler to test against in big build milestones