// Юнит-тесты чистого класса DCClass (без БД и GUI). Сборка: см. tests/CMakeLists.txt
// Запуск: QT_QPA_PLATFORM=offscreen ./t_dcclass. Ненулевой выход = провал.
// Поведение закрепляется КАК ЕСТЬ: тест — страховка регрессии, а не пересмотр логики.
#include <QtTest>
#include "dcclass.h"

class TestDcClass : public QObject {
	Q_OBJECT
private slots:
	void isEmpty_data();
	void isEmpty();
	void isFolder();
	void isFolder_data();
	void isLabelFolder();
	void isLabelFolder_data();
	void isHideFolder();
	void isHideFolder_data();
	void baseName();
	void baseName_data();
	void udalitPustotu();
	void udalitPustotu_data();
	void udalitProbeli();
	void udalitProbeli_data();
	void udalitPryamieSkobki();
	void udalitPryamieSkobki_data();
	void json_encode();
	void json_encode_data();
	void sql_encode();
	void sql_encode_data();
	void tmMinus();
	void tmMinus_data();
	void tmPlus();
	void tmPlus_data();
};

void TestDcClass::isEmpty_data(){
//////////////////////////
//---Д А Н Н Ы Е   П У С Т О---//
//////////////////////////
	 QTest::addColumn<QString>("tekst");
	 QTest::addColumn<bool>("pusto");
	 QTest::newRow("пустая") << QString("") << true;
	 QTest::newRow("пробелы") << QString("   ") << true;
	 QTest::newRow("пробел") << QString(" ") << true;
	 QTest::newRow("слово") << QString("а") << false;
	 QTest::newRow("пробелы-вокруг") << QString(" а ") << false;
	 // Табуляция пробелом не считается — закреплено фактическое поведение.
	 QTest::newRow("табуляция") << QString("\t") << false;
}
void TestDcClass::isEmpty(){
//////////////////////
//---П Р О В Е Р К А   П У С Т О---//
//////////////////////
	 QFETCH(QString, tekst);
	 QFETCH(bool, pusto);
	 DCClass dc;
	 QCOMPARE(dc.isEmpty(tekst), pusto);
}

void TestDcClass::isFolder_data(){
///////////////////////////
//---Д А Н Н Ы Е   П А П К И---//
///////////////////////////
	QTest::addColumn<QString>("tekst");
	QTest::addColumn<bool>("papk");
	QTest::newRow("папка") << QString("[Работа]") << true;
	QTest::newRow("пустые-скобки") << QString("[]") << false;
	QTest::newRow("один-символ") << QString("a") << false;
	QTest::newRow("пусто") << QString("") << false;
	QTest::newRow("без-закрытия") << QString("[папка") << false;
}
void TestDcClass::isFolder(){
/////////////////////////
//---П Р О В Е Р К А   П А П К И---//
/////////////////////////
	QFETCH(QString, tekst);
	QFETCH(bool, papk);
	DCClass dc;
	QCOMPARE(dc.isFolder(tekst), papk);
}

void TestDcClass::isLabelFolder_data(){
//////////////////////////////
//---Д А Н Н Ы Е   Я Р Л Ы К А---//
//////////////////////////////
	QTest::addColumn<QString>("tekst");
	QTest::addColumn<bool>("yrl");
	QTest::newRow("lnk-нижний") << QString("папка.lnk") << true;
	QTest::newRow("LNK-верхний") << QString("папка.LNK") << true;
	QTest::newRow("обычная") << QString("папка.txt") << false;
	QTest::newRow("короткое") << QString(".lnk") << false;
}
void TestDcClass::isLabelFolder(){
//////////////////////////
//---П Р О В Е Р К А   Я Р Л Ы К А---//
//////////////////////////
	QFETCH(QString, tekst);
	QFETCH(bool, yrl);
	DCClass dc;
	QCOMPARE(dc.isLabelFolder(tekst), yrl);
}

