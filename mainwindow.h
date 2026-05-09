#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QCalendarWidget>
#include <QListWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSplitter>
#include <QDate>
#include <QMap>
#include <QStringList>
#include <QMessageBox>

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    void onDateSelected(const QDate &date);
    void onAddTodo();
    void onDeleteTodo();
    void onClearCompleted();

private:
    void setupUI();
    void loadTodosForDate(const QDate &date);
    void saveTodos();
    void loadTodos();

    QCalendarWidget *calendarWidget;
    QListWidget *todoListWidget;
    QLineEdit *todoInput;
    QPushButton *addButton;
    QPushButton *deleteButton;
    QPushButton *clearButton;
    
    QMap<QDate, QStringList> todosMap;
    QDate currentDate;
};
#endif // MAINWINDOW_H
