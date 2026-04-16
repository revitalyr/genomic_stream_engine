// Temporarily disabled C++ build to allow Rust tests to run
// use cmake::Config;

fn main() {
    // Skip C++ build for now - tests will be run separately
    // Only rebuild if C++ source changes
    println!("cargo:rerun-if-changed=cpp_plugins/include");
    println!("cargo:rerun-if-changed=cpp_plugins/src");
    
    // Don't link C++ library during tests
    // The actual application will need the C++ library built separately
}