void TestDcClass::isHideFolder_data(){
/////////////////////////////
//---Д А Н Н Ы Е   С К Р Ы Т О Й   П А П К И---//
/////////////////////////////
	QTest::addColumn<QString>("tekst");
	QTest::addColumn<bool>("skrt");
	QTest::newRow("скрытая") << QString(".config") << true;
	QTest::newRow("текущая") << QString(".") << false;
	QTest::newRow("родитель") << QString("..") << false;
	QTest::newRow("обычная") << QString("Работа") << false;
}
void TestDcClass::isHideFolder(){
///////////////////////////
//---П Р О В Е Р К А   С К Р Ы Т О Й   П А П К И---//
///////////////////////////
	QFETCH(QString, tekst);
	QFETCH(bool, skrt);
	DCClass dc;
	QCOMPARE(dc.isHideFolder(tekst), skrt);
}

void TestDcClass::baseName_data(){
//////////////////////////
//---Д А Н Н Ы Е   И М Е Н И---//
//////////////////////////
	QTest::addColumn<QString>("tekst");
	QTest::addColumn<QString>("baza");
	QTest::newRow("расширение") << QString("файл.txt") << QString("файл");
	QTest::newRow("двойное") << QString("а.b.c") << QString("а.b");
	QTest::newRow("без-расширения") << QString("файл") << QString("файл");
	QTest::newRow("точка-в-нуле") << QString(".скрыт") << QString(".скрыт");
}
void TestDcClass::baseName(){
///////////////////////
//---П Р О В Е Р К А   И М Е Н И---//
///////////////////////
	QFETCH(QString, tekst);
	QFETCH(QString, baza);
	DCClass dc;
	QCOMPARE(dc.baseName(tekst), baza);
}

void TestDcClass::udalitPustotu_data(){
///////////////////////////////
//---Д А Н Н Ы Е   У Д А Л Е Н И Я   П У С Т О Т Ы---//
///////////////////////////////
	QTest::addColumn<QString>("tekst");
	QTest::addColumn<QString>("rezultat");
	QTest::newRow("по-краям") << QString("  текст  ") << QString("текст");
	QTest::newRow("переносы") << QString("\nтекст\n") << QString("текст");
	QTest::newRow("только-пусто") << QString("   ") << QString("");
	QTest::newRow("чистый") << QString("текст") << QString("текст");
}
void TestDcClass::udalitPustotu(){
/////////////////////////////
//---П Р О В Е Р К А   У Д А Л Е Н И Я   П У С Т О Т Ы---//
/////////////////////////////
	QFETCH(QString, tekst);
	QFETCH(QString, rezultat);
	DCClass dc;
	QCOMPARE(dc.udalitPustotu(tekst), rezultat);
}

void TestDcClass::udalitProbeli_data(){
///////////////////////////////
//---Д А Н Н Ы Е   С Ж А Т И Я   П Р О Б Е Л О В---//
///////////////////////////////
	QTest::addColumn<QString>("tekst");
	QTest::addColumn<QString>("rezultat");
	QTest::newRow("двойной") << QString("мама   мыла") << QString("мама мыла");
	QTest::newRow("одинарный") << QString("мама мыла") << QString("мама мыла");
	// Хвост из двух пробелов сжимается в один, а не удаляется — закреплено фактическое поведение.
	QTest::newRow("хвост") << QString("а  ") << QString("а ");
}
void TestDcClass::udalitProbeli(){
/////////////////////////////
//---П Р О В Е Р К А   С Ж А Т И Я   П Р О Б Е Л О В---//
/////////////////////////////
	QFETCH(QString, tekst);
	QFETCH(QString, rezultat);
	DCClass dc;
	QCOMPARE(dc.udalitProbeli(tekst), rezultat);
}

void TestDcClass::udalitPryamieSkobki_data(){
////////////////////////////////
//---Д А Н Н Ы Е   С К О Б О К---//
////////////////////////////////
	QTest::addColumn<QString>("tekst");
	QTest::addColumn<QString>("rezultat");
	QTest::newRow("папка") << QString("[Работа]") << QString("Работа");
	// Меньше трёх символов — штатный текст ошибки класса, закреплено как есть.
	QTest::newRow("короткое") << QString("[]") << QString("DCClass Error.");
}
void TestDcClass::udalitPryamieSkobki(){
//////////////////////////////
//---П Р О В Е Р К А   С К О Б О К---//
//////////////////////////////
	QFETCH(QString, tekst);
	QFETCH(QString, rezultat);
	DCClass dc;
	QCOMPARE(dc.udalitPryamieSkobki(tekst), rezultat);
}

