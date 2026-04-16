// Integration tests for GenomicStreamEngine
// These tests require the C++ library to be built first

#[cfg(test)]
mod integration_tests {
    // Note: These tests require the C++ library to be built
    // They will fail if the library is not available
    
    #[test]
    fn test_sample_fastq_exists() {
        // Test that the sample FASTQ file exists
        assert!(std::path::Path::new("sample.fastq").exists());
    }
    
    #[test]
    fn test_sample_fastq_content() {
        // Test that the sample FASTQ file has expected content
        let content = std::fs::read_to_string("sample.fastq")
            .expect("Failed to read sample.fastq");
        
        assert!(content.contains("@read1"));
        assert!(content.contains("ACTGTTACGAT"));
        assert!(content.contains("@read2"));
        assert!(content.contains("TTTAAACCCGG"));
    }
    
    #[test]
    fn test_project_structure() {
        // Test that required directories exist
        assert!(std::path::Path::new("cpp_plugins").exists());
        assert!(std::path::Path::new("cpp_plugins/include").exists());
        assert!(std::path::Path::new("cpp_plugins/src").exists());
        assert!(std::path::Path::new("qt_gui").exists());
    }
    
    #[test]
    fn test_header_files_exist() {
        // Test that required header files exist
        assert!(std::path::Path::new("cpp_plugins/include/genomic_data.h").exists());
        assert!(std::path::Path::new("cpp_plugins/include/fastq_parser.h").exists());
        assert!(std::path::Path::new("cpp_plugins/include/kmer_index.h").exists());
        assert!(std::path::Path::new("cpp_plugins/include/genomic_engine.h").exists());
        assert!(std::path::Path::new("cpp_plugins/include/ffi_interface.h").exists());
    }
    
    #[test]
    fn test_source_files_exist() {
        // Test that required source files exist
        assert!(std::path::Path::new("cpp_plugins/src/fastq_parser.cpp").exists());
        assert!(std::path::Path::new("cpp_plugins/src/kmer_index.cpp").exists());
        assert!(std::path::Path::new("cpp_plugins/src/genomic_engine.cpp").exists());
        assert!(std::path::Path::new("cpp_plugins/src/ffi_interface.cpp").exists());
    }
    
    #[test]
    fn test_cmake_files_exist() {
        // Test that CMake files exist
        assert!(std::path::Path::new("cpp_plugins/CMakeLists.txt").exists());
        assert!(std::path::Path::new("qt_gui/CMakeLists.txt").exists());
        assert!(std::path::Path::new("cpp_tests/CMakeLists.txt").exists());
    }
    
    #[test]
    fn test_build_scripts_exist() {
        // Test that build scripts exist
        assert!(std::path::Path::new("build.bat").exists());
        assert!(std::path::Path::new("build.ps1").exists());
        assert!(std::path::Path::new("build_qt_gui.bat").exists());
        assert!(std::path::Path::new("build_qt_gui.ps1").exists());
    }
}
