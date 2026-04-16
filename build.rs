fn main() {
    // Link to the manually built C++ library (DLL)
    println!("cargo:rustc-link-search=native=cpp_plugins/build/build");
    println!("cargo:rustc-link-lib=dylib=genomic_engine");
    println!("cargo:rerun-if-changed=cpp_plugins/include");
    println!("cargo:rerun-if-changed=cpp_plugins/src");
    println!("cargo:rerun-if-changed=cpp_plugins/build/build/genomic_engine.dll");
}
