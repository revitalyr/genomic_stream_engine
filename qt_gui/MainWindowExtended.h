#pragma once

#include <QMainWindow>
#include <QPushButton>
#include <QTextEdit>
#include <QLineEdit>
#include <QLabel>
#include <QProgressBar>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QFileDialog>
#include <QMessageBox>
#include <QComboBox>
#include <QTabWidget>
#include <QListWidget>
#include <QSplitter>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QMimeData>
#include <QChartView>
#include <QChart>
#include <QBarSeries>
#include <QLineSeries>
#include <QPieSeries>
#include <QValueAxis>
#include <QCategoryAxis>

#include "plugin_api.h"
#include "plugin_registry.h"

using namespace genomic;

class MainWindowExtended : public QMainWindow {
    Q_OBJECT

public:
    MainWindowExtended(QWidget *parent = nullptr);
    ~MainWindowExtended();

protected:
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dropEvent(QDropEvent *event) override;

private slots:
    void loadFastqFile();
    void performQuery();
    void clearResults();
    void refreshPlugins();
    void selectPlugin(const QString& pluginName);
    void runPlugin();
    void generateTestData();
    void exportResults();

private:
    void setupUI();
    void connectSignals();
    void updateStatistics();
    void loadPlugins();
    void processFileWithPlugin(const QString& filepath);
    void displayKmerHistogram(const QString& jsonData);
    void displayCoveragePlot(const QString& jsonData);
    void displayVariantTable(const QString& jsonData);
    void logMessage(const QString& message);

    // UI Components
    QWidget *centralWidget;
    QVBoxLayout *mainLayout;
    
    // Tab widget
    QTabWidget *mainTabs;
    
    // Plugins Tab
    QWidget *pluginsTab;
    QVBoxLayout *pluginsLayout;
    QListWidget *pluginList;
    QComboBox *pluginSelector;
    QPushButton *refreshPluginsButton;
    QPushButton *runPluginButton;
    QLabel *pluginInfoLabel;
    
    // Visualization Tab
    QWidget *vizTab;
    QVBoxLayout *vizLayout;
    QChartView *chartView;
    QComboBox *vizTypeSelector;
    
    // File Loading Section
    QGroupBox *fileGroup;
    QHBoxLayout *fileLayout;
    QLineEdit *filePathEdit;
    QPushButton *browseButton;
    QPushButton *loadButton;
    QPushButton *generateButton;
    
    // Query Section
    QGroupBox *queryGroup;
    QHBoxLayout *queryLayout;
    QLineEdit *queryEdit;
    QPushButton *queryButton;
    QPushButton *clearButton;
    QPushButton *exportButton;
    
    // Results Section
    QGroupBox *resultsGroup;
    QVBoxLayout *resultsLayout;
    QTableWidget *resultsTable;
    QTextEdit *logOutput;
    
    // Progress bar
    QProgressBar *progressBar;
    
    // Plugin system
    PluginRegistry *pluginRegistry;
    QString currentPlugin;
    
    // Data
    QString lastResult;
};
