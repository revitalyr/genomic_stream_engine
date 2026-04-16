class MermaidHeightAdjuster {
    constructor() {
        this.scales = new Map();
        this.defaultScale = 100;
    }

    setupTabSwitching() {
        const tabs = document.querySelectorAll('.nav-tab');
        tabs.forEach(tab => {
            tab.addEventListener('click', (e) => {
                e.preventDefault();
                const targetId = tab.getAttribute('data-target');
                this.switchTab(targetId);
            });
        });
    }

    setupScaleControls() {
        document.addEventListener('click', (e) => {
            const scaleDelta = e.target.closest('[data-scale-delta]');
            const resetBtn = e.target.closest('[data-reset-scale]');
            
            if (scaleDelta) {
                const container = scaleDelta.closest('.diagram-container');
                const delta = parseInt(scaleDelta.getAttribute('data-scale-delta'));
                this.changeScale(container, delta);
            }
            
            if (resetBtn) {
                const container = resetBtn.closest('.diagram-container');
                this.resetScale(container);
            }
        });
    }

    switchTab(targetId) {
        // Hide all tabs
        document.querySelectorAll('.tab-content').forEach(content => {
            content.classList.remove('active');
        });
        
        // Deactivate all nav tabs
        document.querySelectorAll('.nav-tab').forEach(tab => {
            tab.classList.remove('active');
        });
        
        // Show target tab
        const targetContent = document.getElementById(targetId);
        targetContent.classList.add('active');
        
        // Activate target nav tab
        const targetTab = document.querySelector(`.nav-tab[data-target="${targetId}"]`);
        targetTab.classList.add('active');
        
        // Render Mermaid diagram after a short delay
        const diagramContainer = targetContent.querySelector('.diagram-container');
        if (diagramContainer) {
            setTimeout(() => {
                this.renderDiagram(diagramContainer);
            }, 100);
        }
    }

    async renderDiagram(container) {
        const diagramElement = container.querySelector('.mermaid');
        if (!diagramElement) return;

        const id = container.id;
        if (!this.scales.has(id)) {
            this.scales.set(id, this.defaultScale);
        }

        await mermaid.run({
            nodes: [diagramElement]
        });

        this.adjustDiagram(container);
        this.updateScaleDisplay(container);
    }

    adjustDiagram(container) {
        const svg = container.querySelector('svg');
        if (!svg) return;

        const bbox = svg.getBBox();
        const padding = 20;
        
        const width = bbox.width + padding * 2;
        const height = bbox.height + padding * 2;
        
        svg.style.width = `${width}px`;
        svg.style.height = `${height}px`;
        svg.setAttribute('width', width);
        svg.setAttribute('height', height);
        
        const id = container.id;
        const scale = this.scales.get(id) || this.defaultScale;
        svg.style.transform = `scale(${scale / 100})`;
        svg.style.transformOrigin = 'top left';
    }

    changeScale(container, delta) {
        const id = container.id;
        const currentScale = this.scales.get(id) || this.defaultScale;
        const newScale = Math.max(50, Math.min(200, currentScale + delta));
        
        this.scales.set(id, newScale);
        this.applyScale(container, newScale);
        this.updateScaleDisplay(container);
    }

    resetScale(container) {
        const id = container.id;
        this.scales.set(id, this.defaultScale);
        this.applyScale(container, this.defaultScale);
        this.updateScaleDisplay(container);
    }

    applyScale(container, scale) {
        const svg = container.querySelector('svg');
        if (!svg) return;
        
        svg.style.transform = `scale(${scale / 100})`;
    }

    updateScaleDisplay(container) {
        const scaleDisplay = container.querySelector('.scale-display');
        if (!scaleDisplay) return;
        
        const id = container.id;
        const scale = this.scales.get(id) || this.defaultScale;
        scaleDisplay.textContent = `${scale}%`;
    }

    init() {
        this.setupTabSwitching();
        this.setupScaleControls();
        
        // Render the first tab's diagram on load
        const firstTab = document.querySelector('.tab-content.active .diagram-container');
        if (firstTab) {
            setTimeout(() => {
                this.renderDiagram(firstTab);
            }, 100);
        }
    }
}

// Initialize when DOM is ready
if (document.readyState === 'loading') {
    document.addEventListener('DOMContentLoaded', () => {
        new MermaidHeightAdjuster().init();
    });
} else {
    new MermaidHeightAdjuster().init();
}
