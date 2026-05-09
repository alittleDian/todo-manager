#include "mainwindow.h"
#include <QSettings>
#include <QDateTime>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setupUI();
    loadTodos();
    currentDate = QDate::currentDate();
    calendarWidget->setSelectedDate(currentDate);
    loadTodosForDate(currentDate);
}

MainWindow::~MainWindow()
{
    saveTodos();
}

void MainWindow::setupUI()
{
    setWindowTitle("待办事项 - 日历视图");
    resize(900, 600);

    // 创建主容器
    QWidget *centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);

    QHBoxLayout *mainLayout = new QHBoxLayout(centralWidget);

    // 左侧：日历
    calendarWidget = new QCalendarWidget(this);
    calendarWidget->setMinimumWidth(300);
    mainLayout->addWidget(calendarWidget);

    // 右侧：待办事项列表
    QWidget *rightPanel = new QWidget(this);
    QVBoxLayout *rightLayout = new QVBoxLayout(rightPanel);
    rightPanel->setLayout(rightLayout);

    // 标题
    QLabel *titleLabel = new QLabel("待办事项", this);
    QFont titleFont = titleLabel->font();
    titleFont.setBold(true);
    titleFont.setPointSize(14);
    titleLabel->setFont(titleFont);
    rightLayout->addWidget(titleLabel);

    // 日期显示
    QLabel *dateLabel = new QLabel(this);
    dateLabel->setText(currentDate.toString("yyyy年MM月dd日"));
    rightLayout->addWidget(dateLabel);

    // 连接日历选择事件
    connect(calendarWidget, &QCalendarWidget::clicked, this, [this, dateLabel](const QDate &date) {
        currentDate = date;
        dateLabel->setText(date.toString("yyyy年MM月dd日"));
        onDateSelected(date);
    });

    // 待办列表
    todoListWidget = new QListWidget(this);
    rightLayout->addWidget(todoListWidget);

    // 输入框和按钮
    QHBoxLayout *inputLayout = new QHBoxLayout();
    todoInput = new QLineEdit(this);
    todoInput->setPlaceholderText("输入新待办事项...");
    inputLayout->addWidget(todoInput);

    addButton = new QPushButton("添加", this);
    inputLayout->addWidget(addButton);

    rightLayout->addLayout(inputLayout);

    // 操作按钮
    QHBoxLayout *buttonLayout = new QHBoxLayout();
    deleteButton = new QPushButton("删除选中", this);
    clearButton = new QPushButton("清空已完成", this);
    buttonLayout->addWidget(deleteButton);
    buttonLayout->addWidget(clearButton);
    rightLayout->addLayout(buttonLayout);

    // 连接信号和槽
    connect(addButton, &QPushButton::clicked, this, &MainWindow::onAddTodo);
    connect(deleteButton, &QPushButton::clicked, this, &MainWindow::onDeleteTodo);
    connect(clearButton, &QPushButton::clicked, this, &MainWindow::onClearCompleted);
    
    // 支持回车键添加
    connect(todoInput, &QLineEdit::returnPressed, this, &MainWindow::onAddTodo);
}

void MainWindow::onDateSelected(const QDate &date)
{
    loadTodosForDate(date);
}

void MainWindow::loadTodosForDate(const QDate &date)
{
    todoListWidget->clear();
    
    if (todosMap.contains(date)) {
        QStringList todos = todosMap[date];
        for (const QString &todo : todos) {
            QListWidgetItem *item = new QListWidgetItem(todo);
            item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
            
            // 检查是否已完成（以[✓]开头）
            if (todo.startsWith("[✓] ")) {
                item->setCheckState(Qt::Checked);
                item->setText(todo.mid(4)); // 移除标记显示
            } else {
                item->setCheckState(Qt::Unchecked);
            }
            
            todoListWidget->addItem(item);
        }
    }
}

void MainWindow::onAddTodo()
{
    QString text = todoInput->text().trimmed();
    if (text.isEmpty()) {
        QMessageBox::warning(this, "警告", "请输入待办事项内容！");
        return;
    }

    if (!todosMap.contains(currentDate)) {
        todosMap[currentDate] = QStringList();
    }

    todosMap[currentDate].append(text);
    
    QListWidgetItem *item = new QListWidgetItem(text);
    item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
    item->setCheckState(Qt::Unchecked);
    todoListWidget->addItem(item);

    todoInput->clear();
    saveTodos();
}

void MainWindow::onDeleteTodo()
{
    int currentRow = todoListWidget->currentRow();
    if (currentRow < 0) {
        QMessageBox::warning(this, "警告", "请先选择要删除的待办事项！");
        return;
    }

    if (!todosMap.contains(currentDate)) {
        return;
    }

    // 获取实际存储的文本（包含完成标记）
    QListWidgetItem *item = todoListWidget->item(currentRow);
    QString displayText = item->text();
    
    // 查找匹配的待办项
    QStringList &todos = todosMap[currentDate];
    for (int i = 0; i < todos.size(); ++i) {
        QString storedText = todos[i];
        QString compareText = storedText.startsWith("[✓] ") ? storedText.mid(4) : storedText;
        
        if (compareText == displayText) {
            todos.removeAt(i);
            break;
        }
    }

    delete item;
    saveTodos();
}

void MainWindow::onClearCompleted()
{
    if (!todosMap.contains(currentDate)) {
        return;
    }

    QStringList &todos = todosMap[currentDate];
    QStringList filteredTodos;
    
    for (const QString &todo : todos) {
        if (!todo.startsWith("[✓] ")) {
            filteredTodos.append(todo);
        }
    }

    todos = filteredTodos;
    loadTodosForDate(currentDate);
    saveTodos();
}

void MainWindow::saveTodos()
{
    QSettings settings("TodoManager", "TodoApp");
    settings.beginGroup("Todos");
    
    // 保存所有日期的待办事项
    QMapIterator<QDate, QStringList> i(todosMap);
    int index = 0;
    while (i.hasNext()) {
        i.next();
        QString dateKey = i.key().toString("yyyy-MM-dd");
        QStringList todos = i.value();
        
        // 更新列表中的完成状态
        for (int row = 0; row < todoListWidget->count(); ++row) {
            QListWidgetItem *item = todoListWidget->item(row);
            if (item->checkState() == Qt::Checked) {
                QString text = item->text();
                // 找到对应的原始文本并添加标记
                for (int j = 0; j < todos.size(); ++j) {
                    if (todos[j] == text || todos[j] == "[✓] " + text) {
                        todos[j] = "[✓] " + text;
                        break;
                    }
                }
            }
        }
        
        settings.setValue(dateKey, todos.join("|"));
        index++;
    }
    
    settings.endGroup();
}

void MainWindow::loadTodos()
{
    QSettings settings("TodoManager", "TodoApp");
    settings.beginGroup("Todos");
    
    QStringList keys = settings.allKeys();
    for (const QString &key : keys) {
        QDate date = QDate::fromString(key, "yyyy-MM-dd");
        if (date.isValid()) {
            QString value = settings.value(key).toString();
            QStringList todos = value.split("|", Qt::SkipEmptyParts);
            todosMap[date] = todos;
        }
    }
    
    settings.endGroup();
}
