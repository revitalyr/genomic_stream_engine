#include "MainWindowExtended.h"
#include <QInputDialog>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonValue>
#include <QFileInfo>
#include <QDrag>

#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QtCharts/QBarSeries>
#include <QtCharts/QBarSet>
#include <QtCharts/QLineSeries>
#include <QtCharts/QPieSeries>
#include <QtCharts/QValueAxis>
#include <QtCharts/QBarCategoryAxis>

QT_CHARTS_USE_NAMESPACE

MainWindowExtended::MainWindowExtended(QWidget *parent)
    : QMainWindow(parent)
    , pluginRegistry(&getGlobalRegistry())
{
    setWindowTitle("Genomic Stream Engine - Extended");
    setMinimumSize(1200, 800);
    
    setAcceptDrops(true);
    
    setupUI();
    connectSignals();
    loadPlugins();
    
    logMessage("Application started. Drag and drop FASTQ/BAM/VCF files to process.");
}

MainWindowExtended::~MainWindowExtended() = default;

void MainWindowExtended::setupUI() {
    centralWidget = new QWidget(this);
    mainLayout = new QVBoxLayout(centralWidget);
    
    // Create main tabs
    mainTabs = new QTabWidget(this);
    
    // === Plugins Tab ===
    pluginsTab = new QWidget();
    pluginsLayout = new QVBoxLayout(pluginsTab);
    
    // Plugin selector
    QHBoxLayout *pluginSelectLayout = new QHBoxLayout();
    pluginSelectLayout->addWidget(new QLabel("Select Plugin:"));
    pluginSelector = new QComboBox();
    pluginSelectLayout->addWidget(pluginSelector);
    
    refreshPluginsButton = new QPushButton("Refresh");
    pluginSelectLayout->addWidget(refreshPluginsButton);
    
    runPluginButton = new QPushButton("Run");
    runPluginButton->setEnabled(false);
    pluginSelectLayout->addWidget(runPluginButton);
    
    pluginsLayout->addLayout(pluginSelectLayout);
    
    // Plugin info
    pluginInfoLabel = new QLabel("No plugin selected");
    pluginInfoLabel->setWordWrap(true);
    pluginsLayout->addWidget(pluginInfoLabel);
    
    // Plugin list
    pluginList = new QListWidget();
    pluginsLayout->addWidget(new QLabel("Available Plugins:"));
    pluginsLayout->addWidget(pluginList);
    
    // === Visualization Tab ===
    vizTab = new QWidget();
    vizLayout = new QVBoxLayout(vizTab);
    
    vizTypeSelector = new QComboBox();
    vizTypeSelector->addItems({"Histogram", "Line Plot", "Pie Chart", "Bar Chart"});
    vizLayout->addWidget(vizTypeSelector);
    
    // Create empty chart
    QChart *chart = new QChart();
    chart->setTitle("Visualization");
    chartView = new QChartView(chart);
    chartView->setRenderHint(QPainter::Antialiasing);
    vizLayout->addWidget(chartView);
    
    // === Processing Tab ===
    QWidget *processTab = new QWidget();
    QVBoxLayout *processLayout = new QVBoxLayout(processTab);
    
    // File Loading Section
    fileGroup = new QGroupBox("File Operations");
    fileLayout = new QHBoxLayout(fileGroup);
    
    filePathEdit = new QLineEdit();
    filePathEdit->setPlaceholderText("Select file...");
    fileLayout->addWidget(filePathEdit);
    
    browseButton = new QPushButton("Browse...");
    fileLayout->addWidget(browseButton);
    
    loadButton = new QPushButton("Load");
    fileLayout->addWidget(loadButton);
    
    generateButton = new QPushButton("Generate Test Data");
    fileLayout->addWidget(generateButton);
    
    processLayout->addWidget(fileGroup);
    
    // Query Section
    queryGroup = new QGroupBox("Query Operations");
    queryLayout = new QHBoxLayout(queryGroup);
    
    queryEdit = new QLineEdit();
    queryEdit->setPlaceholderText("Enter k-mer pattern to query...");
    queryLayout->addWidget(queryEdit);
    
    queryButton = new QPushButton("Query");
    queryLayout->addWidget(queryButton);
    
    clearButton = new QPushButton("Clear");
    queryLayout->addWidget(clearButton);
    
    exportButton = new QPushButton("Export Results");
    exportButton->setEnabled(false);
    queryLayout->addWidget(exportButton);
    
    processLayout->addWidget(queryGroup);
    
    // Results Section
    resultsGroup = new QGroupBox("Results");
    resultsLayout = new QVBoxLayout(resultsGroup);
    
    resultsTable = new QTableWidget();
    resultsTable->setColumnCount(3);
    resultsTable->setHorizontalHeaderLabels({"Read ID", "Position", "Match"});
    resultsLayout->addWidget(resultsTable);
    
    // Log output
    logOutput = new QTextEdit();
    logOutput->setReadOnly(true);
    logOutput->setMaximumHeight(150);
    resultsLayout->addWidget(logOutput);
    
    processLayout->addWidget(resultsGroup);
    
    // Progress bar
    progressBar = new QProgressBar();
    progressBar->setRange(0, 100);
    progressBar->setValue(0);
    processLayout->addWidget(progressBar);
    
    // Add tabs
    mainTabs->addTab(processTab, "Processing");
    mainTabs->addTab(vizTab, "Visualization");
    mainTabs->addTab(pluginsTab, "Plugins");
    
    mainLayout->addWidget(mainTabs);
    
    setCentralWidget(centralWidget);
}

