#include "cppqml.h"
#include "dcassets.h"//распаковка базы и документов из пакета (MENTOR_DB_MOBILE).

#include <QDebug>
#include <QDir>//Каталоги для пути файла настроек (Аврора).
#include <QSysInfo>//Определение ОС по /etc/os-release (ID=auroraos на Авроре).
#include <QLocale>//системная локаль для языка интерфейса по умолчанию.
#include <QTranslator>//переводчик английского интерфейса (:i18n/mentor_en.qm).
#include <QQmlEngine>//retranslate страниц QML при смене языка.
#include <QCoreApplication>//qApp - установка/снятие переводчика.
#include <QGuiApplication>//clipboard - буфер обмена при копировании кода устройства.
#include <QClipboard>//setText - запись текста кода в буфер обмена.

#ifdef Q_OS_ANDROID
#include <QDir>
#include <QJniObject>
#include <QJniEnvironment>
#include <QtCore/qcoreapplication_platform.h>
/////////////////////////////////////
//---A N D R O I D   Д О С Т У П---//
/////////////////////////////////////
//На Android домашняя папка Проводника (DCFileDialog) берётся из
//standardLocations, а это песочница приложения, где документов пользователя нет.
//Здесь домашней делается общая папка «Документы» устройства, доступ к которой
//даёт системное разрешение «Доступ ко всем файлам» (MANAGE_EXTERNAL_STORAGE).
static QString polAndroidDocumentPut(){//Вернуть путь общей папки «Документы».
    QJniObject m_pOdrDir = QJniObject::callStaticObjectMethod("android/os/Environment",
            "getExternalStorageDirectory", "()Ljava/io/File;");//Корень хранилища.
    if(!m_pOdrDir.isValid())
        return QString();//Сбой JNI - вернуть пустой путь.
    QJniObject m_pOdrPath = m_pOdrDir.callObjectMethod("getPath", "()Ljava/lang/String;");
    if(!m_pOdrPath.isValid())
        return QString();//Сбой чтения пути - вернуть пустой путь.
    QString strRoot = m_pOdrPath.toString();//Например /storage/emulated/0.
    return QDir(strRoot).filePath(QStringLiteral("Documents"));//Дописать имя папки.
}
static bool blAndroidVneshniyDostup(){//Выдан ли доступ «Доступ ко всем файлам».
    if(QJniObject::getStaticField<jint>("android/os/Build$VERSION", "SDK_INT") < 30)
        return true;//До Android 11 такого разрешения не существует.
    jboolean blManager = QJniObject::callStaticMethod<jboolean>("android/os/Environment",
            "isExternalStorageManager");//Спрошить разрешение у системы.
    return blManager;//Вернуть результат опроса.
}
static void zaprosAndroidVneshniyDostup(bool blAppStraniza){//Открыть страницу выдачи доступа.
    QJniObject m_pOdrContext = QNativeInterface::QAndroidApplication::context();
    if(!m_pOdrContext.isValid())
        return;//Контекст приложения недоступен - ничего не делать.
    QJniObject m_pOdrPaket = m_pOdrContext.callObjectMethod("getPackageName",
            "()Ljava/lang/String;");//Пакет этого приложения.
    if(!m_pOdrPaket.isValid())
        return;
    QJniObject m_pOdrUri;//Uri с пакетом, чтобы открыть страницу конкретного приложения.
    if(blAppStraniza){
        QJniObject m_pOdrUriStr = QJniObject::fromString(
                QStringLiteral("package:") + m_pOdrPaket.toString());
        m_pOdrUri = QJniObject::callStaticObjectMethod("android/net/Uri", "parse",
                "(Ljava/lang/String;)Landroid/net/Uri;", m_pOdrUriStr.object());
    }
    QString strAction = blAppStraniza
            ? QStringLiteral("android.settings.MANAGE_APP_ALL_FILES_ACCESS_PERMISSION")
            : QStringLiteral("android.settings.MANAGE_ALL_FILES_ACCESS_PERMISSION");
    QJniObject m_pOdrAction = QJniObject::fromString(strAction);
    QJniObject m_pOdrIntent("android/content/Intent", "(Ljava/lang/String;)V",
            m_pOdrAction.object());//Создать интент настроек.
    if(!m_pOdrIntent.isValid())
        return;
    if(m_pOdrUri.isValid())
        m_pOdrIntent.callObjectMethod("setData",
                "(Landroid/net/Uri;)Landroid/content/Intent;", m_pOdrUri.object());
    m_pOdrIntent.callObjectMethod("setFlags", "(I)Landroid/content/Intent;",
            0x10000000);//FLAG_ACTIVITY_NEW_TASK, за пределами активности Qt.
    m_pOdrContext.callMethod<void>("startActivity", "(Landroid/content/Intent;)V",
            m_pOdrIntent.object());//Открыть системные настройки.
    QJniEnvironment m_pOdrEnv;
    if(m_pOdrEnv->ExceptionCheck()){//Сбой страницы приложения - повторить через общую страницу.
        m_pOdrEnv->ExceptionClear();
        if(blAppStraniza)
            zaprosAndroidVneshniyDostup(false);
    }
}
#endif//Q_OS_ANDROID

///////////////////////////////////////////////////
//---К Р О С С П Л А Т Ф О Р М А   Р Е Е С Т Р---//
///////////////////////////////////////////////////
//Единая пара имён для всех ОС: организация druidcat, приложение ru.druidcat.mentor.
//Windows — реестр HKCU\Software\druidcat\ru.druidcat.mentor, macOS/iOS — plist в ~/Library/Preferences
//Linux (десктоп) — INI ~/.config/druidcat/ru.druidcat.mentor.conf, Android — INI в каталоге приложения.
static const QString REESTR_ORG = QStringLiteral("druidcat");//Организация в хранилище настроек.
static const QString REESTR_APP = QStringLiteral("ru.druidcat.mentor");//Приложение в хранилище настроек.
static QSettings* sozdatNastroikiReestra(DCCppQml* vladelica){//Создать объект настроек под текущую ОС.
    if(QSysInfo::productType().compare(QStringLiteral("auroraos"), Qt::CaseInsensitive) == 0){
        //Аврора: приложение работает в песочнице (sailjail), которая разрешает запись только в
        //~/.config/ru.druidcat/mentor/ — пара имён из блока [X-Application] desktop-файла пакета.
        //QSettings с произвольной организацией песочница молча блокирует.
        QString putKatalogNastroek = QDir::homePath() + "/.config/ru.druidcat/mentor";
        QDir().mkpath(putKatalogNastroek);//Создать каталог, если его нет.
        return new QSettings(putKatalogNastroek + "/" + REESTR_APP + ".conf",
                             QSettings::IniFormat, vladelica);
    }
    //Остальные ОС: нативное хранилище QSettings (реестр/plist/INI) с общей парой имён.
    return new QSettings(REESTR_ORG, REESTR_APP, vladelica);
}

