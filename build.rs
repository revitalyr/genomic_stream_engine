use cmake::Config;
use std::env;
use std::path::PathBuf;

fn main() {
    let dst = Config::new("cpp_plugins")
        .define("CMAKE_CXX_STANDARD", "23")
        .build();

    println!("cargo:rustc-link-search=native={}/build", dst.display());
    println!("cargo:rustc-link-lib=static=genomic_engine");
    println!("cargo:rerun-if-changed=cpp_plugins/include");
    println!("cargo:rerun-if-changed=cpp_plugins/src");
}
