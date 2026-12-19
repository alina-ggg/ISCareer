#include "AppStyle.h"
#include "LoginDialog.h"
#include "MainWindow.h"
#include "RecordDialog.h"
#include "RecordsPage.h"
#include <QTemporaryDir>
#include <QPushButton>
#include <QLineEdit>
#include <QSpinBox>
#include <QComboBox>
#include <QStackedWidget>
#include <QMessageBox>
#include <QTimer>
#include <QTranslator>
#include <QLibraryInfo>
#include <stdexcept>
#include <iostream>

// находим кнопку по надписи и выполняем действие пользователя
void click(QWidget& w, const QString& label) {
    for (auto* b : w.findChildren<QPushButton*>())
        if (b->text().endsWith(label)) { b->click(); return; }
    throw std::runtime_error(label.toStdString());
}

// снимки создаются только при явном указании каталога
void shot(QWidget& w, QString name) {
    w.show();
    QApplication::processEvents();
    if (qEnvironmentVariableIsSet("ISC_SHOTS"))
        w.grab().save(qEnvironmentVariable("ISC_SHOTS") + "/" + name + ".png");
}

// проверяем интерфейс в отдельном временном каталоге
int main(int argc, char** argv) {
    QApplication app(argc, argv);
    QTranslator tr;
    if (tr.load("qtbase_ru", QLibraryInfo::path(QLibraryInfo::TranslationsPath))) app.installTranslator(&tr);
    applyAppStyle(app);
    QTemporaryDir tmp;
    if (!tmp.isValid()) return 1;
    std::filesystem::path dir(tmp.path().toStdString());
    AuthManager auth(dir/"credentials.dat");
    for (bool setup : {true,false}) {
        LoginDialog login(auth,setup);
        auto fields=login.findChildren<QLineEdit*>();
        fields[0]->setText("student");
        fields[1]->setText("Example-2026");
        fields[2]->setText("Example-2026");
        shot(login,setup?"reg":"login");
        click(login,setup?"Создать и войти":"Войти");
        if (!login.result()) return 2;
    }
    BinaryStorage res(dir/"resumes.dat",RecordKind::Resume), vac(dir/"vacancies.dat",RecordKind::Vacancy);
    res.create(); vac.create();
    MainWindow win(dir);
    win.resize(1450,835);
    shot(win,"empty");
    Record r{res.nextId(),"Иван Петров","Высшее","Аналитик SOC",3,{"Linux","SIEM","TCP/IP"},100000,"Новосибирск"};
    RecordDialog dialog(RecordKind::Resume,std::nullopt);
    auto fields=dialog.findChildren<QLineEdit*>();
    int k=0;
    for (auto* f:fields) if (f->parent()==&dialog) f->setText(QStringList{"Иван Петров","Высшее","Аналитик SOC","Linux; SIEM; TCP/IP","Новосибирск"}[k++]);
    auto spins=dialog.findChildren<QSpinBox*>();
    spins[0]->setValue(3); spins[1]->setValue(100000);
    shot(dialog,"card"); click(dialog,"Сохранить");
    res.add(dialog.record());
    auto tabs=win.findChild<QStackedWidget*>();
    auto& rp=*static_cast<RecordsPage*>(tabs->widget(0));
    rp.refresh(); shot(win,"resume");
    Record v{vac.nextId(),"ООО Вектор","Аналитик","Аналитик SOC",2,{"Linux","SIEM"},120000,"Новосибирск"};
    vac.add(v); v.id=vac.nextId();v.city="Омск";v.salary=110000;vac.add(v);
    vac.add({vac.nextId(),"ООО Горизонт","Инженер","Сетевая безопасность",10,{"CISSP"},50000,"Москва"});
    tabs->setCurrentIndex(1);
    auto& vp=*static_cast<RecordsPage*>(tabs->widget(1));
    vp.refresh();shot(win,"vac");
    auto table=vp.findChild<QTableWidget*>();
    auto key=vp.findChild<QLineEdit*>();
    key->setText("ООО Вектор"); click(vp,"Найти в файле");shot(win,"search");
    if (table->rowCount()!=2) return 3;
    key->setText("Нет");click(vp,"Найти в файле");if (table->rowCount()) return 4;
    key->clear();
    click(vp,"Показать параметры сортировки и фильтрации");
    vp.findChild<QComboBox*>()->setCurrentIndex(5);click(vp,"Применить");
    shot(win,"sort");
    win.resize(1450,680);
    if(table->item(0,0)->text()!="1" || table->item(0,0)->data(Qt::UserRole).toInt()!=3) return 5;
    tabs->setCurrentIndex(2); click(win,"Подобрать вакансии"); shot(win,"match");
    auto m=tabs->currentWidget()->findChild<QTableWidget*>();
    if(m->rowCount()!=3 || m->item(1,4)->text()!="80%") return 6;
    QTimer::singleShot(100,[]{QApplication::activeModalWidget()->close();});
    click(win,"Сформировать второй файл (≥ 80%)");
    tabs->setCurrentIndex(3); click(win,"Просмотреть второй файл");shot(win,"selected");
    if(tabs->currentWidget()->findChild<QTableWidget*>()->rowCount()!=2) return 7;
    tabs->setCurrentIndex(1); table->selectRow(0);
    QTimer::singleShot(80,[]{static_cast<QMessageBox*>(QApplication::activeModalWidget())->button(QMessageBox::No)->click();});
    click(vp,"Удалить");if(!vac.find(3))return 8;
    QTimer::singleShot(80,[]{
        auto dlg=static_cast<RecordDialog*>(QApplication::activeModalWidget());
        dlg->findChildren<QSpinBox*>()[0]->setValue(12);
        click(*dlg,"Сохранить");
        QTimer::singleShot(60,[]{
            static_cast<QMessageBox*>(QApplication::activeModalWidget())->button(QMessageBox::Yes)->click();
            QTimer::singleShot(60,[]{QApplication::activeModalWidget()->close();});
        });
    });
    click(vp,"Изменить");
    if(vac.find(3)->experience!=12 || vac.find(1)->experience!=2)return 9;
    std::cout<<"GUI OK\n";
}
