#pragma once
#include "catai/TodoAgent.hpp"
#include <QComboBox>
#include <QDialog>
#include <QFormLayout>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QString>
#include <QStringList>

namespace catai::desktop {

// Presentation only. All reads/mutations go through the same operator store
// as the CLI; the model never owns the task list or its storage.
class TodoDialog final : public QDialog {
    todo::Store store_;
    QTableWidget* table_=nullptr;
    QLineEdit *title_=nullptr,*category_=nullptr,*due_=nullptr;
    QComboBox *priority_=nullptr,*status_=nullptr;
    QPushButton *edit_=nullptr,*set_status_=nullptr;
    QString prepared_;
    static QString text(const std::string& s){return QString::fromUtf8(s.data(),static_cast<qsizetype>(s.size()));}
    unsigned selected() const {
        const int row=table_->currentRow();if(row<0||table_->selectedItems().isEmpty()||!table_->item(row,0))return 0;
        return table_->item(row,0)->text().toUInt();
    }
    void select_fields(){
        const int row=table_->currentRow();const bool has=selected()!=0;
        edit_->setEnabled(has);set_status_->setEnabled(has);if(!has)return;
        status_->setCurrentText(table_->item(row,1)->text());
        priority_->setCurrentText(table_->item(row,2)->text());
        due_->setText(table_->item(row,3)->text());category_->setText(table_->item(row,4)->text());title_->setText(table_->item(row,5)->text());
    }
    void refresh(){
        auto tasks=todo::ordered(store_.list(),true);const QSignalBlocker blocker(table_);table_->clearContents();table_->setRowCount(static_cast<int>(tasks.size()));
        for(int row=0;row<table_->rowCount();++row){const auto& t=tasks[static_cast<std::size_t>(row)];
            const QStringList cols{QString::number(t.id),text(t.status),text(t.priority),text(t.due),text(t.category),text(t.title)};
            for(int col=0;col<cols.size();++col)table_->setItem(row,col,new QTableWidgetItem(cols[col]));
        }
        table_->clearSelection();table_->setCurrentCell(-1,-1);select_fields();
    }
    template<class F> void attempt(F&& f){try{f();}catch(const std::exception& e){QMessageBox::warning(this,"CatAI tasks",QString::fromUtf8(e.what()));}}
    std::string due_value()const{auto s=due_->text().trimmed();return s.isEmpty()?"-":s.toStdString();}
public:
    explicit TodoDialog(QWidget* parent=nullptr):QDialog(parent){
        setWindowTitle("CatAI · Tasks");resize(790,510);auto* layout=new QVBoxLayout(this);
        auto* info=new QLabel("Local task list · changes are saved immediately. Planning suggestions never change tasks.");info->setWordWrap(true);layout->addWidget(info);
        table_=new QTableWidget(0,6,this);table_->setHorizontalHeaderLabels({"ID","Status","Priority","Due","Project","Task"});
        table_->setSelectionBehavior(QAbstractItemView::SelectRows);table_->setSelectionMode(QAbstractItemView::SingleSelection);table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
        table_->verticalHeader()->hide();table_->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);table_->horizontalHeader()->setSectionResizeMode(5,QHeaderView::Stretch);layout->addWidget(table_,1);
        auto* form=new QFormLayout;title_=new QLineEdit(this);title_->setMaxLength(512);category_=new QLineEdit(this);category_->setMaxLength(80);due_=new QLineEdit(this);due_->setPlaceholderText("YYYY-MM-DD or blank");
        priority_=new QComboBox(this);priority_->addItems({"high","normal","low"});priority_->setCurrentText("normal");
        status_=new QComboBox(this);status_->addItems({"open","doing","blocked","done"});
        form->addRow("Task",title_);form->addRow("Project",category_);form->addRow("Due",due_);form->addRow("Priority",priority_);form->addRow("Status",status_);layout->addLayout(form);
        auto* actions=new QHBoxLayout;auto* add=new QPushButton("Add task",this);auto* clear=new QPushButton("New task",this);edit_=new QPushButton("Save edits",this);set_status_=new QPushButton("Set status",this);actions->addWidget(add);actions->addWidget(clear);actions->addWidget(edit_);actions->addWidget(set_status_);actions->addStretch();layout->addLayout(actions);
        auto* footer=new QHBoxLayout;auto* plan=new QPushButton("Prepare chat plan",this);auto* close=new QPushButton("Close",this);footer->addStretch();footer->addWidget(plan);footer->addWidget(close);layout->addLayout(footer);
        connect(table_,&QTableWidget::itemSelectionChanged,this,[this]{select_fields();});
        connect(clear,&QPushButton::clicked,this,[this]{table_->clearSelection();table_->setCurrentCell(-1,-1);select_fields();title_->clear();category_->clear();due_->clear();priority_->setCurrentText("normal");status_->setCurrentText("open");title_->setFocus();});
        connect(add,&QPushButton::clicked,this,[this]{attempt([&]{store_.add(priority_->currentText().toStdString(),due_value(),category_->text().trimmed().toStdString(),title_->text().trimmed().toStdString());refresh();title_->clear();});});
        connect(edit_,&QPushButton::clicked,this,[this]{attempt([&]{const auto id=selected();if(!id)return;store_.edit(id,priority_->currentText().toStdString(),due_value(),category_->text().trimmed().toStdString(),title_->text().trimmed().toStdString());refresh();});});
        connect(set_status_,&QPushButton::clicked,this,[this]{attempt([&]{const auto id=selected();if(!id)return;store_.set_status(id,status_->currentText().toStdString());refresh();});});
        connect(plan,&QPushButton::clicked,this,[this]{attempt([&]{prepared_=text(todo::planning_prompt(store_.list()));accept();});});
        connect(close,&QPushButton::clicked,this,&QDialog::reject);refresh();
    }
    QString prepared_prompt() const{return prepared_;}
};
} // namespace catai::desktop