void TestDcClass::json_encode_data(){
///////////////////////////
//---Д А Н Н Ы Е   J S O N---//
///////////////////////////
	QTest::addColumn<QString>("tekst");
	QTest::addColumn<QString>("rezultat");
	QTest::newRow("кавычки") << QString("а\"б'в") << QString("а\\\"б\\'в");
	QTest::newRow("обратный-слэш") << QString("а\\б") << QString("а\\\\б");
	QTest::newRow("чистый") << QString("текст") << QString("текст");
}
void TestDcClass::json_encode(){
/////////////////////////
//---П Р О В Е Р К А   J S O N---//
/////////////////////////
	QFETCH(QString, tekst);
	QFETCH(QString, rezultat);
	DCClass dc;
	QCOMPARE(dc.json_encode(tekst), rezultat);
}

void TestDcClass::sql_encode_data(){
///////////////////////////
//---Д А Н Н Ы Е   S Q L---//
///////////////////////////
	QTest::addColumn<QString>("tekst");
	QTest::addColumn<QString>("rezultat");
	// ' → ", \ → /, * → x, ; → : — таблица замены закреплена как есть.
	QTest::newRow("инъекция") << QString("'\\*;") << QString("\"/x:");
	QTest::newRow("чистый") << QString("текст") << QString("текст");
}
void TestDcClass::sql_encode(){
/////////////////////////
//---П Р О В Е Р К А   S Q L---//
/////////////////////////
	QFETCH(QString, tekst);
	QFETCH(QString, rezultat);
	DCClass dc;
	QCOMPARE(dc.sql_encode(tekst), rezultat);
}

void TestDcClass::tmMinus_data(){
/////////////////////////////
//---Д А Н Н Ы Е   Р А З Н И Ц Ы   В Р Е М Е Н И---//
/////////////////////////////
	QTest::addColumn<QTime>("t1");
	QTest::addColumn<QTime>("t2");
	QTest::addColumn<QTime>("raznica");
	QTest::newRow("8-часов") << QTime(10, 0, 0) << QTime(2, 0, 0) << QTime(8, 0, 0);
	QTest::newRow("нулевая") << QTime(5, 0, 0) << QTime(5, 0, 0) << QTime(0, 0, 0);
	QTest::newRow("полчаса") << QTime(3, 30, 0) << QTime(3, 0, 0) << QTime(0, 30, 0);
}
void TestDcClass::tmMinus(){
/////////////////////////
//---П Р О В Е Р К А   Р А З Н И Ц Ы   В Р Е М Е Н И---//
/////////////////////////
	QFETCH(QTime, t1);
	QFETCH(QTime, t2);
	QFETCH(QTime, raznica);
	DCClass dc;
	QCOMPARE(dc.tmMinus(t1, t2), raznica);
}

void TestDcClass::tmPlus_data(){
//////////////////////////
//---Д А Н Н Ы Е   С У М М Ы   В Р Е М Е Н И---//
//////////////////////////
	QTest::addColumn<QTime>("t1");
	QTest::addColumn<QTime>("t2");
	QTest::addColumn<QTime>("summa");
	QTest::newRow("часы") << QTime(2, 0, 0) << QTime(1, 30, 0) << QTime(3, 30, 0);
	// Переход через полночь: QTime::addSecs переносит на новые сутки (01:00).
	QTest::newRow("через-полночь") << QTime(23, 0, 0) << QTime(2, 0, 0) << QTime(1, 0, 0);
}
void TestDcClass::tmPlus(){
//////////////////////
//---П Р О В Е Р К А   С У М М Ы   В Р Е М Е Н И---//
//////////////////////
	QFETCH(QTime, t1);
	QFETCH(QTime, t2);
	QFETCH(QTime, summa);
	DCClass dc;
	QCOMPARE(dc.tmPlus(t1, t2), summa);
}

QTEST_GUILESS_MAIN(TestDcClass)
#include "t_dcclass.moc"