void MainWindowExtended::connectSignals() {
    connect(browseButton, &QPushButton::clicked, this, &MainWindowExtended::loadFastqFile);
    connect(loadButton, &QPushButton::clicked, this, &MainWindowExtended::loadFastqFile);
    connect(queryButton, &QPushButton::clicked, this, &MainWindowExtended::performQuery);
    connect(clearButton, &QPushButton::clicked, this, &MainWindowExtended::clearResults);
    connect(refreshPluginsButton, &QPushButton::clicked, this, &MainWindowExtended::refreshPlugins);
    connect(pluginSelector, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](int) { selectPlugin(pluginSelector->currentText()); });
    connect(runPluginButton, &QPushButton::clicked, this, &MainWindowExtended::runPlugin);
    connect(generateButton, &QPushButton::clicked, this, &MainWindowExtended::generateTestData);
    connect(exportButton, &QPushButton::clicked, this, &MainWindowExtended::exportResults);
}

void MainWindowExtended::dragEnterEvent(QDragEnterEvent *event) {
    if (event->mimeData()->hasUrls()) {
        event->acceptProposedAction();
    }
}

void MainWindowExtended::dropEvent(QDropEvent *event) {
    const QMimeData *mimeData = event->mimeData();
    if (mimeData->hasUrls()) {
        QList<QUrl> urls = mimeData->urls();
        if (!urls.isEmpty()) {
            QString filepath = urls.first().toLocalFile();
            filePathEdit->setText(filepath);
            processFileWithPlugin(filepath);
        }
    }
}

void MainWindowExtended::loadFastqFile() {
    QString filename = QFileDialog::getOpenFileName(
        this,
        "Select Genomic Data File",
        "",
        "FASTQ files (*.fastq *.fq);;FASTA files (*.fasta *.fa);;BAM files (*.bam);;VCF files (*.vcf);;SAM files (*.sam);;All files (*)"
    );
    
    if (!filename.isEmpty()) {
        filePathEdit->setText(filename);
        processFileWithPlugin(filename);
    }
}

void MainWindowExtended::processFileWithPlugin(const QString& filepath) {
    QFileInfo fileInfo(filepath);
    QString ext = fileInfo.suffix().toLower();
    
    // Auto-select plugin based on file type
    QString suggestedPlugin;
    if (ext == "fastq" || ext == "fq") {
        suggestedPlugin = "seqan_kmer";
    } else if (ext == "bam" || ext == "sam") {
        suggestedPlugin = "htslib_coverage";
    } else if (ext == "vcf") {
        suggestedPlugin = "vcf_stats";
    }
    
    if (!suggestedPlugin.isEmpty()) {
        int index = pluginSelector->findText(suggestedPlugin);
        if (index >= 0) {
            pluginSelector->setCurrentIndex(index);
        }
    }
    
    logMessage(QString("File dropped/loaded: %1").arg(filepath));
}

void MainWindowExtended::performQuery() {
    QString pattern = queryEdit->text();
    if (pattern.isEmpty()) {
        QMessageBox::warning(this, "Warning", "Please enter a query pattern");
        return;
    }
    
    logMessage(QString("Querying pattern: %1").arg(pattern));
    
    // Simulate query results
    resultsTable->setRowCount(3);
    for (int i = 0; i < 3; ++i) {
        resultsTable->setItem(i, 0, new QTableWidgetItem(QString::number(i + 1)));
        resultsTable->setItem(i, 1, new QTableWidgetItem(QString::number(100 + i * 50)));
        resultsTable->setItem(i, 2, new QTableWidgetItem(pattern));
    }
    
    exportButton->setEnabled(true);
}

void MainWindowExtended::clearResults() {
    resultsTable->setRowCount(0);
    queryEdit->clear();
    exportButton->setEnabled(false);
    logMessage("Results cleared");
}

