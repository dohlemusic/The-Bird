Import("env")

# Include the toolchain's system include paths (libstdc++, newlib) in
# compile_commands.json so clangd can find <vector>, <cstddef>, etc.
env.Replace(COMPILATIONDB_INCLUDE_TOOLCHAIN=True)