DCCppQml::DCCppQml(QObject* proditel) : QObject{proditel},
                                        m_pSttReestr(sozdatNastroikiReestra(this)),
                                        m_strYazik(QStringLiteral("ru")),//язык по умолчанию.
                                        m_pPerevodchik(nullptr),//переводчик ещё не установлен.
                                        m_untHeight(0),
                                        m_untWidth(0),
                                        m_untY(0),
                                        m_untX(0),
                                        m_blPdfMentor(true),
                                        m_blAppRedaktor(true),
                                        m_untShrift(1),
                                        m_strKatalogPut(""),
                                        m_untSidebarWidth(0),
                                        m_rlInstrukciyaShirina(0.3),
                                        m_untNastroikiMaxLength(33),

										m_strTitul(""),
										m_strTitulOpisanie(""),

										m_strSpisok(""),
										m_strSpisokDB(""),
										m_ullSpisokKod(0),
										m_strSpisokOpisanie(""),
                                        m_blSpisokPervi(false),

                                        m_strElement(""),
										m_strElementDB(""),
										m_ullElementKod(0),
										m_strElementOpisanie(""),
										m_blElementPervi(false),

                                        m_strDannie(""),
                                        m_strDannieDB(""),
                                        m_ullDannieKod(0),
                                        m_strDannieStr(""),
										m_strDannieUrl(""),
                                        m_blDanniePervi(false),

                                        m_strFileDialog(""),
                                        m_strFileDialogPut(""),
                                        m_strFileDialogModel(""),
                                        m_blFileDialogCopy(false),
                                        m_strFileDialogMode(""),

                                        m_blPlanPervi(false),

                                        m_untKatalogCopy(0),
                                        m_blKatalogStatus(true),
                                        m_strKatalogDocCopy(""),
                                        m_strKatalogUrl(""),
                                        m_strDebug("")
{
///////////////////////////////
//---К О Н С Т Р У К Т О Р---//
///////////////////////////////
    QString strImyaDB = "druidcat.db";//Имя БД таблиц с титулом, списками, элементами, данными.
    QString strImyaDBData = "druiddat.db";//Имя БД с файлами документов.
	QString strLoginDB = "druidcat";//Логин входа в БД.
	QString strParolDB = "druidcat";//Пароль входа в БД.
    quint64 ullSpisokMax = 999;//Максимальное количество Списков.
    quint64 ullElementMax = 999;//Максимальное количество Элементов.
    quint64 ullDannieMax = 999;//Максимальное количество Данных.
    QString strKatalogDB = "workingdata";//Имя дериктория хранения данных
    QString strKatalogDebug = "workinglogs";//Имя дериктория хранения логов
    QStringList slsFileDialogMaska = QStringList() << "*.pdf" << "*.PDF" << "*.Pdf"<<"*.m4b";
    QStringList slsDomPut = QStandardPaths::standardLocations(QStandardPaths::DocumentsLocation);
    m_strDomPut = slsDomPut.first();//Переменная хранящая путь домашнего каталога.
#ifdef Q_OS_ANDROID
//Задача: standardLocations на Android выдаёт песочницу приложения, поэтому
    //домашней папкой делаем общую «Документы» устройства (Документы пользователя).
    QString strAndroidDom = polAndroidDocumentPut();
    if(!strAndroidDom.isEmpty())
        m_strDomPut = strAndroidDom;//Домашняя папка Проводника, Каталогизатора и реестра.
    if(blAndroidVneshniyDostup())//Если доступ уже выдан, проследить о существовании папки.
        QDir().mkpath(m_strDomPut);
#endif

#ifdef MENTOR_DB_MOBILE
    //Сборка MENTOR_DB_MOBILE=ON: база druidcat.db и документы внутри
    //установочного пакета. Рабочий каталог распаковывается из пакета в каталог
    //данных приложения (DCAssets::obnovitRabochieData); в QML режим администратора
    //при этом принудительно выключен — добавить/удалить/переименовать нельзя.
    QString strMentorPut = DCAssets::polDataPut(strKatalogDB);
    DCAssets::obnovitRabochieData(strMentorPut);
#ifdef MENTOR_DATA_ENCRYPTED
//Если защищённый пакет не распаковался (например устройство не зарегистрировано)
    //сообщим в журнал после завершения конструктора: signalDebug->slotDebug будет связан.
    QTimer::singleShot(0, this, [this]() {
        const QString strOshestkaRaspakovi = DCAssets::polPosledneyayaOshestka();
        if(!strOshestkaRaspakovi.isEmpty())
            slotDebug(strOshestkaRaspakovi);
    });
#endif//MENTOR_DATA_ENCRYPTED
    strKatalogDebug = QDir(strMentorPut).filePath(strKatalogDebug);//Логи рядом с данными.
#else
    QString strMentorPut;
    if(QSysInfo::productType().compare(QStringLiteral("auroraos"), Qt::CaseInsensitive) == 0){
//на Aurora запуск с иконки идёт в песочнице, текущий каталог
        //в ней временный и чистится между запусками - база и документы в
        //~/workingdata пропадали после перезагрузки. Пишем в каталог данных
        //приложения, как в сборке MENTOR_DB_MOBILE (polDataPut его создаёт).
        strMentorPut = DCAssets::polDataPut(strKatalogDB);
        strKatalogDebug = QDir(strMentorPut).filePath(strKatalogDebug);//Логи рядом с данными.
    }
    else {
        QDir odrMentor = QDir::current();//Объект каталога приложения.
        if(!odrMentor.cd(strKatalogDB)){//Если перейти к это папке не получается, то...
            if(odrMentor.mkdir(strKatalogDB)){//Создаём начальную дерикторию хранения данных
                if(!odrMentor.cd(strKatalogDB))
                    qWarning()<<tr("DataDannie::DataDannie: ошибка перехода в созданную папку хранения "
                            "документов!");
            }
            else
                qWarning()<<tr("DataDannie::DataDannie: ошибка создания папки хранения документов.");
        }
        strMentorPut = odrMentor.path();//Присваеваем переменной каталог приложения.
    }
#endif//MENTOR_DB_MOBILE

    strImyaDB = QDir(strMentorPut).filePath(strImyaDB);//каталог + файл
    strImyaDBData  = QDir(strMentorPut).filePath(strImyaDBData);//каталог + файл.

    m_pDataTitul	= new DataTitul(strImyaDB, strLoginDB, strParolDB);//Титул.
    m_pDataSpisok	= new DataSpisok(strImyaDB, strLoginDB, strParolDB, ullSpisokMax);//Список.
    m_pDataElement	= new DataElement(strImyaDB, strLoginDB, strParolDB, ullElementMax);//Элементы.
    m_pDataDannie	= new DataDannie(strImyaDB, strImyaDBData, strLoginDB, strParolDB, strMentorPut,
                                   ullDannieMax);//Данные.
    m_pDataKatalog	= new DataKatalog(strMentorPut, m_strDomPut);//Каталог.
    m_pDataPlan		= new DataPlan(strMentorPut, ullDannieMax);//План.
    m_pFileDialog	= new DCFileDialog(slsFileDialogMaska, m_strDomPut);//Проводник.
    m_pPdfPoisk		= new DCPdfPoisk();//Pdf Поиск.
    m_pdclogger		= new DCLogger(strKatalogDebug);//Записываем логи в файл.
    //---передаём-указатели-бд---//
    m_pDataKatalog->ustPDBTitul(m_pDataTitul->polPDB());//Передаем указатель на БД из класса в класс.
    m_pDataKatalog->ustPDBSpisok(m_pDataSpisok->polPDB());//Передаем указатель на БД из класса в класс.
    m_pDataKatalog->ustPDBElement(m_pDataElement->polPDB());//Передаем указатель на БД из класса в класс.
    m_pDataKatalog->ustPDBDannie(m_pDataDannie->polPDB());//Передаем указатель на БД из класса в класс.
    //---debug---//
    connect(	m_pDataTitul,
				SIGNAL(signalDebug(QString)),
				this,
				SLOT(slotDebug(QString)));//Связываем сигнал ошибки со слотом принимающим ошибку.
	connect(	m_pDataSpisok,
				SIGNAL(signalDebug(QString)),
				this,
				SLOT(slotDebug(QString)));//Связываем сигнал ошибки со слотом принимающим ошибку.
	connect(	m_pDataElement,
				SIGNAL(signalDebug(QString)),
				this,
				SLOT(slotDebug(QString)));//Связываем сигнал ошибки со слотом принимающим ошибку.
    connect(	m_pDataDannie,
                SIGNAL(signalDebug(QString)),
                this,
                SLOT(slotDebug(QString)));//Связываем сигнал ошибки со слотом принимающим ошибку.
    connect(	m_pDataPlan,
                SIGNAL(signalDebug(QString)),
                this,
                SLOT(slotDebug(QString)));//Связываем сигнал ошибки со слотом принимающим ошибку.
    connect(	m_pDataKatalog,
                SIGNAL(signalDebug(QString)),
                this,
                SLOT(slotDebug(QString)));//Связываем сигнал ошибки со слотом принимающим ошибку.
    connect(	m_pPdfPoisk,
                SIGNAL(signalDebug(QString)),
                this,
                SLOT(slotDebug(QString)));//Связываем сигнал ошибки со слотом принимающим ошибку.
    //---сигналы-и-слоты---//
    connect(	m_pDataDannie,
                SIGNAL(signalFileDialogCopy(bool)),
                this,
                SLOT(slotFileDialogCopy(bool)));//Связываем сигнал статуса скопированного документа в Проводни
    connect(	m_pDataPlan,
                SIGNAL(signalFileDialogCopy(bool)),
                this,
                SLOT(slotFileDialogCopy(bool)));//Связываем сигнал статуса скопированного документа в Проводни
    connect(	m_pDataKatalog,
                SIGNAL(signalKatalogCopy(bool)),
                this,
                SLOT(slotKatalogCopy(bool)));//Связываем сигнал статуса скопированного документа в Каталог
    connect(	m_pDataKatalog,
                SIGNAL(signalKatalogDocCopy(QString)),
                this,
                SLOT(slotKatalogDocCopy(QString)));//Связываем сигнал пути скопированного документа в Каталог
    m_pDataTitul->dbStart();//Записываем первоначальные данные в БД.
    m_pDataSpisok->dbStart();//Записываем первоначальные данные в БД.
    m_pDataElement->dbStart();//Записываем первоначальные данные в БД.
    m_pDataDannie->dbStart();//Записываем первоначальные данные в БД.
    m_pDataPlan->ustFileDialogPut(m_pFileDialog->polFileDialogPut());//Задаём путь домашнего каталога на старт
    m_pdcclass = new DCClass;//Создаём динамический указатель на класс часто используемых методов.
	m_pTimerDebug = new QTimer();//Указатель на QTimer для Debug
	m_pTimerDebug->setInterval(1000);//Интервал прерывания 1000 мс (1с).
	m_untDebugSec = 0;//Обнуляем счётчик секунд.
	connect( 	m_pTimerDebug,
				SIGNAL(timeout()),
				this,
				SLOT(slotTimerDebug()));//При сигнале на прерывание таймера, запускаем слот таймера.
    //---чтение-настроек-из-реестра---//
    polReestr();//Читаем настройки из реестра.
    privestPerevodchik();//ставим переводчик до создания движка QML и загрузки qml.
}
DCCppQml::~DCCppQml(){//Деструктор.
//////////////////////////////
//--- Д Е С Т Р У К Т О Р---//
//////////////////////////////
    ustReestr();//При закрытии программы записываем настройки программы
	delete m_pDataTitul;//Удаляем указатель.
    m_pDataTitul = nullptr;//Указатель на класс Списка c БД обнуляем.
	delete m_pDataSpisok;//Удаляем указатель.
    m_pDataSpisok = nullptr;//Указатель на класс Списка c БД обнуляем.
    delete m_pDataElement;//Удаляем указатель.
    m_pDataElement = nullptr;//Указатель на класс Элементов c БД обнуляем.
    delete m_pDataDannie;//Удаляем указатель.
    m_pDataDannie = nullptr;//Указатель на класс Данных c БД обнуляем.
    delete m_pDataKatalog;//Удаляем указатель.
    m_pDataKatalog = nullptr;//Указатель на класс Каталог с БД обнуляем.
    delete m_pDataPlan;//Удаляем указатель.
    m_pDataPlan = nullptr;//Указатель на таблицу Данных в БД обнуляем.
    delete m_pFileDialog;//Удаляем указатель.
    m_pFileDialog = nullptr;//Указатель на Проводник в БД обнуляем.
    delete m_pPdfPoisk;//Удаляем указатель.
    m_pPdfPoisk = nullptr;//Указатель на Pdf поиск обнуляем.
	delete m_pTimerDebug;//Удаляем указатель на таймер.
	m_pTimerDebug = nullptr;//Обнуляем указатель на таймер отладки.
	delete m_pdcclass;//Удаляем указатель.
	m_pdcclass = nullptr;//Обнуляем указатель
    delete m_pdclogger;//Удаляем указатель.
    m_pdclogger = nullptr;//Обнуляем указатель.
}