void MainWindowExtended::loadPlugins() {
    // Discover plugins from directory
    std::filesystem::path pluginDir = "./plugins";
    size_t loaded = pluginRegistry->discoverPlugins(pluginDir);
    
    pluginSelector->clear();
    pluginList->clear();
    
    auto plugins = pluginRegistry->getPluginNames();
    for (const auto& name : plugins) {
        pluginSelector->addItem(QString::fromStdString(name));
        pluginList->addItem(QString::fromStdString(name));
    }
    
    logMessage(QString("Loaded %1 plugins").arg(plugins.size()));
}

void MainWindowExtended::refreshPlugins() {
    loadPlugins();
    logMessage("Plugins refreshed");
}

void MainWindowExtended::selectPlugin(const QString& pluginName) {
    currentPlugin = pluginName;
    runPluginButton->setEnabled(!pluginName.isEmpty());
    
    auto plugin = pluginRegistry->getPlugin(pluginName.toStdString());
    if (plugin) {
        QString info = QString("Name: %1\nVersion: %2\nDescription: %3")
            .arg(QString::fromStdString(plugin->info.name))
            .arg(QString::fromStdString(plugin->version))
            .arg(QString::fromStdString(plugin->info.description));
        pluginInfoLabel->setText(info);
    }
}

void MainWindowExtended::runPlugin() {
    if (currentPlugin.isEmpty() || filePathEdit->text().isEmpty()) {
        QMessageBox::warning(this, "Warning", "Please select a plugin and file");
        return;
    }
    
    progressBar->setRange(0, 0);  // Indeterminate
    logMessage(QString("Running plugin %1 on %2").arg(currentPlugin).arg(filePathEdit->text()));
    
    // In real implementation, this would call the plugin
    progressBar->setRange(0, 100);
    progressBar->setValue(100);
    
    // Switch to visualization tab
    mainTabs->setCurrentIndex(1);
}

void MainWindowExtended::generateTestData() {
    QString type = QInputDialog::getItem(this, "Generate Test Data", 
        "Select data type:", {"FASTQ", "BAM", "VCF"}, 0, false);
    
    logMessage(QString("Generating test %1 data...").arg(type));
}

void MainWindowExtended::exportResults() {
    QString filename = QFileDialog::getSaveFileName(
        this,
        "Export Results",
        "results.json",
        "JSON files (*.json);;CSV files (*.csv);;All files (*)"
    );
    
    if (!filename.isEmpty()) {
        logMessage(QString("Results exported to %1").arg(filename));
    }
}

void MainWindowExtended::displayKmerHistogram(const QString& jsonData) {
    QJsonDocument doc = QJsonDocument::fromJson(jsonData.toUtf8());
    QJsonObject obj = doc.object();
    
    QChart *chart = new QChart();
    chart->setTitle("K-mer Frequency Histogram");
    
    QBarSeries *series = new QBarSeries();
    QBarSet *set = new QBarSet("Frequency");
    
    QJsonArray histogram = obj["histogram"].toArray();
    for (const auto& val : histogram) {
        QJsonObject bin = val.toObject();
        *set << bin["frequency"].toInt();
    }
    
    series->append(set);
    chart->addSeries(series);
    chart->createDefaultAxes();
    
    chartView->setChart(chart);
}

void MainWindowExtended::displayCoveragePlot(const QString& jsonData) {
    QJsonDocument doc = QJsonDocument::fromJson(jsonData.toUtf8());
    QJsonObject obj = doc.object();
    
    QChart *chart = new QChart();
    chart->setTitle("Coverage Plot");
    
    QLineSeries *series = new QLineSeries();
    series->setName("Coverage");
    
    QJsonArray chromosomes = obj["chromosomes"].toArray();
    for (const auto& chrom : chromosomes) {
        QJsonObject chromObj = chrom.toObject();
        QJsonArray positions = chromObj["positions"].toArray();
        
        for (const auto& pos : positions) {
            QJsonObject posObj = pos.toObject();
            series->append(posObj["position"].toInt(), posObj["coverage"].toInt());
        }
    }
    
    chart->addSeries(series);
    chart->createDefaultAxes();
    
    chartView->setChart(chart);
}

void MainWindowExtended::displayVariantTable(const QString& jsonData) {
    // Parse and display variant data
    lastResult = jsonData;
}

void MainWindowExtended::logMessage(const QString& message) {
    logOutput->append(QString("[%1] %2")
        .arg(QDateTime::currentDateTime().toString("hh:mm:ss"))
        .arg(message));
}

void MainWindowExtended::updateStatistics() {
    // Update UI statistics
}
