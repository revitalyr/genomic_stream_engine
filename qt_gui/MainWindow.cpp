#include "MainWindow.h"
#include <QHeaderView>
#include <QTableWidgetItem>
#include <iostream>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), engine(nullptr), engineInitialized(false) {

    try {
        setupUI();
        connectSignals();

        // Initialize engine with k-mer size 5
        engine = new GenomicEngine(5);
        if (engine) {
            engineInitialized = true;
            logOutput->append("✓ Engine initialized successfully with k=5");
        } else {
            logOutput->append("✗ Failed to initialize engine");
        }
    } catch (const std::exception& e) {
        std::cerr << "MainWindow constructor exception: " << e.what() << std::endl;
        if (logOutput) {
            logOutput->append(QString("✗ Exception in constructor: %1").arg(e.what()));
        }
    } catch (...) {
        std::cerr << "MainWindow constructor unknown exception" << std::endl;
        if (logOutput) {
            logOutput->append("✗ Unknown exception in constructor");
        }
    }
}

MainWindow::~MainWindow() {
    delete engine;
}

void MainWindow::setupUI() {
    centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);
    
    mainLayout = new QVBoxLayout(centralWidget);
    
    // File Loading Section
    fileGroup = new QGroupBox("FASTQ File", this);
    fileLayout = new QHBoxLayout(fileGroup);

    filePathEdit = new QLineEdit(this);
    filePathEdit->setPlaceholderText("Path to FASTQ file (e.g., sample.fastq)");
    filePathEdit->setText("sample.fastq");
    filePathEdit->setToolTip("Enter the path to your FASTQ file containing genomic sequences");

    browseButton = new QPushButton("Browse...", this);
    browseButton->setToolTip("Open file dialog to select a FASTQ file");
    loadButton = new QPushButton("Load", this);
    loadButton->setEnabled(true);
    loadButton->setToolTip("Load the FASTQ file and build the k-mer index");
    
    fileLayout->addWidget(filePathEdit);
    fileLayout->addWidget(browseButton);
    fileLayout->addWidget(loadButton);
    
    // Statistics Section
    statsGroup = new QGroupBox("Statistics", this);
    statsLayout = new QHBoxLayout(statsGroup);
    
    readsCountLabel = new QLabel("Reads: 0", this);
    indexSizeLabel = new QLabel("Index Size: 0", this);
    
    statsLayout->addWidget(readsCountLabel);
    statsLayout->addWidget(indexSizeLabel);
    statsLayout->addStretch();
    
    // Query Section
    queryGroup = new QGroupBox("Query", this);
    queryLayout = new QHBoxLayout(queryGroup);

    queryEdit = new QLineEdit(this);
    queryEdit->setPlaceholderText("Enter DNA pattern (e.g., ACTGT, GATC, ATCGA)");
    queryEdit->setToolTip("Enter a DNA sequence pattern to search for in the loaded data (5 characters for k=5)");

    queryButton = new QPushButton("Search", this);
    queryButton->setEnabled(false);
    queryButton->setToolTip("Search for the pattern in the indexed data");

    clearButton = new QPushButton("Clear Results", this);
    clearButton->setToolTip("Clear the results table and log output");
    
    queryLayout->addWidget(queryEdit);
    queryLayout->addWidget(queryButton);
    queryLayout->addWidget(clearButton);
    
    // Results Section
    resultsGroup = new QGroupBox("Results", this);
    resultsLayout = new QVBoxLayout(resultsGroup);
    
    resultsTable = new QTableWidget(this);
    resultsTable->setColumnCount(3);
    resultsTable->setHorizontalHeaderLabels({"Pattern", "Read ID", "Position"});
    resultsTable->horizontalHeader()->setStretchLastSection(true);
    resultsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    resultsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    resultsTable->setAlternatingRowColors(true);
    
    logOutput = new QTextEdit(this);
    logOutput->setMaximumHeight(150);
    logOutput->setReadOnly(true);
    logOutput->setPlaceholderText("Log output...");

    // Add initial help message
    logOutput->append("<b>Welcome to GenomicStreamEngine Qt GUI</b>");
    logOutput->append("");
    logOutput->append("<b>How to use:</b>");
    logOutput->append("1. Select a FASTQ file (default: sample.fastq)");
    logOutput->append("2. Click 'Load' to build the k-mer index");
    logOutput->append("3. Enter a DNA pattern (e.g., ACTGT, GATC, ATCGA)");
    logOutput->append("4. Click 'Search' to find matches");
    logOutput->append("");
    logOutput->append("<b>Note:</b> Patterns must be 5 characters for k=5");
    logOutput->append("");
    
    resultsLayout->addWidget(resultsTable);
    resultsLayout->addWidget(logOutput);
    
    // Progress Bar
    progressBar = new QProgressBar(this);
    progressBar->setVisible(false);
    
    // Add to main layout
    mainLayout->addWidget(fileGroup);
    mainLayout->addWidget(statsGroup);
    mainLayout->addWidget(queryGroup);
    mainLayout->addWidget(resultsGroup);
    mainLayout->addWidget(progressBar);
}