void DCCppQml::ustReestr(){//Запись настроек программы
/////////////////////////////////////////////////////////////
//---З А П И С Ь   Н А С Т Р О Е К   П Р И Л О Ж Е Н И Я---//
/////////////////////////////////////////////////////////////
    m_pSttReestr->beginGroup("/Nastroiki");//Открываем группу /Настройки
    m_pSttReestr->setValue("/visota_okna", m_untHeight);//Записываем высоту окна
    m_pSttReestr->setValue("/shirina_okna", m_untWidth);//Записываем ширину окна
    m_pSttReestr->setValue("/y_okna", m_untY);//Записываем y координату окна
    m_pSttReestr->setValue("/x_okna", m_untX);//Записываем x координату окна
    m_pSttReestr->setValue("/pdf_mentor", m_blPdfMentor);//Записываем просмотрщик pdf документов.
    m_pSttReestr->setValue("/app_redaktor", m_blAppRedaktor);//Записываем флаг Редактора вкл/выкл.
    m_pSttReestr->setValue("/shrift", m_untShrift);//Записываем размер Шрифта 0-мал, 1-средний, 2-большой.
    m_pSttReestr->setValue("/katalog_put", QDir::toNativeSeparators(m_strKatalogPut));//Путь каталога
    //Запись ширины боковой панели DCPdfSidebar.qml.
    m_pSttReestr->setValue("/shirina_sidebar", m_untSidebarWidth);
    m_pSttReestr->setValue("/shirina_instrukciya", m_rlInstrukciyaShirina);//Коэф.ширины панели StrInstrukciya
    m_pSttReestr->setValue("/yazik", m_strYazik);//язык интерфейса.
    m_pSttReestr->endGroup();//Закрываем группу /Настройки
}
void DCCppQml::polReestr(){//Чтение настроек программы
/////////////////////////////////////////////////////////////
//---Ч Т Е Н И Е   Н А С Т Р О Е К   П Р И Л О Ж Е Н И Я---//
/////////////////////////////////////////////////////////////
    m_pSttReestr->beginGroup("/Nastroiki");//Открываем группу /Настройки
    m_untHeight = m_pSttReestr->value("/visota_okna", 480).toUInt();//Читаем высоту окна, по умолчанию 480
    m_untWidth = m_pSttReestr->value("/shirina_okna", 640).toUInt();//Читаем ширину окна, по умолчанию 640
    m_untY = m_pSttReestr->value("/y_okna", 0).toUInt();//Читаем Y координату окна, по умолчанию 0
    m_untX = m_pSttReestr->value("/x_okna", 0).toUInt();//Читаем X координату окна, по умолчанию 0
    m_blPdfMentor = m_pSttReestr->value("/pdf_mentor", true).toBool();//Просмотрщик документов, по умол 1
#ifdef Q_OS_ANDROID
    m_blPdfMentor = true;//На Android собственный просмотрщик PDF всегда включён .
#endif
    if (QSysInfo::productType().compare(QStringLiteral("auroraos"), Qt::CaseInsensitive) == 0)
        m_blPdfMentor = true;//На Авроре собственный просмотрщик PDF всегда включён .
    m_blAppRedaktor = m_pSttReestr->value("/app_redaktor", true).toBool();//Читаем флаг редактора, по умол 1
    m_untShrift = m_pSttReestr->value("/shrift", 1).toUInt();//Читаем шрифт, по умол 1-средний
    m_strKatalogPut = m_pSttReestr->value("/katalog_put", QDir::toNativeSeparators(m_strDomPut)).toString();
    //Ширина DCPdfSidebar,по умолчанию330.
    m_untSidebarWidth = m_pSttReestr->value("/shirina_sidebar", 330).toUInt();
    m_rlInstrukciyaShirina = m_pSttReestr->value("/shirina_instrukciya", 0.3).toDouble();
    //Проверка прочитанного: старое приложение писало пиксели (например 330).
    if(m_rlInstrukciyaShirina > 0.5){//Если значение больше положенного максимума, то...
        m_rlInstrukciyaShirina = 0.5;//Ограничиваем максимумом боковой панели.
        m_pSttReestr->setValue("/shirina_instrukciya", m_rlInstrukciyaShirina);//Пишем 0.5 в реестр.
    }
    //Язык интерфейса. При первом запуске (ключа нет) определяем по системной
    //локали и сразу записываем в реестр: ru - если локаль русская, иначе en.
    m_strYazik = m_pSttReestr->value("/yazik", QString()).toString().toLower();//Читаем язык интерфейса.
    if(m_strYazik.isEmpty()){//Записи о языке ещё нет - это первый запуск.
        m_strYazik = (QLocale::system().language() == QLocale::Russian)
                     ? QStringLiteral("ru") : QStringLiteral("en");//Выбор по системной локали.
        m_pSttReestr->setValue("/yazik", m_strYazik);//Сразу пишем язык в реестр.
    }
    if(m_strYazik != QStringLiteral("en"))//прочих языков нет - считаем русским.
        m_strYazik = QStringLiteral("ru");
    m_pSttReestr->endGroup();//Закрываем группу /Настройки
}
void DCCppQml::ustQmlEngine(QQmlEngine* pQmlEngine){//сохраняем движок QML.
///////////////////////////////////////////////////
//---С О Х Р А Н Е Н И Е   Д В И Ж К А   Q M L---//
///////////////////////////////////////////////////
    m_pQmlEngine = pQmlEngine;//Указатель нужен для retranslate при смене языка.
}
void DCCppQml::ustStrYazik(const QString& strYazik){//смена языка интерфейса.
/////////////////////////////////////////////////////
//---С М Е Н А   Я З Ы К А   И Н Т Е Р Ф Е Й С А---//
/////////////////////////////////////////////////////
    QString strNovyj = strYazik.toLower();//"EN" и "en" - одно значение.
    if(strNovyj != QStringLiteral("en"))//прочих языков нет - всё остальное русский.
        strNovyj = QStringLiteral("ru");
    if(strNovyj == m_strYazik)//Язык не меняется - выходить без сигналов.
        return;
    m_strYazik = strNovyj;//Запоминаем новый язык интерфейса.
    privestPerevodchik();//Меняем переводчик и переоцениваем тексты страниц.
    m_pSttReestr->beginGroup("/Nastroiki");//Открываем группу /Настройки
    m_pSttReestr->setValue("/yazik", m_strYazik);//Записываем язык интерфейса в реестр.
    m_pSttReestr->endGroup();//Закрываем группу /Настройки
    emit strYazikChanged();//Излучаем сигнал об изменении языка.
}
void DCCppQml::privestPerevodchik(){//установка/снятие QTranslator по strYazik.
///////////////////////////////////////////////////
//---У С Т А Н О В К А   П Е Р Е В О Д Ч И К А---//
///////////////////////////////////////////////////
    if(m_pPerevodchik){//Переводчик установлен - снять и удалить перед установкой нового.
        qApp->removeTranslator(m_pPerevodchik);//Снимаем переводчик с приложения.
        m_pPerevodchik->deleteLater();//Помечаем объект переводчика на удаление.
        m_pPerevodchik = nullptr;//Обнуляем указатель.
    }
    if(m_strYazik == QStringLiteral("en")){//английский интерфейс.
        QTranslator* pPerevod = new QTranslator(qApp);//Родитель - приложение.
        if(pPerevod->load(QStringLiteral(":/i18n/mentor_en.qm"))){//Перевод, вшитый в qrc.
            qApp->installTranslator(pPerevod);//Устанавливаем переводчик.
            m_pPerevodchik = pPerevod;//Запоминаем установленный переводчик.
        } else {//.qm не загрузился - откат на русский.
            delete pPerevod;//Удаляем неиспользованный объект переводчика.
            m_strYazik = QStringLiteral("ru");
        }
    }
    if(m_pQmlEngine)//Движок подключён - переоценить qsTr-привязки страниц с новым переводчиком.
        m_pQmlEngine->retranslate();
}
void DCCppQml::setUntHeight(const uint& untHeight) {//Изменяем высоту окна приложения.
///////////////////////////////////////////////////
//---И З М Е Н Е Н И Е   В Ы С О Т Ы   О К Н А---//
///////////////////////////////////////////////////
    if(untHeight != m_untHeight){//Если не равны значения, то...
        m_untHeight = untHeight;//Приравниваем.
        emit untHeightChanged();//Излучаем сигнал об изменении аргумента.
    }
}
void DCCppQml::setUntWidth(const uint& untWidth) {//Изменяем ширину окна приложения.
///////////////////////////////////////////////////
//---И З М Е Н Е Н И Е   Ш И Р И Н У   О К Н А---//
///////////////////////////////////////////////////
    if(untWidth != m_untWidth){//Если не равны значения, то...
        m_untWidth = untWidth;//Приравниваем.
        emit untWidthChanged();//Излучаем сигнал об изменении аргумента.
    }
}
void DCCppQml::setUntY(const uint& untY) {//Изменяем Y координату окна приложения.
/////////////////////////////////////////
//---И З М Е Н Е Н И Е   Y   О К Н А---//
/////////////////////////////////////////
    if(untY != m_untY){//Если не равны значения, то...
        m_untY = untY;//Приравниваем.
        emit untYChanged();//Излучаем сигнал об изменении аргумента.
    }
}
void DCCppQml::setUntX(const uint& untX) {//Изменяем X координату окна приложения.
/////////////////////////////////////////
//---И З М Е Н Е Н И Е   X   О К Н А---//
/////////////////////////////////////////
    if(untX != m_untX){//Если не равны значения, то...
        m_untX = untX;//Приравниваем.
        emit untXChanged();//Излучаем сигнал об изменении аргумента.
    }
}
void DCCppQml::setBlPdfMentor(const bool& blPdfMentor){//Изменяем просмотрщик pdf документов.
///////////////////////////////////////////////////////////////////////
//---И З М Е Н Я Е М   П Р О С М О Т Р Щ И К   Д О К У М Е Н Т О В---//
///////////////////////////////////////////////////////////////////////
    if (blPdfMentor != m_blPdfMentor){//Если не равны значения, то...
        m_blPdfMentor = blPdfMentor;//Приравниваем.
		m_pSttReestr->beginGroup("/Nastroiki");//Открываем группу /Настройки
		m_pSttReestr->setValue("/pdf_mentor", m_blPdfMentor);//Записываем просмотрщик pdf документов.
		m_pSttReestr->endGroup();//Закрываем группу /Настройки
        emit blPdfMentorChanged();//Излучаем сигнал об изменении аргумента.
    }
}
void DCCppQml::setBlAppRedaktor(const bool& blAppRedaktor){//Изменяем флаг редактора вкл/выкл.
///////////////////////////////////////////////////////
//---И З М Е Н Я Е М   Ф Л А Г   Р Е Д А К Т О Р А---//
///////////////////////////////////////////////////////
    if (blAppRedaktor != m_blAppRedaktor){//Если не равны значения, то...
        m_blAppRedaktor = blAppRedaktor;//Приравниваем.
		m_pSttReestr->beginGroup("/Nastroiki");//Открываем группу /Настройки
		m_pSttReestr->setValue("/app_redaktor", m_blAppRedaktor);//Записываем флаг Редактора вкл/выкл.
		m_pSttReestr->endGroup();//Закрываем группу /Настройки
        emit blAppRedaktorChanged();//Излучаем сигнал об изменении аргумента.
    }
}
void DCCppQml::setUntShrift(const uint& untShrift){//Изменяем значение шрифта.
/////////////////////////////////////////////////////////
//---И З М Е Н Я Е М   З Н А Ч Е Н И Е   Ш Р И Ф Т А---//
/////////////////////////////////////////////////////////
    if((untShrift < 0) && (untShrift > 2)){//Если размер шрифта в этих значениях, то...
        qdebug(tr("Размер шрифта имеет неверное значение."));
    }
    else{//Если нет, то...
        if (untShrift != m_untShrift){//Если не равны значения, то...
            m_untShrift = untShrift;//Приравниваем.
			m_pSttReestr->beginGroup("/Nastroiki");//Открываем группу /Настройки
			m_pSttReestr->setValue("/shrift", m_untShrift);//Записываем Шрифт 0-мал, 1-средний, 2-большой.
			m_pSttReestr->endGroup();//Закрываем группу /Настройки
            emit untShriftChanged();//Излучаем сигнал об изменении аргумента.
        }
    }
}
void DCCppQml::setStrKatalogPut(const QString &strKatalogPut){//Изменяем путь сохранения каталога.
 ////////////////////////////////////////////////////
//---И З М Е Н Я Е М   П У Т Ь   К А Т А Л О Г А---//
/////////////////////////////////////////////////////

    if(strKatalogPut.isEmpty()){//Если путь каталога пустой, то...
        qdebug(tr("Путь к сохранению каталога документов пустой."));
    }
    else{//Если нет, то...
        if (strKatalogPut != m_strKatalogPut){//Если не равны значения, то...
            m_strKatalogPut = strKatalogPut;//Приравниваем.
			m_pSttReestr->beginGroup("/Nastroiki");//Открываем группу /Настройки
			m_pSttReestr->setValue("/katalog_put", QDir::toNativeSeparators(m_strKatalogPut));//путь каталога
			m_pSttReestr->endGroup();//Закрываем группу /Настройки
            emit strKatalogPutChanged();//Излучаем сигнал об изменении аргумента.
        }
    }
}
void DCCppQml::setUntSidebarWidth(const uint &untSidebarWidth){//Изменяем размер боковой панели.
 ////////////////////////////////////////////////////////////////////
//---И З М Е Н Я Е М   Ш И Р И Н У   Б О К О В О Й   П А Н Е Л И---//
/////////////////////////////////////////////////////////////////////
    if(untSidebarWidth >= 220){//Если значение больше или равно минимальному размеру боковой панели, то...
        if (untSidebarWidth != m_untSidebarWidth){//Если не равны значения, то...
            m_untSidebarWidth = untSidebarWidth;//Приравниваем.
            emit untSidebarWidthChanged();//Излучаем сигнал об изменении аргумента.
        }
    }
}
void DCCppQml::setRlInstrukciyaShirina(const double &rlInstrukciyaShirina){//Изменяем коэф. ширины панели.
 //////////////////////////////////////////////////////////////////////////
//---И З М Е Н Я Е М   Ш И Р И Н У   П А Н Е Л И   И Н С Т Р У К Ц И Й---//
///////////////////////////////////////////////////////////////////////////
    double rlNovi = qBound(0.2, rlInstrukciyaShirina, 0.5);//Кламп коэффициента в 0.2-0.5.
    if (rlNovi != m_rlInstrukciyaShirina){//Если не равны значения, то...
        m_rlInstrukciyaShirina = rlNovi;//Приравниваем.
        emit rlInstrukciyaShirinaChanged();//Излучаем сигнал об изменении аргумента.
    }
}
QString DCCppQml::strTitul(){//Получить имя Титула.
///////////////////////////////////////////////
//---П О Л У Ч И Т Ь   И М Я   Т И Т У Л А---//
///////////////////////////////////////////////
    QString strTitul = m_pDataTitul->polTitul();
    m_strTitul = strTitul;
    return m_strTitul;
}
void DCCppQml::setStrTitul(const QString& strTitulNovi) {//Переименование имени Титула.
///////////////////////////////////////////////////////////////
//---П Е Р Е И М Е Н О В А Н И Е   И М Е Н И   Т И Т У Л А---//
///////////////////////////////////////////////////////////////
    if(m_pdcclass->isEmpty(strTitulNovi))//Если пустая строка, то...
        return;//Выходим из метода, ничего не делая.
	else{
        QString strTitulRed = redaktorTexta(strTitulNovi);//Редактируем текст по стандартам приложения.
        if(m_strTitul != strTitulRed){//Если имена титулов не совпадают, то...
            if(m_pDataTitul->renTitul(strTitulRed)){//Если имя Титула записалось успешно, то...
                qdebug(tr("Переименован титул: ") + m_strTitul + "->" + strTitulRed);//Запись в логи.
				emit strTitulChanged();//Излучаем сигнал об изменении аргумента.
            }
		}
	}
}
QString DCCppQml::strTitulOpisanie() {//Получить описание Титула.
/////////////////////////////////////////////////////////
//---П О Л У Ч И Т Ь   О П И С А Н И Е   Т И Т У Л А---//
/////////////////////////////////////////////////////////
	QString strTitulOpisanie = m_pDataTitul->polTitulOpisanie();
	m_strTitulOpisanie = strTitulOpisanie;
    return m_strTitulOpisanie;
}
void DCCppQml::setStrTitulOpisanie(const QString& strTitulOpisanieNovi) {//Переименование описание Титула.
/////////////////////////////////////////////////////////////////////
//---П Е Р Е И М Е Н О В А Н И Е   О П И С А Н И Е   Т И Т У Л А---//
/////////////////////////////////////////////////////////////////////
    QString strTitulOpisanieRed = m_pdcclass->sql_encode(strTitulOpisanieNovi);//Удаляем sql инекции.
    if(m_strTitulOpisanie != strTitulOpisanieRed){//Если описание титулов не совпадают, то...
        if(m_pDataTitul->renTitulOpisanie(strTitulOpisanieRed)){//Если описание Титула записалось успешно
            m_strTitulOpisanie = strTitulOpisanieRed;
            qdebug(tr("Новая запись в описании заголовка."));
            emit strTitulOpisanieChanged();//Излучаем сигнал об изменении аргумента.
        }
    }
}
QString DCCppQml::strSpisok() {//Получить элемента Списка.
///////////////////////////////////////////////////////
//---П О Л У Ч И Т Ь   Э Л Е М Е Н Т   С П И С К А---//
///////////////////////////////////////////////////////
    return m_strSpisok;
}
void DCCppQml::setStrSpisok(const QString& strSpisokNovi) {//Изменение элемента списка.
///////////////////////////////////////////////////////////
//---И З М Е Н Е Н И Е   Э Л Е М Е Н Т А   С П И С К А---//
///////////////////////////////////////////////////////////
    if(strSpisokNovi != m_strSpisok)//Если элемент списка не равен выбранному до этого, то...
		m_strSpisok = strSpisokNovi;//Приравниваем.
    emit strSpisokChanged();//Излучаем сигнал об изменении аргумента. ТУТ этот сигнал. Не важно изменение.
}
bool DCCppQml::delStrSpisok(QString strSpisokKod){//Удалить Список по коду.
/////////////////////////////////////
//---У Д А Л И Т Ь   С П И С О К---//
/////////////////////////////////////
    quint64 ullSpisokKod = strSpisokKod.toULongLong();//строку в число.
    QStringList slsElementKod = m_pDataElement->polElementKodi(ullSpisokKod);//Получить кода.
    quint64 ullKolichestvo = slsElementKod.size();//Размер списка.
    for(quint64 ullShag = 0; ullShag < ullKolichestvo; ullShag++){//Перебираем таблицы для удаления.
        quint64 ullElementKod = slsElementKod[ullShag].toULongLong();//Преобразуем строку в число из списка.
        if(m_pDataDannie->udalDannieFaili(ullSpisokKod, ullElementKod)){//Если удалили файлы Элем.
            if(m_pDataDannie->udalDannieTablicu(ullSpisokKod, ullElementKod)){//Удаляем таблицу Элемента,успех
                if(!m_pDataElement->udalElementDB(ullSpisokKod, ullElementKod)){//Если ошибка Удаления в БД
                    qdebug(tr("Ошибка удаления элемента."));
                    return false;//Ошибка удаления.
                }
            }
            else{//Если удаление таблицы не совершено, то...
                qdebug(tr("Ошибка удаления таблицы выбранного элемента."));
                return false;//Ошибка удаления.
            }
        }
        else{//Если удаление Документов элемента не совершено, то...
            qdebug(tr("Ошибка удаления данных выбранного элемента."));
            return false;//Ошибка удаления.
        }
    }
    if(m_pDataDannie->udalDannieFail(ullSpisokKod)){//Если удалили файлы Плана Списка.
        if(m_pDataElement->udalElementTablicu(ullSpisokKod)){//Если таблица удалилась успешно, то...
            if(m_pDataSpisok->udalSpisokDB(ullSpisokKod)){
                emit strSpisokDBChanged();//Излучаем сигнал об изменении аргумента.
                return true;//Успешно всё удалили
            }
            else//Если ошибка при удалении списка, то...
                qdebug(tr("Ошибка удаления списка."));
        }
    }
    return false;//Ошибка удаление Списка.
}
QString DCCppQml::strSpisokDB() {//Возвратить JSON строку Списка.
/////////////////////////////////////////////////
//---П О Л У Ч И Т Ь   J S O N   С П И С К А---//
/////////////////////////////////////////////////
    m_strSpisokDB = m_pDataSpisok->polSpisokJSON();//Считываем строку JSON, приравниваем её к переменной.
    bool blPerviNovi = m_pDataSpisok->polSpisokPervi();//Первый в списке или нет? Строчка обязательна тут.
    if (blPerviNovi != m_blSpisokPervi){//Флаг изменился, например создали первый элемент списка.
        m_blSpisokPervi = blPerviNovi;//Приравниваем новый флаг.
        emit blSpisokPerviChanged();//Иначе QML не пересчитает ntSortFixed .
    }
    return m_strSpisokDB;//И только после этого возвращаем её, это важно.
}
void DCCppQml::setStrSpisokDB(const QString& strSpisokNovi) {//Запись элемента Списка в БД.
/////////////////////////////////////////////////////
//---З А П И С Ь   Э Л Е М Е Н Т А   С П И С К А---//
/////////////////////////////////////////////////////
	if(m_pdcclass->isEmpty(strSpisokNovi))//Если пустая строка, то...
        return;//Выходим из метода, ничего не делая.
	else{
        QString strSpisokRed = redaktorTexta(strSpisokNovi);//Редактируем текст по стандартам приложения.
		QStringList slsSpisok = m_pDataSpisok->polSpisok();//Получить список всех элементов Списка.
        for(int ntShag = 0; ntShag<slsSpisok.size(); ntShag++){//Проверка на одинаковые имена элементов
            if(slsSpisok[ntShag] == strSpisokRed){
                qdebug(tr("Список с таким именем уже существует."));
				return;
			}
		}
        if(m_pDataSpisok->ustSpisok(strSpisokRed)){//Если элемент списка записался успешно, то...
            qdebug(tr("Создан список: ") + strSpisokRed);//В логи запись.
        	emit strSpisokDBChanged();//Излучаем сигнал об изменении аргумента.
		}
	}
}
bool DCCppQml::renStrSpisokDB(QString strSpisok, QString strSpisokNovi){//Переимен. элемент Списка
/////////////////////////////////////////////////////////////////
//---П Е Р Е И М Е Н О В А Т Ь   Э Л Е М Е Н Т   С П И С К А---//
/////////////////////////////////////////////////////////////////
	if(m_pdcclass->isEmpty(strSpisokNovi)){//Если пустая строка, то...
		return false;//Отмена.
	}
	else{
		strSpisokNovi = redaktorTexta(strSpisokNovi);//Редактируем текст по стандартам приложения.
		QStringList slsSpisok = m_pDataSpisok->polSpisok();//Получить список всех элементов Списка.
        for(int ntShag = 0; ntShag<slsSpisok.size(); ntShag++){//Проверка на одинаковые имена элементов
            if(slsSpisok[ntShag] == strSpisokNovi){
                qdebug(tr("Список с таким именем уже существует."));
				return false;//Отмена.
			}
		}
		if(m_pDataSpisok->renSpisok(strSpisok, strSpisokNovi))//Если элемент списка записался успешно, то...
        	emit strSpisokDBChanged();//Излучаем сигнал об изменении аргумента.
		else
			return false;//Отмена.
	}
	return true;//Успех.
}
quint64 DCCppQml::ullSpisokKod(){//Возвращает Код элемента Списка.
///////////////////////////////////////////////
//---П О Л У Ч И Т Ь   К О Д   С П И С К А---//
///////////////////////////////////////////////
	return m_ullSpisokKod;
}
void DCCppQml::setUllSpisokKod(const quint64 ullSpisokKodNovi){//Изменить код списка.
///////////////////////////////////////////////////
//---У С Т А Н О В И Т Ь   К О Д   С П И С К А---//
///////////////////////////////////////////////////
    if (ullSpisokKodNovi<0)//Если номер меньше 0, то...
		qdebug("DCCppQml::setUllSpisokKod(quint64): quint64 меньше 0.");
	else {//Иначе...
		if (m_ullSpisokKod != ullSpisokKodNovi){//Если не равны параметры, то...
			m_ullSpisokKod = ullSpisokKodNovi;
			emit ullSpisokKodChanged();//Сигнал о том, что код списка изменился.
		}
	}
}
QString DCCppQml::strSpisokOpisanie(){//Возвращает Описание элемента Списка
/////////////////////////////////////////////////////////////
//---П О Л У Ч И Т Ь   О П И С А Н И Е   Э Л Е М Е Н Т А---//
/////////////////////////////////////////////////////////////
	//Используем статическую переменную, чтоб минимизировать обращение к БД.
	static uint stullSpisokKod = 0;//Статическая переменная, запоминает данные, и не обнуляется.
	if(stullSpisokKod != m_ullSpisokKod){//Если коды списка разные, то...
		m_strSpisokOpisanie = m_pDataSpisok->polSpisokOpisanie(m_ullSpisokKod);//По Коду читаем Описание.
		stullSpisokKod = m_ullSpisokKod;//Присваеваем статической переменной Код Описания Списка.
	}
	return m_strSpisokOpisanie;//Возвращаем считаное или не считаное из БД Описание.
}
void DCCppQml::setStrSpisokOpisanie(const QString& strSpisokOpisanieNovi){//Изменить описание списка.
///////////////////////////////////////////////////////////////
//---И З М Е Н Е Н И Е   О П И С А Н И Я   Э Л Е М Е Н Т А---//
///////////////////////////////////////////////////////////////
    QString strSpisokOpisanieRed = m_pdcclass->sql_encode(strSpisokOpisanieNovi);//Удаляем sql инекции.
    if(strSpisokOpisanieRed != m_strSpisokOpisanie){//Если Описания разные, то...
        if(m_pDataSpisok->ustSpisokOpisanie(m_ullSpisokKod, strSpisokOpisanieRed)){//Записалось Описание,то
            m_strSpisokOpisanie = strSpisokOpisanieRed;//Новое описание присвоили.
            qdebug("Новая запись в описании списка.");
			emit strSpisokOpisanieChanged();//Сигнал о том, что описание поменялось.
		}
	}
}
void DCCppQml::ustSpisokSortDB(const QVariantList &jsonSpisok){//Установить отсортированные Списки в БД
/////////////////////////////////////////////////////////////////////////
//---У С Т А Н О В И Т Ь   О Т С О Р Т И Р О В А Н Ы Й   С П И С О К---//
/////////////////////////////////////////////////////////////////////////
    if(!m_pDataSpisok->renSpisok(jsonSpisok))
        qdebug("Ошибка записи данных при сортировке в базу данных.");
}
QString DCCppQml::strElement() {//Получить элемент.
/////////////////////////////////////////
//---П О Л У Ч И Т Ь   Э Л Е М Е Н Т---//
/////////////////////////////////////////
    return m_strElement;
}
void DCCppQml::setStrElement(const QString& strElementNovi) {//Изменение элемента.
/////////////////////////////////////////////
//---И З М Е Н Е Н И Е   Э Л Е М Е Н Т А---//
/////////////////////////////////////////////
    if(strElementNovi != m_strElement)//Если элемент не равен выбранному до этого, то...
		m_strElement = strElementNovi;//Приравниваем.
    emit strElementChanged();//Излучаем сигнал об изменении аргумента. ТУТ эта строка, не важно изменение.
}
bool DCCppQml::delStrElement(QString strElementKod){//Удалить Элемент по коду.
///////////////////////////////////////
//---У Д А Л И Т Ь   Э Л Е М Е Н Т---//
///////////////////////////////////////
    quint64 ullElementKod =  strElementKod.toULongLong();//Преобразуем строку в число.
    if(m_pDataDannie->udalDannieFaili(m_ullSpisokKod, ullElementKod)){//Если удалили файлы Элем.
        if(m_pDataDannie->udalDannieTablicu(m_ullSpisokKod, ullElementKod)){//Удаляем таблицу Элемента, успех.
            if(m_pDataElement->udalElementDB(m_ullSpisokKod, ullElementKod)){//Удаляем в БД Элемент.
                emit strElementDBChanged();//Удалили данные из БД, необходимо обновить отрисовку Элемента.
                return true;//Успешное удаление.
            }
            else//Если ошибка удаления Элемента в БД, то...
                qdebug(tr("Ошибка удаления элемента."));
        }
        else//Если удаление таблицы не совершено, то...
            qdebug(tr("Ошибка удаления таблицы выбранного элемента."));
    }
    else//Если удаление Документов элемента не совершено, то...
        qdebug(tr("Ошибка удаления данных выбранного элемента."));
    return false;//Ошибка удаления.
}
QString DCCppQml::strElementDB() {//Возвратить JSON строку Элементов.
///////////////////////////////////////////////////////
//---П О Л У Ч И Т Ь   J S O N   Э Л Е М Е Н Т О В---//
///////////////////////////////////////////////////////
    m_strElementDB = m_pDataElement->polElementJSON(m_ullSpisokKod);//Считываем строку JSON.
    bool blPerviNovi = m_pDataElement->polElementPervi();//Первый элемент или нет? Строчка обязательна тут.
    if (blPerviNovi != m_blElementPervi){//Флаг изменился, например создали первый элемент списка.
        m_blElementPervi = blPerviNovi;//Приравниваем новый флаг.
        emit blElementPerviChanged();//Иначе QML не пересчитает ntSortFixed .
    }
    return m_strElementDB;//И только после этого возвращаем её, это важно.
}
void DCCppQml::setStrElementDB(const QString& strElementNovi) {//Запись Элемента в БД.
///////////////////////////////////////
//---З А П И С Ь   Э Л Е М Е Н Т А---//
///////////////////////////////////////
	if(m_pdcclass->isEmpty(strElementNovi))//Если пустая строка, то...
        return;//Выходим из метода, ничего не делая.
	else{
        QString strElementRed = redaktorTexta(strElementNovi);//Редактируем текст по стандартам приложения.
        QStringList slsElement = m_pDataElement->polElement(m_ullSpisokKod);//Получить список всех Элементов.
        for(int ntShag = 0; ntShag<slsElement.size(); ntShag++){//Проверка на одинаковые имена элементо
            if(slsElement[ntShag] == strElementRed){
                qdebug(tr("Элемент с таким именем уже существует."));
				return;
			}
		}
        if(m_pDataElement->ustElement(m_ullSpisokKod, strElementRed)){//Если элемент списка записался успешно
            qdebug(tr("Создан элемент: ") + strElementRed);//В логи запись
        	emit strElementDBChanged();//Излучаем сигнал об изменении списка Элементов.
		}
    }
}
bool DCCppQml::renStrElementDB(QString strElement, QString strElementNovi) {//Переимен. Элемент
///////////////////////////////////////////////////
//---П Е Р Е И М Е Н О В А Т Ь   Э Л Е М Е Н Т---//
///////////////////////////////////////////////////
    if(m_pdcclass->isEmpty(strElementNovi)) {//Если пустая строка, то...
        return false;//Отмена.
    }
    else {
        strElementNovi = redaktorTexta(strElementNovi);//Редактируем текст по стандартам приложения.
        QStringList slsElement = m_pDataElement->polElement(m_ullSpisokKod);//Получить список всех Элементов.
        for(int ntShag = 0; ntShag<slsElement.size(); ntShag++){//Проверка на одинаковые имена элементов
            if(slsElement[ntShag] == strElementNovi) {
                qdebug(tr("Элемент с таким именем уже существует."));
                return false;//Отмена.
            }
        }
        if(m_pDataElement->renElement(m_ullSpisokKod, strElement, strElementNovi))//элемент записался успешно.
            emit strElementDBChanged();//Излучаем сигнал об изменении Элемента в списке.
        else//Если ошибка записи, то...
            return false;//Отмена.
    }
    return true;//Успех.
}
quint64 DCCppQml::ullElementKod(){//Возвращает Код Элемента.
///////////////////////////////////////////////////
//---П О Л У Ч И Т Ь   К О Д   Э Л Е М Е Н Т А---//
///////////////////////////////////////////////////
	return m_ullElementKod;
}
void DCCppQml::setUllElementKod(const quint64 ullElementKodNovi){//Изменить код Элемента.
///////////////////////////////////////////////////////
//---У С Т А Н О В И Т Ь   К О Д   Э Л Е М Е Н Т А---//
///////////////////////////////////////////////////////
	if (ullElementKodNovi<0)//Если номер меньше 0, то...
		qdebug("DCCppQml::setUllElementKod(quint64): quint64 меньше 0.");
	else {//Иначе...
		if (m_ullElementKod != ullElementKodNovi){//Если не равны параметры, то...
			m_ullElementKod = ullElementKodNovi;
            emit ullElementKodChanged();//Сигнал о том, что код Элемента изменился.
		}
	}
}
QString DCCppQml::strElementOpisanie(){//Возвращает Описание Элемента
/////////////////////////////////////////////////////////////
//---П О Л У Ч И Т Ь   О П И С А Н И Е   Э Л Е М Е Н Т А---//
/////////////////////////////////////////////////////////////
	//Используем статическую переменную, чтоб минимизировать обращение к БД.
	static uint stullSpisokKod = 0;//Статическая переменная, запоминает данные, и не обнуляется.
	static uint stullElementKod = 0;//Статическая переменная, запоминает данные, и не обнуляется.
	if((stullSpisokKod != m_ullSpisokKod)||(stullElementKod != m_ullElementKod)){//Если коды списка разные, то
		m_strElementOpisanie = m_pDataElement->polElementOpisanie(m_ullSpisokKod, m_ullElementKod);//Описание.
		stullSpisokKod = m_ullSpisokKod;//Присваеваем статической переменной Код Описания Списка.
		stullElementKod = m_ullElementKod;//Присваеваем статической переменной Код Описания Элемента.
	}
	return m_strElementOpisanie;//Возвращаем считаное или не считаное из БД Описание.
}
void DCCppQml::setStrElementOpisanie(const QString& strElementOpisanieNovi){//Изменить описание Элемента.
///////////////////////////////////////////////////////////////
//---И З М Е Н Е Н И Е   О П И С А Н И Я   Э Л Е М Е Н Т А---//
///////////////////////////////////////////////////////////////
    QString strElementOpisanieRed = m_pdcclass->sql_encode(strElementOpisanieNovi);//Удаляем sql инекции.
    if(strElementOpisanieRed != m_strElementOpisanie){//Если Описания разные, то...
        if(m_pDataElement->ustElementOpisanie(m_ullSpisokKod, m_ullElementKod, strElementOpisanieRed)){
            m_strElementOpisanie = strElementOpisanieRed;//Новое описание присвоили.
            qdebug(tr("Новая запись в описании элемента."));
			emit strElementOpisanieChanged();//Сигнал о том, что описание поменялось.
		}
	}
}
void DCCppQml::ustElementSortDB(const QVariantList &jsonElement){//Установить отсортированные элементы в БД
/////////////////////////////////////////////////////////////////////////////
//---У С Т А Н О В И Т Ь   О Т С О Р Т И Р О В А Н Ы Е   Э Л Е М Е Н Т Ы---//
/////////////////////////////////////////////////////////////////////////////

    //каждый элемент — QVariantMap с ключами "kod", "nomer"
    if(!m_pDataElement->renElement(m_ullSpisokKod, jsonElement))
        qdebug("Ошибка записи данных при сортировке в базу данных.");
}
QString DCCppQml::strDannie(){//Получить Данные.
///////////////////////////////////////
//---П О Л У Ч И Т Ь   Д А Н Н Ы Е---//
///////////////////////////////////////
    return m_strDannie;
}
void DCCppQml::setStrDannie(const QString& strDannieNovi) {//Изменение Данных.
/////////////////////////////////////////
//---И З М Е Н Е Н И Е   Д А Н Н Ы Х---//
/////////////////////////////////////////
	m_strDannie = strDannieNovi;//Приравниваем.
	emit strDannieChanged();//Излучаем сигнал об изменении аргумента.
}
bool DCCppQml::delStrDannie(QString strDannieKod){//Удалить данные по коду
/////////////////////////////////////
//---У Д А Л И Т Ь   Д А Н Н Ы Е---//
/////////////////////////////////////
    if(m_pDataDannie->udalDannieDB(m_ullSpisokKod, m_ullElementKod, strDannieKod.toULongLong())){//Если удален
        emit strDannieDBChanged();//Излучаем сигнал, чтоб обновился список Данных, после удаления.
        return true;//Успех удаления записи из БД и Документа.
    }
    return false;//Ошибка удаления записи из БД и Документа.

}
QString DCCppQml::strDannieDB() {//Возвратить JSON строку с Данными.
/////////////////////////////////////////////////
//---П О Л У Ч И Т Ь   J S O N   Д А Н Н Ы Е---//
/////////////////////////////////////////////////
    m_strDannieDB = m_pDataDannie->polDannieJSON(m_ullSpisokKod, m_ullElementKod);//Считываем строку JSON.
    bool blPerviNovi = m_pDataDannie->polDanniePervi();//Первые Данные или нет? Строчка обязательна тут.
    if (blPerviNovi != m_blDanniePervi){//Флаг изменился, например создали первый документ.
        m_blDanniePervi = blPerviNovi;//Приравниваем новый флаг.
        emit blDanniePerviChanged();//Иначе QML не пересчитает ntSortFixed .
    }
    return m_strDannieDB;//И только после этого возвращаем её, это важно.
}
void DCCppQml::setStrDannieDB(const QString& strImyaFaila) {//Запись Данных в БД.Пользуйся copyDannie(QString)
///////////////////////////////////
//---З А П И С Ь   Д А Н Н Ы Х---//
///////////////////////////////////
    if(m_pdcclass->isEmpty(strImyaFaila)){//Если пустая строка, то...
        qdebug(tr("Нельзя сохранить пустые данные."));
		slotFileDialogCopy(false);//Ошибка копирования, отключаем анимацию копирования и всё остальное.
	}
    else{
        QString strDannie = m_pdcclass->baseName(strImyaFaila);//Убираем расширение из имени файла.
        strDannie = redaktorTexta(strDannie);//Редактируем текст по стандартам приложения.
        QStringList slsDannie = m_pDataDannie->polDannie(m_ullSpisokKod, m_ullElementKod);//Получить Данные
        for(int ntShag = 0; ntShag<slsDannie.size(); ntShag++){//Проверка на одинаковые имена Данных
            if(slsDannie[ntShag] == strDannie){
                qdebug(tr("Документ с таким именем уже существует."));
				slotFileDialogCopy(false);//Ошибка копирования, отключаем анимацию копирования и всё остальное
                return;
            }
        }
        //Копируем Документ в Приложение, делаем запись в БД, а сигнал об этих действиях в slotFileDialogCopy
        if(m_pDataDannie->ustDannie(m_ullSpisokKod, m_ullElementKod, strImyaFaila, strDannie))//Копир. Успех.
            qdebug(tr("Добавлен документ: ") + strDannie);
    }
}
bool DCCppQml::copyDannie(const QString strImyaFaila){//Копировать файл Данных.
///////////////////////////////////
//---З А П И С Ь   Д А Н Н Ы Х---//
///////////////////////////////////
    if(m_pdcclass->isEmpty(strImyaFaila))//Если пустая строка, то...
        qdebug(tr("Нельзя сохранить пустые данные."));
    else{
        QString strDannie = m_pdcclass->baseName(strImyaFaila);//Убираем расширение из имени файла.
        strDannie = redaktorTexta(strDannie);//Редактируем текст по стандартам приложения.
        QStringList slsDannie = m_pDataDannie->polDannie(m_ullSpisokKod, m_ullElementKod);//Получить Данные
        for(int ntShag = 0; ntShag<slsDannie.size(); ntShag++){//Проверка на одинаковые имена Данных
            if(slsDannie[ntShag] == strDannie){
                qdebug(tr("Документ с таким именем уже существует."));
                return false;//Ошибка.
            }
        }
        //Копируем Документ в Приложение, делаем запись в БД, а сигнал об этих действиях в slotFileDialogCopy
        if(m_pDataDannie->ustDannie(m_ullSpisokKod, m_ullElementKod, strImyaFaila, strDannie)){//Копир. Успех.
            qdebug(tr("Добавлен документ: ") + strDannie);
            return true;//Успех
        }
    }
    return false;//Ошибка
}
bool DCCppQml::renStrDannieDB(QString strDannie, QString strDannieNovi) {//Переименовать Данные.
/////////////////////////////////////////////////
//---П Е Р Е И М Е Н О В А Т Ь   Д А Н Н Ы Е---//
/////////////////////////////////////////////////
    if(m_pdcclass->isEmpty(strDannieNovi))//Если пустая строка, то...
        return false;//Отмена.
    else {
        strDannieNovi = redaktorTexta(strDannieNovi);//Редактируем текст по стандартам приложения.
        QStringList slsDannie = m_pDataDannie->polDannie(m_ullSpisokKod, m_ullElementKod);//получ список Данны
        for(int ntShag = 0; ntShag<slsDannie.size(); ntShag++){//Проверка на одинаковые имена Данных.
            if(slsDannie[ntShag] == strDannieNovi) {
                qdebug(tr("Документ с таким именем уже существует."));
                return false;//Отмена.
            }
        }
        if(m_pDataDannie->renDannie(m_ullSpisokKod, m_ullElementKod, strDannie, strDannieNovi))//Запись успешн
            emit strDannieDBChanged();//Излучаем сигнал об изменении Данных в списке.
        else//Если ошибка записи, то...
            return false;//Отмена.
    }
    return true;//Успех.
}
quint64 DCCppQml::ullDannieKod(){//Возвращает Код Данных.
///////////////////////////////////////////////
//---П О Л У Ч И Т Ь   К О Д   Д А Н Н Ы Х---//
///////////////////////////////////////////////
    return m_ullDannieKod;
}
void DCCppQml::setUllDannieKod(const quint64 ullDannieKodNovi){//Изменить код Данных.
///////////////////////////////////////////////////
//---У С Т А Н О В И Т Ь   К О Д   Д А Н Н Ы Х---//
///////////////////////////////////////////////////
    if (ullDannieKodNovi<0)//Если номер меньше 0, то...
        qdebug("DCCppQml::setUllDannieKod(quint64): quint64 меньше 0.");
    else {//Иначе...
        if (m_ullDannieKod != ullDannieKodNovi){//Если не равны параметры, то...
            m_ullDannieKod = ullDannieKodNovi;
            emit ullDannieKodChanged();//Сигнал о том, что код Данных изменился.
        }
    }
}
QString	DCCppQml::strDannieStr(){//Возвратить номер страницы Документа из БД.
/////////////////////////////////////////////////////////////
//---В О З В Р А Т И Т Ь   Н О М Е Р   Д О К У М Е Н Т А---//
/////////////////////////////////////////////////////////////
	m_strDannieStr = m_pDataDannie->polDannieStr(m_ullSpisokKod, m_ullElementKod, m_ullDannieKod);//Номер стр.
	return m_strDannieStr;//Возвращаем номер страницы Документа.
}
void DCCppQml::setStrDannieStr(const QString& strDannieStrNovi){//Изменение номера страницы Документа.
/////////////////////////////////////////////////////////
//---И З М Е Н И Т Ь   Н О М Е Р   Д О К У М Е Н Т А---//
/////////////////////////////////////////////////////////
    if(strDannieStrNovi != m_strDannieStr){//Если Данные не равны выбранному до этого, то...
		if(m_pDataDannie->ustDannieStr(m_ullSpisokKod, m_ullElementKod, m_ullDannieKod, strDannieStrNovi)){
        	m_strDannieStr = strDannieStrNovi;//Приравниваем.
        	emit strDannieStrChanged();//Излучаем сигнал об изменении аргумента.
		}
    }
}
QString DCCppQml::strDannieUrl(){//Возвратить Url файла.
/////////////////////////////////////////////
//---П О Л У Ч И Т Ь   U R L   Ф А Й Л А---//
/////////////////////////////////////////////
    QString strImyaFaila = m_pDataDannie->polImyaFaila(m_ullSpisokKod, m_ullElementKod, m_ullDannieKod);
    if(!strImyaFaila.isEmpty()){//ЭТО ВАЖНАЯ СТРОКА. Если не пустая строка, то...
        if(m_pDataDannie->estImyaFaila(strImyaFaila)){//Если есть такой файл, то...
            QString strDannieUrl = QDir(m_pDataDannie->polMentor()).filePath(strImyaFaila);//Папка+файл.
            QUrl rlDannieUrl = QUrl::fromUserInput(strDannieUrl);//Переводим в формат Url адреса.
            m_strDannieUrl = rlDannieUrl.toString();//Перефодим адресс Url в строку.
            return m_strDannieUrl;//Возращаем Url адресс в виде строки.
        }
    }
    delStrDannie(QString::number(m_ullDannieKod));//Удаляем строку несущуествующий Данных из БД.
    m_strDannieUrl = "file:///";//Возвращаем не пустой путь "", чтоб вызвать ошибку в Qml.
    return m_strDannieUrl;//Возращаем Url адресс в виде строки.
}
void DCCppQml::ustDannieSortDB(const QVariantList &jsonDannie){//Установить отсортированные Данные в БД
/////////////////////////////////////////////////////////////////////////
//---У С Т А Н О В И Т Ь   О Т С О Р Т И Р О В А Н Ы Е   Д А Н Н Ы Е---//
/////////////////////////////////////////////////////////////////////////

    //каждый элемент — QVariantMap с ключами "kod", "nomer"
    if(!m_pDataDannie->renDannie(m_ullSpisokKod, m_ullElementKod, jsonDannie))
        qdebug("Ошибка записи данных при сортировке в базу данных.");
}
QString DCCppQml::strFileDialog() {//Возвратить JSON строку с папками и файлами.
///////////////////////////////////////////////
//---П О Л У Ч И Т Ь   F I L E D I A L O G---//
///////////////////////////////////////////////
    m_strFileDialog = m_pFileDialog->polSpisokJSON();//Возвратить список папок и файлов в JSON. Или имя файла.
    return m_strFileDialog;//Возвратить список папок и файлов в формате JSON. Или Имя выбранного файла.
}
void DCCppQml::setStrFileDialog(const QString& strFileDialogNovi) {//Изменение JSON запроса с папками и файлам
/////////////////////////////////////////////////
//---И З М Е Н Е Н И Е   F I L E D I A L O G---//
/////////////////////////////////////////////////
    if(m_pFileDialog->ustSpisokJSON(strFileDialogNovi)){//Если задан новый путь успешно, то...
        emit strFileDialogPutChanged();//Излучаем сигнал об изменении аргумента.
        emit strFileDialogChanged();//Излучаем сигнал об изменении аргумента.
    }
}
QString DCCppQml::strFileDialogPut() {//Возвратить путь отображения содержимого папки.
/////////////////////////////////////////////////////////
//---П О Л У Ч И Т Ь   П У Т Ь   F I L E D I A L O G---//
/////////////////////////////////////////////////////////
    QString strFileDialogPut = m_pFileDialog->polFileDialogPut();//Получить путь каталога.
    if(m_strFileDialogMode == "plan")//Если выбрано копирование Плана, то...
        m_pDataPlan->ustFileDialogPut(strFileDialogPut);//Задаём путь к каталогу,где лежит файл для записи
    else{
        if(m_strFileDialogMode == "filedialog")//Если выбрано копирование Данных, то...
            m_pDataDannie->ustFileDialogPut(strFileDialogPut);//устпуть к каталогу,где лежит файл для записи
        else{
            if(m_strFileDialogMode == "polkatalog"){//Если выбран режим открыть папку каталога, то...
                m_pDataKatalog->ustFileDialogPut(strFileDialogPut);//путь к каталогу,где лежит файл открытия
            }
            else{
                if(m_strFileDialogMode == "ustkatalog"){//Если выбран режим задать каталог, то...

                }
            }
        }
    }
    return strFileDialogPut;//Возвратить путь отображения содержимого папки.
}
void DCCppQml::setStrFileDialogPut(const QString& strFileDialogPutNovi){//Запис. новый путь отображения папки.
///////////////////////////////////////////////////////////
//---И З М Е Н Е Н И Е   П У Т Ь   F I L E D I A L O G---//
///////////////////////////////////////////////////////////
    //strFileDialogPutNovi = start; обновляет дерикторию при открытии Проводника.
    //strFileDialogPutNovi = dom; Задаёт домашнюю дерикторию.
    //strFileDialogPutNovi = sohranit; Задаёт текущую дерикторию.
    if(strFileDialogPutNovi == "start"){//Если это Старт, то...
#ifdef Q_OS_ANDROID
//без доступа к хранилищу устройства Проводник покажет пустую папку
        //поэтому открываем системную страницу «Доступ ко всем файлам» для нашего пакета.
        if(!blAndroidVneshniyDostup())//Если доступ ещё не выдан, то...
            zaprosAndroidVneshniyDostup(true);//Открыть страницу выдачи доступа.
        else//Если доступ уже есть, то...
            QDir().mkpath(m_strDomPut);//Создать домашнюю папку, если её вдруг нет.
#endif
        emit strFileDialogPutChanged();//Излучаем сигнал об изменении аргумента и обновляем каталог проводника
    }
    else{//Если это не старт, то...
        if(strFileDialogPutNovi == "sohranit"){//Если это открывать текущую дерикторию, то...
            if(m_pFileDialog->ustImyaPuti(strFileDialogPutNovi)){//Если путь изменился успешно, то...
                m_strFileDialogPut = strFileDialogPut();//Изменяем путь переменной.
            }
        }
        else{//Пришёл не флаг, а абсолютный путь к каталогу.
            m_pFileDialog->ustImyaPuti(strFileDialogPutNovi);//Задаём абсолютный путь к каталогу.
            m_strFileDialogPut = strFileDialogPut();//Изменяем путь переменной.
            emit strFileDialogPutChanged();//сигнал об изменении аргумента и обновляем каталог проводника
        }
    }
}
void DCCppQml::setStrFileDialogModel(const QString &strFileDialogImya){//Принимаем папку или файл.
/////////////////////////////////////
//---П А П К А   И Л И   Ф А Й Л---//
/////////////////////////////////////
    if((strFileDialogImya.front() == '[')&&(strFileDialogImya.back() == ']'))//Если папка это, то...
        m_strFileDialogModel = "0";//возвращаем 0-папка
    else//Иначе...
        m_strFileDialogModel = "1";//возвращаем 1-файл
}
void DCCppQml::setStrFileDialogMode(const QString& strFileDialogModeNovi){//Изменение флага Плана или Данных.
///////////////////////////////////////
//---П Л А Н   И Л И   Д А Н Н Ы Е---//
///////////////////////////////////////
    if(strFileDialogModeNovi != m_strFileDialogMode){//Если Данные не равны выбранному до этого, то...
        m_strFileDialogMode = strFileDialogModeNovi;//Приравниваем.
        strFileDialogPut();//ВАЖНО! Задаём режим.
        emit strFileDialogModeChanged();//Излучаем сигнал об изменении аргумента.
    }
}
bool DCCppQml::blPlanPervi(){//Возвращает флаг Первый План?
///////////////////////////////////////
//---Э Т О   П Е Р В Ы Й   П Л А Н---//
///////////////////////////////////////
	m_blPlanPervi = m_pDataPlan->polPlanPervi(m_ullSpisokKod, m_ullElementKod);
	return m_blPlanPervi;
}
bool DCCppQml::copyPlan(QString strImyaFaila){//Копировать файл Плана.
///////////////////////////////////////////////
//---К О П И Р У Е М   Ф А Й Л   П Л А Н А---//
///////////////////////////////////////////////
    if(m_pDataPlan->ustPlan(m_ullSpisokKod, m_ullElementKod, strImyaFaila)){//Если успешно скопировался план.
        qdebug(tr("Добавлен план: ") + strImyaFaila);
        return true;//Успех.
    }
    return false;//Ошибка.
}
QString DCCppQml::polPutImyaPlan(){//Получить полный путь с именем Плана.
///////////////////////////////////////////////////////////
//---П О Л У Ч И Т Ь   П У Т Ь   И   И М Я   Ф А Й Л А---//
///////////////////////////////////////////////////////////
    QString strPutImya =
        QDir(m_pDataPlan->polMentor()).filePath(m_pDataPlan->polImyaFaila(m_ullSpisokKod, m_ullElementKod));
	QUrl rlPutImyaUrl = QUrl::fromUserInput(strPutImya);//Переводим в формат Url адреса.
    return rlPutImyaUrl.toString();//Перефодим адресс Url в строку и возвращаем.
}
QString DCCppQml::strDebug(){//Возвращает ошибку.
///////////////////////////////////////////////////
//---П О Л У Ч И Т Ь   Т Е К С Т   О Ш И Б К И---//
///////////////////////////////////////////////////
	return m_strDebug;
}
QString DCCppQml::qtVersion() const {//Метод возвращающий версию Qt
/////////////////////////////////////////////
//---П О Л У Ч И Т Ь   В Е Р С И Ю   Q T---//
/////////////////////////////////////////////
    return qVersion();//воззвращаем строку с версией Qt
}
QString DCCppQml::kodUstroystva() const {//Код устройства android_id.
/////////////////////////////////////////////////
//---К О Д   У С Т Р О Й С Т В А   ( A N D R O I D )---//
/////////////////////////////////////////////////
//Система вычисляет android_id из связки (устройство + ключ подписи пакета)
//поэтому значение одинаково у всех сборок, подписанных одним релизным ключом
//и отличается от того, что отдаёт `adb shell settings get secure android_id`.
#ifdef Q_OS_ANDROID
    QJniObject m_pOdrContext = QNativeInterface::QAndroidApplication::context();
    if(!m_pOdrContext.isValid())
        return QString();//Контекст недоступен - кода нет.
    QJniObject m_pOdrCr = m_pOdrContext.callObjectMethod("getContentResolver",
            "()Landroid/content/ContentResolver;");//Резолвер системных настроек.
    if(!m_pOdrCr.isValid())
        return QString();//Резолвер недоступен - кода нет.
    QJniObject m_pOdrKluch = QJniObject::fromString(QStringLiteral("android_id"));
    QJniObject m_pOdrId = QJniObject::callStaticObjectMethod(
            "android/provider/Settings$Secure", "getString",
            "(Landroid/content/ContentResolver;Ljava/lang/String;)Ljava/lang/String;",
            m_pOdrCr.object(), m_pOdrKluch.object());
    return m_pOdrId.isValid() ? m_pOdrId.toString() : QString();//Код или пусто.
#else
    return QString();//Не Android: строка кода скрывается в интерфейсе.
#endif
}
void DCCppQml::kopiyovatKodUstroystva() {//Копировать код устройства в буфер обмена.
/////////////////////////////////////////////////
//---К О П И Р О В А Т Ь   К О Д   У С Т Р О Й С Т В А---//
/////////////////////////////////////////////////
    const QString m_kod = kodUstroystva();//Берём код тем же способом что и в интерфейсе.
    if(m_kod.isEmpty())
        return;//Кода нет (не Android) - копировать нечего.
    QGuiApplication::clipboard()->setText(m_kod);//Пишем код в системный буфер обмена.
    qdebug(tr("Код устройства скопирован в буфер обмена."));//Отчёт в журнал приложения.
}
void DCCppQml::setStrDebug(QString& strDebugNovi){//Установить Новую ошибку.
///////////////////////////////////////////////////////
//---У С Т А Н О В И Т Ь   Т Е К С Т   О Ш И Б К И---//
///////////////////////////////////////////////////////
    QString strDebugDataVremya("");//Переменная, которая хранит отладочную информацию для записи в логи.
    m_untDebugSec = 0;//Обнуляем счётчик секунд в любом случае.
    if(strDebugNovi == "")//Стераем сообщение из Toolbar
        m_pTimerDebug->stop();//Останавливаем таймер.
    else{
        QString strVremya = QTime::currentTime().toString("HH:mm:ss");//В строку добавляем текущее время.
        QString strData = QDate::currentDate().toString("yyyy.MM.dd");
        //Добавляем дефис и само сообщение.
        strDebugDataVremya = strData + "-" + strVremya + " " + strDebugNovi;
        m_pTimerDebug->start();//Запустить таймер.
    }
	m_strDebug = strDebugNovi;
    if(!m_strDebug.isEmpty()){//Если не пустая строка, то...
        m_pdclogger->ustDebug(strDebugDataVremya);//Добавляем строку для её дальнейшей записи в файл.
        m_pdclogger->start();//Запускаем в отдельном потоке запись логов в файл.
        qWarning()<<strDebugDataVremya;//Пишем ошибку в отладочную консоль.
    }
    emit strDebugChanged();//Излучаем сигнал в qml с ошибкой.
}
QString DCCppQml::redaktorTexta(QString strTekst){//Редактор текста по стандартам Приложения.
///////////////////////////////////////
//---Р Е Д А К Т О Р   Т Е К С Т А---//
///////////////////////////////////////
	strTekst = strTekst.toUpper();//Делаем все буквы в строке заглавные.
	strTekst = m_pdcclass->udalitProbeli(strTekst);//Удаляем 2 и более пробелов между словами.
	strTekst = m_pdcclass->udalitPustotu(strTekst);//Удаляем пробелы по краям, если есть.
    strTekst.truncate(m_untNastroikiMaxLength);//Обрезаем текс на максимальную длину в настройках приложения.
	return strTekst;//Возвращаем отредактированный текст.
}
void DCCppQml::qdebug(QString strDebug){//Передаёт ошибки в QML через Q_PROPERTY.
/////////////////////
//---Q D E B U G---//
/////////////////////
    slotDebug(strDebug);//Передаём ошибку в метод Q_PROPERTY обязательно через slotDebug для времени.
}
bool DCCppQml::isPdfPoiskPusto(const QString strPoisk){//Пустой запрос на поиск?
///////////////////////////////////////////////////
//---П У С Т О Й   З А П Р О С   П О И С К А ?---//
///////////////////////////////////////////////////
	return m_pdcclass->isEmpty(strPoisk);//Вернёт true или false.
}
bool DCCppQml::isPdfPoiskTri(const QString strPoisk){//В запросе три и более символов?
///////////////////////////////////////////////
//---Т Р И   С И М В О Л А   И   Б О Л Е Е---//
///////////////////////////////////////////////
    QString strPoiskProvereni = m_pdcclass->udalitPustotu(strPoisk);
    return strPoiskProvereni.length() > 2 ? true : false;//Если больше двух символов, то истина, иначе ложь.
}
void DCCppQml::setStrKatalogDocCopy(const QString &strPutNovi){//Установить Новый путь скопированного док.
 //////////////////////////////////////////////////////////
//---У С Т А Н О В И Т Ь   П У Т Ь   Д О К У М Е Н Т А---//
///////////////////////////////////////////////////////////
    if(strPutNovi != m_strKatalogDocCopy){
        m_strKatalogDocCopy = strPutNovi;
        emit strKatalogDocCopyChanged();//Излучаем сигнал в qml с путём скопированного документа.
    }
}
void DCCppQml::setStrKatalogUrl(const QString &strImyaFaila){//Передаём имя, создаём путь+файл.
/////////////////////////////////////////////////
//---С О З Д А Ё М   П У Т Ь   К   Ф А Й Л У---//
/////////////////////////////////////////////////
    QString strPutImyaFaila = QDir(m_pDataKatalog->polFileDialogPut()).filePath(strImyaFaila);
    QUrl rlPutImyaUrl = QUrl::fromUserInput(strPutImyaFaila);//Переводим в формат Url адреса.
    m_strKatalogUrl = rlPutImyaUrl.toString();//Переводим адресс Url в строку и приравниваем.
    emit strKatalogUrlChanged();//Излучаем сигнал в qml с путём+файл, который нужно открыть.
}
QString DCCppQml::polKatalogUrl(const QString &strImyaFaila){//Возвращаем путь+файл в Каталоге по Имени.
/////////////////////////////////////////////////
//---С О З Д А Ё М   П У Т Ь   К   Ф А Й Л У---//
/////////////////////////////////////////////////
    QString strPutImyaFaila = QDir(m_pDataKatalog->polFileDialogPut()).filePath(strImyaFaila);
    QUrl rlPutImyaUrl = QUrl::fromUserInput(strPutImyaFaila);//Переводим в формат Url адреса.
    return rlPutImyaUrl.toString();//Переводим адресс Url в строку и возвращаем
}
int DCCppQml::polKatalogSummu(){//Получить приблизительное сумарное число файлов в менторе.
/////////////////////////////////////////////
//---П О Л У Ч И Т Ь   P D F   С У М М У---//
/////////////////////////////////////////////
    return m_pDataKatalog->polPdfSummu();//Получить приблизительное сумарное число файлов в менторе.
}
void DCCppQml::copyKatalogStart(){//Начать копирование документов в каталог.
/////////////////////////////////////////////////////////
//---Н А Ч А Т Ь   С О З Д А Н И Е   К А Т А Л О Г А---//
/////////////////////////////////////////////////////////
    m_untKatalogCopy = 0;//Обнуляем обязательно счётчик скопированных документов перед стартом.
    m_blKatalogStatus = true;//Сбрасываем статус на true.
    m_pDataKatalog->copyStart(m_strKatalogPut);//Начинаем создавать каталог.
}
void DCCppQml::copyKatalogStop(){//Остановить копирование документов в каталог.
 /////////////////////////////////////////////////////////
//---С Т О П   С О З Д А Н И Я   К А Т А Л О Г А---//
/////////////////////////////////////////////////////////
    m_pDataKatalog->copyStop();//Останавливаем создание каталога.
}
void DCCppQml::slotFileDialogCopy(bool blStatusCopy){//Обрабатываем статус скопированного документа из Проводн
///////////////////////////////////////////////////////////////////////////////////
//---С Л О Т   С Т А Т У С А   С К О П И Р О В А Н Н О Г О   Д О К У М Е Н Т А---//
///////////////////////////////////////////////////////////////////////////////////
    m_blFileDialogCopy = blStatusCopy;//Приравниваем.
    if(m_strFileDialogMode == "filedialog"){//Если копирование Данных в проводнике, то...
        if(blStatusCopy){//Если успешно скопировались документы и записались данные, то...
            emit strDannieDBChanged();//Излучаем сигнал об изменении списка Данных.
        }
    }
    emit blFileDialogCopyChanged();//Излучаем сигнал в QML об изменении статуса копирования Документа.
}
void DCCppQml::slotKatalogCopy(bool blStatusCopy){//Обрабатываем статус скопированных документов каталога
///////////////////////////////////////////////////////////////////////////////////
//---С Л О Т   С Т А Т У С А   С К О П И Р О В А Н Н Ы Х   Д О К У М Е Н Т О В---//
///////////////////////////////////////////////////////////////////////////////////
    if (blStatusCopy){//Если удачно скопировался документ в каталог, то...
        m_untKatalogCopy += 1;//Прибаляем счётчик скопированных докуметов в каталог +1
        emit untKatalogCopyChanged();//Сигнал о том, что количество скопированных данных изменилось.
        if(!m_blKatalogStatus){//Если статус создания каталога был авария, то...
            m_blKatalogStatus = true;//Успех
            emit blKatalogStatusChanged();//Излучаем сигнал
        }
    }
    else{//Если ошибка НЕ ОБЯЗАТЕЛЬНО КОПИРОВАНИЯ!!!, то...
        if(m_blKatalogStatus){//Если статус создания каталога был УСПЕХ, то...
            m_blKatalogStatus = false;//Авария
            //ОШИБКИ ПРОПИСЫВАЮТСЯ ТАМ, ГДЕ ИЗЛУЧАЕТСЯ СИГНАЛ СО СТАТУСОМ FALSE!!!
            emit blKatalogStatusChanged();//Излучаем сигнал
        }
    }
}
void DCCppQml::slotKatalogDocCopy(QString strKatalogDocCopy){//Слот обрабатывающий путь скопированного док.
///////////////////////////////////////////////////////////////////
//---С Л О Т   С К О П И Р О В А Н Н О Г О   Д О К У М Е Н Т А---//
///////////////////////////////////////////////////////////////////
    setStrKatalogDocCopy(strKatalogDocCopy);//Отправляем в Q_PROPERTY путь скопированного документа
}
void DCCppQml::slotDebug(QString strDebug){//Слот обрабатывающий ошибку приходящую по сигналу.
/////////////////////////////////////////////////////////////
//---С Л О Т   О Б Р А Б А Т Ы В А Ю Щ И Й   О Ш И Б К У---//
/////////////////////////////////////////////////////////////
    setStrDebug(strDebug);//Отправляем в Q_PROPERTY ошибку.
}
void DCCppQml::slotTimerDebug(){//Слот прерывания от таймена
/////////////////////////////////////////////////////////
//---Т А Й М Е Р   С О О Б Щ Е Н И Я   О Т Л А Д К И---//
/////////////////////////////////////////////////////////
	m_untDebugSec++;//+1 сек.
	if(m_untDebugSec >= 33)//Если больше 33 секунд, то...
		qdebug("");//Это сигнал о том, что нужно удалять старое сообщение из qml Toolbar.
}
