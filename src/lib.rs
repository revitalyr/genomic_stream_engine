// Library crate for GenomicStreamEngine
// This allows tests to run without requiring C++ library to be built

pub fn project_version() -> &'static str {
    env!("CARGO_PKG_VERSION")
}

pub fn project_name() -> &'static str {
    env!("CARGO_PKG_NAME")
}