void MainWindow::connectSignals() {
    connect(browseButton, &QPushButton::clicked, this, &MainWindow::loadFastqFile);
    connect(loadButton, &QPushButton::clicked, this, [this]() {
        QString filename = filePathEdit->text();
        if (filename.isEmpty()) {
            QMessageBox::warning(this, "Warning", "Please select a FASTQ file first.");
            return;
        }
        
        if (!engineInitialized) {
            QMessageBox::critical(this, "Error", "Engine not initialized.");
            return;
        }
        
        progressBar->setVisible(true);
        progressBar->setValue(0);
        logOutput->append(QString("Loading FASTQ file: %1").arg(filename));
        
        try {
            engine->load_fastq(filename.toStdString());
            logOutput->append("✓ FASTQ file loaded successfully");
            updateStatistics();
            queryButton->setEnabled(true);
        } catch (const std::exception& e) {
            logOutput->append(QString("✗ Failed to load FASTQ file: %1").arg(e.what()));
            QMessageBox::critical(this, "Error", QString("Failed to load FASTQ file: %1").arg(e.what()));
        }
        
        progressBar->setVisible(false);
    });
    
    connect(queryButton, &QPushButton::clicked, this, &MainWindow::performQuery);
    connect(clearButton, &QPushButton::clicked, this, &MainWindow::clearResults);
}

void MainWindow::loadFastqFile() {
    QString filename = QFileDialog::getOpenFileName(
        this,
        "Select FASTQ File",
        "",
        "FASTQ Files (*.fastq *.fq);;All Files (*)"
    );
    
    if (!filename.isEmpty()) {
        filePathEdit->setText(filename);
    }
}

void MainWindow::performQuery() {
    QString pattern = queryEdit->text();
    
    if (pattern.isEmpty()) {
        QMessageBox::warning(this, "Warning", "Please enter a pattern to search.");
        return;
    }
    
    if (!engineInitialized) {
        QMessageBox::critical(this, "Error", "Engine not initialized.");
        return;
    }
    
    logOutput->append(QString("Searching for pattern: %1").arg(pattern));
    
    const auto* matches = engine->query(pattern.toStdString());
    
    if (!matches) {
        logOutput->append("No matches found");
        return;
    }
    
    logOutput->append(QString("Found %1 matches").arg(matches->size()));
    
    // Add results to table
    int currentRow = resultsTable->rowCount();
    resultsTable->setRowCount(currentRow + matches->size());
    
    for (size_t i = 0; i < matches->size(); ++i) {
        const auto& match = (*matches)[i];
        
        QTableWidgetItem* patternItem = new QTableWidgetItem(pattern);
        QTableWidgetItem* readIdItem = new QTableWidgetItem(QString::number(match.read_id));
        QTableWidgetItem* positionItem = new QTableWidgetItem(QString::number(match.position));
        
        resultsTable->setItem(currentRow + i, 0, patternItem);
        resultsTable->setItem(currentRow + i, 1, readIdItem);
        resultsTable->setItem(currentRow + i, 2, positionItem);
    }
    
    resultsTable->resizeColumnsToContents();
}

void MainWindow::clearResults() {
    resultsTable->setRowCount(0);
    logOutput->clear();
    logOutput->append("Results cleared");
}

void MainWindow::updateStatistics() {
    if (engineInitialized) {
        readsCountLabel->setText(QString("Reads: %1").arg(engine->get_read_count()));
        indexSizeLabel->setText(QString("Index Size: %1").arg(engine->get_index_size()));
    }
}
