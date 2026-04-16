# GenomicStreamEngine Documentation

This directory contains the interactive technical documentation for the GenomicStreamEngine project.

## Files

- `index.html` - Main interactive documentation with Mermaid diagrams
- `mermaid-height-util.js` - JavaScript utility for diagram scaling and tab management
- `README.md` - This file

## Opening the Documentation

### Method 1: Direct File Access
Open `index.html` directly in your web browser:
```
file:///path/to/genomic_stream_engine/docs/index.html
```

**Note:** This requires an internet connection to load the Mermaid library from CDN.

### Method 2: Local Server (Recommended)
For the best experience, serve the files with a local web server:

```bash
# Using Python 3
cd docs
python -m http.server 8000

# Using Python 2
cd docs
python -m SimpleHTTPServer 8000

# Using Node.js http-server
npx http-server docs -p 8000
```

Then navigate to: `http://localhost:8000`

## Features

The documentation includes:

- **Interactive Tabs**: Navigate between different sections (Overview, Architecture, API, Performance, Build System, Deployment)
- **Mermaid Diagrams**: Visual representations of system architecture, data flows, and processes
- **Diagram Scaling**: Zoom in/out controls for each diagram (50% - 200%)
- **Responsive Design**: Works on desktop and mobile devices
- **Modern UI**: Gradient backgrounds, smooth animations, and clean typography

## Sections

1. **Overview** - High-level system architecture and key features
2. **Architecture** - Component interactions and sequence diagrams
3. **API** - FFI interface reference and function documentation
4. **Performance** - Optimization techniques and performance metrics
5. **Build System** - CMake/Cargo build pipeline and component details
6. **Deployment** - Build and deployment instructions

## Browser Requirements

- Modern browser with ES6 support (Chrome, Firefox, Safari, Edge)
- Internet connection (for loading Mermaid from CDN)
- JavaScript enabled

## Customization

To modify the documentation:

1. Edit `index.html` to change content, diagrams, or styling
2. Edit `mermaid-height-util.js` to adjust scaling behavior or tab logic
3. Mermaid diagrams use the Mermaid syntax - see https://mermaid.js.org/ for reference

## Color Scheme

The documentation uses the following color scheme:

- Primary gradient: `#667eea` to `#764ba2`
- Success: `#28a745` (green)
- Warning: `#ffc107` (yellow)
- Error/Critical: `#dc3545` (red)
- Auxiliary: `#6c757d` (gray)

## Troubleshooting

### Diagrams not rendering
- Ensure you have an internet connection (Mermaid loads from CDN)
- Check browser console for JavaScript errors
- Try using a local web server instead of `file://` protocol

### Scaling controls not working
- Ensure `mermaid-height-util.js` is loaded correctly
- Check browser console for JavaScript errors
- Verify the diagram has finished rendering before using controls

### Mobile display issues
- The documentation is responsive and should work on mobile devices
- Use horizontal scrolling for tabs on small screens
- Scaling controls are sticky and remain visible on mobile

## License

This documentation is part of the GenomicStreamEngine project. See the main project license for details.
