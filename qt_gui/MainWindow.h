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

#include "../cpp_plugins/include/genomic_engine.h"

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void loadFastqFile();
    void performQuery();
    void clearResults();

private:
    void setupUI();
    void connectSignals();
    void updateStatistics();

    // UI Components
    QWidget *centralWidget;
    QVBoxLayout *mainLayout;
    
    // File Loading Section
    QGroupBox *fileGroup;
    QHBoxLayout *fileLayout;
    QLineEdit *filePathEdit;
    QPushButton *browseButton;
    QPushButton *loadButton;
    
    // Statistics Section
    QGroupBox *statsGroup;
    QHBoxLayout *statsLayout;
    QLabel *readsCountLabel;
    QLabel *indexSizeLabel;
    
    // Query Section
    QGroupBox *queryGroup;
    QHBoxLayout *queryLayout;
    QLineEdit *queryEdit;
    QPushButton *queryButton;
    QPushButton *clearButton;
    
    // Results Section
    QGroupBox *resultsGroup;
    QVBoxLayout *resultsLayout;
    QTableWidget *resultsTable;
    QTextEdit *logOutput;
    
    // Progress bar
    QProgressBar *progressBar;
    
    // Engine
    GenomicEngine *engine;
    bool engineInitialized;
};
