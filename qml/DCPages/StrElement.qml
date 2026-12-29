import QtQuick //2.15

import "qrc:/js/jsJSON.js" as JSZona
import DCButtons 1.0//Импортируем кнопки
import DCMethods 1.0//Импортируем методы написанные мной.
//Страница отображающая Элементы Списка.
Item {
	id: root
    //Свойства.
    property int ntWidth: 2
    property int ntCoff: 8
    property color clrTexta: "Orange"
	property color clrFona: "Black"
    property color clrMenuText: "Orange"
	property color clrMenuFon: "SlateGray"
    property alias zagolovokX: tmZagolovok.x
	property alias zagolovokY: tmZagolovok.y
	property alias zagolovokWidth: tmZagolovok.width
	property alias zagolovokHeight: tmZagolovok.height
	property alias zonaX: tmZona.x
	property alias zonaY: tmZona.y
	property alias zonaWidth: tmZona.width
	property alias zonaHeight: tmZona.height
	property alias toolbarX: tmToolbar.x
	property alias toolbarY: tmToolbar.y
	property alias toolbarWidth: tmToolbar.width
	property alias toolbarHeight: tmToolbar.height
	property alias radiusZona: rctBorder.radius//Радиус Зоны рабочей
    property real tapZagolovokLevi: 1
    property real tapZagolovokPravi: 1
    property real tapToolbarLevi: 1
    property real tapToolbarPravi: 1
    property bool appRedaktor: false//true - включить Редактор приложения. 
    property int logoRazmer: 22//Размер Логотипа.
    property string logoImya: "mentor"//Имя логотипа в DCLogo
    //Настройки.
    anchors.fill: parent//Растянется по Родителю.
    focus: true//Обязательно, иначе на Андроид экранная клавиатура не открывается.
    Keys.priority: Keys.AfterItem//Чтобы корневой StrElement не перехватывал события раньше списка lsvZona
    //Сигналы.
	signal clickedNazad();//Сигнал нажатия кнопки Назад
	signal clickedSozdat();//Сигнал нажатия кнопки Создать
	signal clickedInfo();//Сигнал нажатия кнопки Информация
	signal clickedElement(var strElement);//Сигнал когда нажат один из Элементов.
    signal signalToolbar(var strToolbar);//Сигнал, когда передаём новую надпись в Тулбар.
    signal signalTextZagolovok(var blVidim);//Сигнал: показывать/прятать надпись Заголовка (#791).
    //Функции.
    Keys.onPressed: (event) => {//Это запись для Qt6, для Qt5 нужно удалить event =>
        if(event.modifiers & Qt.ControlModifier){//Если нажат "Ctrl"
            if(event.key === Qt.Key_N){//Если нажата клавиша N, то...
                if(knopkaSozdat.visible)//Если кнопка Созать видимая, то...
                    fnClickedSozdat();//Функция создания Списка.
                event.accepted = true;//Завершаем обработку эвента.
            }
            else{
                if(event.key === Qt.Key_S){//Если нажат "S", то.
                    if(knopkaOk.visible)//Если кнопка Ок видимая, то...
                        fnClickedOk();//Функция нажатия кнопки Ok.
                    event.accepted = true;//Завершаем обработку эвента.
                }
            }
        }
        else{
            if(event.modifiers & Qt.AltModifier){//Если нажат "Alt"
                if (event.key === Qt.Key_Left){//Если нажата клавиша стрелка влево, то...
                    if(knopkaNazad.visible)//Если кнопка Назад видимая, то...
                        fnClickedNazad();//Функция нажатия кнопки Назад
                    event.accepted = true;//Завершаем обработку эвента.
                }
            }
            else{
                if (event.modifiers & Qt.ShiftModifier){//Если нажат "Shift"
                    if(event.key === Qt.Key_I){//Если нажата клавиша I, то...
                        if(knopkaSozdat.visible)//Если кнопка Созать видимая, то...
                            fnClickedSozdat();//Функция редактирования текста.
                        event.accepted = true;//Завершаем обработку эвента.
                    }
                }
                else{
                    if(event.key === Qt.Key_Escape){//Если нажата на странице кнопка Escape, то...
                        root.signalToolbar("");//Делаем пустую строку в Toolbar.
                        fnClickedEscape();//Функция нажатия кнопки Escape.
                        event.accepted = true;//Завершаем обработку эвента.
                    }
                    else{
                        if(event.key === Qt.Key_F1){//Если нажата кнопка F1, то...
                            if(knopkaInfo.visible)
                                fnClickedInfo();//Функция нажатия на кнопку Информация.
                            event.accepted = true;//Завершаем обработку эвента.
                        }
                    }
                }
            }
        }
        //cppqml.strDebug = event.key;
    }
	MouseArea {//Если кликнуть на tmZagolovok, свернётся Меню. Объявлять в начале Item.
        anchors.fill: tmZagolovok
		enabled:{
			if(txnZagolovok.visible || txuUdalit.visible)//Если DCTextInput или DCUdalit видимы, то...
				return false//Деактивируем зону мышки Заголовка.
			else//Если не видима, то...
				return true//Активируем зону мышки Заголовка.
		}
        onClicked: {
            root.signalToolbar("");//Делаем пустую строку в Toolbar.
            fnClickedEscape();//Функция нажатия кнопки Escape.
        }
    }
	MouseArea {//Если кликнуть на tmToolbar, свернётся Меню. Объявлять в начале Item.
        anchors.fill: tmToolbar
        onClicked: {
            root.signalToolbar("");//Делаем пустую строку в Toolbar.
            fnClickedEscape();//Функция нажатия кнопки Escape.
        }
    }
    function fnClickedEscape(){//Функция нажатия кнопки Escape.
        lsvElement.fnFocus();//Установить фокус на lsvZona в lsvElement, чтоб клавиши работали листания
        txnZagolovok.visible = false;//Делаем невидимой строку, остальное onVisibleChanged сделает
        menuElement.visible = false;//Делаем невидимым всплывающее меню.
        lsvElement.isPereimenovat = false;//Запрещаем выбор переименовывания.
        lsvElement.isPereimenovatVibor = false;//Запрещаем выбор элементов для переименовывания.
        lsvElement.isUdalitVibor = false;//Запрещаем выбирать Элемент для удаления.
        lsvElement.isSort = false;//Выключаем сортировку элементов.
        txuUdalit.visible = false;//Делаем невидимый запрос на удаление.
        lsvElement.enabled = true;//Делаем кликабельную Зону.
    }
    function fnClickedNazad(){//Функция нажатия кнопки Назад
        cppqml.strDebug = "";//Делаем пустую строку в Toolbar.
        fnClickedEscape();//Функция нажатия кнопки Escape.
        root.clickedNazad();//Сигнал Назад.
    }
    function fnClickedZakrit(){//Функция обрабатывающая кнопку Закрыть.
        root.signalToolbar("");//Делаем пустую строку в Toolbar.
        fnClickedEscape();//Функция нажатия кнопки Escape.
    }
    function fnClickedInfo(){//Функция нажатия кнопки Информация
        cppqml.strDebug = "";//Делаем пустую строку в Toolbar.
        fnClickedEscape();//Функция нажатия кнопки Escape.
        root.clickedInfo();//Сигнал излучаем, что нажата кнопка Описание.
    }
    function fnClickedOk(){//Функция сохранения/переименования Элементов списка.
        root.signalToolbar("");//Делаем пустую строку в Toolbar.
        if(lsvElement.isPereimenovat){//Если запрос на переименовывание.
            if(cppqml.renStrElementDB(cppqml.strElement, txnZagolovok.text)){//Переименовываем Элемент списка.
                cppqml.strDebug = qsTr("Переименован элемент: ")
                            + cppqml.strElement + "->" + txnZagolovok.text.toUpperCase()//Записываем в логи.
                root.signalToolbar("Успешное переименование элемента.");//Сообщение пользователю
            }
        }
        else//Если НЕ ПЕРЕИМЕНОВАТЬ, то Сохранить.
            cppqml.strElementDB = txnZagolovok.text;//Сохранить название Элемента списка, и только потом..
        fnClickedEscape();//Функция нажатия кнопки Escape.
    }
    function fnUdalit(strKod, strImya){//Функция запуска Запроса на Удаление выбранного документа.
        lsvElement.isUdalitVibor = false;//Запрещено выбирать элементы на удаление.
        txuUdalit.visible = true;//Делаем видимый запрос на удаление.
        txuUdalit.kod = strKod;//Код на удаление
        txuUdalit.text = strImya;//Имя на удаление
        lsvElement.enabled = false;//Делаем не кликабельную Зону.
        root.signalToolbar(qsTr("Удалить данный элемент?"));//Делаем предупреждение в Toolbar.
    }
    function fnClickedSozdat(){//Функция при нажатии кнопки Создать.
        root.signalToolbar("");//Делаем пустую строку в Toolbar.
        txuUdalit.visible = false;//Делаем невидимый запрос на удаление.
        lsvElement.isPereimenovatVibor = false;//Запрещаем выбор элементов для переименовывания.
        lsvElement.isUdalitVibor = false;//Запрещено выбирать элементы на удаление.
        lsvElement.isSort = false;//Выключаем сортировку элементов.
        menuElement.visible = false;//Делаем невидимым меню.
        txnZagolovok.placeholderText = qsTr("ВВЕДИТЕ ИМЯ ЭЛЕМЕНТА");//Подсказка пользователю,что вводить нужно
        txnZagolovok.visible = true;//Режим создания элемента Списка ТОЛЬКО ПОСЛЕ НАЗНАЧЕНИЯ ТЕКСТА!!!
        lsvElement.enabled = false;//Делаем не кликабельную Зону.
        root.signalToolbar(qsTr("Создайте новый элемент."));
    }
    function fnMenuSozdat(){//Нажат пункт меню Добавить.
        fnClickedSozdat();//Функция обработки кнопки Создать.
    }
    function fnMenuPereimenovat(){//Нажат пункт меню Переименовать.
        lsvElement.isPereimenovatVibor = true;//Разрешаем выбор элементов для переименовывания.
        txnZagolovok.placeholderText = qsTr("ВВЕДИТЕ ИМЯ ЭЛЕМЕНТА");//Подсказка пользователю,что вводить нужно
        root.signalToolbar(qsTr("Выберите элемент для его переименования."));
    }
    function fnMenuUdalit(){//Нажат пункт меню Удалить.
        lsvElement.isUdalitVibor = true;//Включаем режим выбора удаляемого Элемента
        root.signalToolbar(qsTr("Выберите элемент для его удаления."))
    }
    function fnMenuSort(){//Функция нажатия пункта меню Сортировать.
        lsvElement.isSort = true;//Режим сортировки включить
        root.signalToolbar(qsTr("Перемещайте элементы между собой."))
    }
	Item {//Элементы Заголовок
		id: tmZagolovok
        DCKnopkaNazad {
			id: knopkaNazad
			ntWidth: root.ntWidth
			ntCoff: root.ntCoff
			anchors.left: tmZagolovok.left
			anchors.verticalCenter: tmZagolovok.verticalCenter
			clrKnopki: root.clrTexta
            tapHeight: root.ntWidth*root.ntCoff+root.ntCoff
            tapWidth: tapHeight*root.tapZagolovokLevi
            onClicked: fnClickedNazad();//Функция нажатия кнопки Назад
		}
        DCKnopkaZakrit {
            id: knopkaZakrit
            ntWidth: root.ntWidth
            ntCoff: root.ntCoff
            visible: false
            anchors.verticalCenter: tmZagolovok.verticalCenter
            anchors.left: tmZagolovok.left
            clrKnopki: root.clrTexta
            clrFona: root.clrFona
            tapHeight: root.ntWidth*root.ntCoff+root.ntCoff
            tapWidth: tapHeight*root.tapZagolovokLevi
            onClicked: fnClickedZakrit();//Функция обрабатывающая кнопку Закрыть.
        }
        DCKnopkaInfo {
			id: knopkaInfo
			ntWidth: root.ntWidth
			ntCoff: root.ntCoff
			visible: true
			anchors.verticalCenter: tmZagolovok.verticalCenter
			anchors.right: tmZagolovok.right
            clrKnopki: root.clrTexta; clrFona: root.clrFona
            tapHeight: root.ntWidth*root.ntCoff+root.ntCoff
            tapWidth: tapHeight*root.tapZagolovokLevi
            onClicked: fnClickedInfo();//Функция нажатия на кнопку Информации.
		} 
        DCKnopkaOk{
			id: knopkaOk
			ntWidth: root.ntWidth
			ntCoff: root.ntCoff
			visible: false
			anchors.verticalCenter: tmZagolovok.verticalCenter
			anchors.right: tmZagolovok.right
			clrKnopki: root.clrTexta
            tapHeight: root.ntWidth*root.ntCoff+root.ntCoff
            tapWidth: tapHeight*root.tapZagolovokLevi
            onClicked: fnClickedOk();//Нажимаем на Ок(Сохранить/Переименовать)
		}
        DCTextUdalit {
            id: txuUdalit
            anchors.top: tmZagolovok.top
            anchors.bottom: tmZagolovok.bottom
            anchors.left: tmZagolovok.left
            anchors.right: tmZagolovok.right

            ntWidth: root.ntWidth
            ntCoff: root.ntCoff

            visible: false//Невидимый виджет

            clrFona: root.clrTexta//Если не задать цвет, будет видно текст под надписью
            clrTexta: root.clrFona
            clrKnopki: root.clrFona
            clrBorder: root.clrFona

            tapKnopkaZakrit: root.tapZagolovokLevi; tapKnopkaOk: root.tapZagolovokPravi
            onVisibleChanged: {//Защита от двойного срабатывания кнопок. Если изменился статус Видимости,то...
                if(visible){//Если видимый виджет, то...
                    knopkaNazad.visible = false;//Кнопка Назад Невидимая.
                    knopkaInfo.visible = false;//Конопка Информация Невидимая.
                }
                else{//Если невидимый виджет, то...
                    knopkaNazad.visible = true;//Кнопка Назад Видимая.
                    knopkaInfo.visible = true;//Конопка Информация Видимая.
                }
            }
            onClickedUdalit: function (strKod, strText) {//Слот нажатия кнопки Удалить
                txuUdalit.visible = false;//Делаем невидимый запрос на удаление.
                lsvElement.enabled = true;//Делаем кликабельную Зону.
                if(cppqml.delStrElement(strKod))//Запускаю метод удаление Элемента из БД и их Документов.
                    cppqml.strDebug = qsTr("Удалён элемент: ") + strText;//Запись в лог.
                else
                    cppqml.strDebug = qsTr("Ошибка удаления элемента: ") + strText;
                lsvElement.fnFocus();//Установить фокус на lsvZona в lsvElement,чтоб клавиши работали листания
            }
            onClickedOtmena: {//Слот нажатия кнопки Отмены Удаления
                lsvElement.fnFocus();//Установить фокус на lsvZona в lsvElement,чтоб клавиши работали листания
                txuUdalit.visible = false;//Делаем невидимый запрос на удаление.
                lsvElement.enabled = true;//Делаем кликабельную Зону.
                root.signalToolbar("");//Делаем пустую строку в Toolbar.
            }
        }
		Item {
			id: tmTextInput
			anchors.top: tmZagolovok.top
			anchors.bottom: tmZagolovok.bottom
			anchors.left: knopkaNazad.right
			anchors.right: knopkaInfo.left
			anchors.topMargin: root.ntCoff/4
			anchors.bottomMargin: root.ntCoff/4
			anchors.leftMargin: root.ntCoff/2
			anchors.rightMargin: root.ntCoff/2
            DCTextInput {
				id: txnZagolovok
				mobileFocus: true//Явный ввод: на мобильном фокус и клавиатура сразу.
				ntWidth: root.ntWidth
				ntCoff: root.ntCoff
				anchors.fill: tmTextInput
				visible: false
				blSqlProtect: true//Активируем Sql защиту от ввода нежелательных символов для запроса Sql.
                clrTexta: root.clrTexta; clrFona: root.clrMenuFon
				radius: root.ntCoff/2
				textInput.font.capitalization: Font.AllUppercase//Отображает текст весь с заглавных букв.
                //Буквы в виртуальной клавиатуре заглавные (#818): форсируем верхний регистр
                //и его отображение (Gboard и maliit понимают ImhCapitalCharacters).
                textInput.inputMethodHints: Qt.ImhUppercaseOnly | Qt.ImhCapitalCharacters
                blOnlyZaglavnye: true//Текст поля всегда заглавный, maliit обход (#821).
                textInput.maximumLength: cppqml.untNastroikiMaxLength
                onSgnDebug: function (strDebug) { signalToolbar(strDebug) }//Ошибка из виджета в программу.
                onVisibleChanged: {//Если видимость DCTextInput изменился, то...
                root.signalTextZagolovok(!txnZagolovok.visible);//Надпись Заголовка при вводе скрыта (#791).
                    if(txnZagolovok.visible){//Если DCTextInput видимый, то...
                        knopkaNazad.visible = false;//Кнопка назад Невидимая.
                        knopkaInfo.visible = false;//Конопка Информации Невидимая.
                        knopkaZakrit.visible = true;//Кнопка закрыть Видимая
                        knopkaOk.visible = true;//Кнопка Ок Видимая.
					}
                    else{//Если DCTextInput не видим, то...
                        lsvElement.fnFocus();//Установить фокус на lsvZona в lsvElement, чтоб клавиши работали
                        knopkaZakrit.visible = false;//Кнопка закрыть Невидимая
                        knopkaOk.visible = false;//Кнопка Ок Невидимая.
                        knopkaNazad.visible = true;//Кнопка назад видимая.
                        knopkaInfo.visible = true;//Конопка Информация Видимая.
                        txnZagolovok.text = "";//Текст обнуляем вводимый.
					}
				}
                onClickedEnter: {//слот нажатия кнопки Enter.
                    if(knopkaOk.visible)
                        fnClickedOk();//Функция сохранения данных.
                }
			}
		}
	} 
	Item {//Список Рабочей Зоны
		id: tmZona
		Rectangle {
			id: rctZona
			anchors.fill: tmZona
			color: "transparent"
			clip: true//Обрезаем всё что выходит за пределы этой области. Это для листания нужно.
            DCLogo {//Логотип
                anchors.centerIn: parent
                ntCoff: root.logoRazmer; logoImya: root.logoImya
                clrLogo: root.clrTexta; clrFona: root.clrFona
            }
            DCListView {
				opacity: 0.95//Как в старой версии: просвечивает водяной знак.
                id: lsvElement
                //Свойства
                property bool isPereimenovatVibor: false//Выбрать элемент для переименования, если true
                property bool isPereimenovat: false//Запрос на переименование, если true
                property bool isUdalitVibor: false//Включить режим выбора удаляемого Элемента, если true
                //Настройки
                ntWidth: root.ntWidth
				ntCoff: root.ntCoff
				anchors.fill: rctZona
				clrTexta: root.clrTexta; clrFona: root.clrMenuFon
                model: JSZona.fnElementJSON()
                ntSortFixed: cppqml.blElementPervi ? 1 : 0// Если первый элемент, то его нельзя таскать.
                //Функции
                onSignalSort: function(jsonElement) {//Если произошла сортировка, то...
                    //jsonElement — это QVariantList из QVariantMap'ов ({kod, nomer})сторона C++
                    cppqml.ustElementSortDB(jsonElement)//Записываем изменения отсортированного списка в БД.
                }
                onClicked: function(ntKod, strElement) {//Слот нажатия на один из Элементов списка.
					if(cppqml.blElementPervi){//Если это первый элемент, то...
						if(root.appRedaktor)//Если включён Редактор приложения, то...
                        	fnClickedSozdat();//Функция при нажатии кнопки Создать.
						else
                            root.signalToolbar(qsTr("Режим редактора выключен."));
					}
					else{//Если не первый элемент, то...
                        if(lsvElement.isPereimenovatVibor) {//Если разрешён выбор элементов для переименовыван
                            lsvElement.isPereimenovatVibor = false;//Запрещаем выбор элемента для переименован
                            lsvElement.isPereimenovat = true;//Переименование (отмена)...(ок)
                            root.signalToolbar(qsTr("Переименуйте выбранный элемент."));
                            txnZagolovok.visible = true;//Включаем Переименование Элемента списка.
                            cppqml.strElement = strElement;//Присваиваем Элемент списка к свойству Q_PROPERTY
                            txnZagolovok.ustText(strElement);//Добавляем в строку выбранный Элемент списка.
                            lsvElement.enabled = false;//Делаем не кликабельную Зону.
                        }
                        else {//Если не выбор элементов переименования, то ...
                            if(lsvElement.isUdalitVibor){//Если удалить, то...
                                fnUdalit(ntKod, strElement);//Функция удаления
                            }
                            else {//Если не режим выбора элементов Переименования, то перейти к Данным...
                                cppqml.strDebug = "";//Делаем пустую строку в Toolbar.
                                lsvElement.isPereimenovat = false;//Запрещаем переименование (отмена)...(ок)
                                lsvElement.isUdalitVibor = false;//Запрещено выбирать Элементы на удаление.
                                lsvElement.isSort = false;//Выключаем сортировку элементов.
                                txuUdalit.visible = false;//Убираем запрос на удаление, если он есть.
                                txnZagolovok.visible = false;//Отключаем создание Элемента.
                                menuElement.visible = false;//Делаем невидимым всплывающее меню.
                                cppqml.ullElementKod = ntKod;//Присваиваем Код Элемента к свойству Q_PROPERTY
                                cppqml.strElement = strElement;//Присваиваем элемент списка к свойству Q_PROPE
                                root.clickedElement(strElement);//Излучаем сигнал с именем Элемента.
                            }
                        }
					}
                }
                onTap: {
                    //root.signalToolbar("");//Делаем пустую строку в Toolbar.
                    menuElement.visible = false;//Делаем невидимым всплывающее меню.
                }
                onIsPereimenovatViborChanged: {//сигнала изменения property isPereimenovatVibor (on...Changed)
                    lsvElement.isPereimenovatVibor ? rctBorder.border.color=clrTexta
                                                   : rctBorder.border.color="transparent";
                    lsvElement.fnFocus();//Установить фокус на lsvZona в lsvElement, чтоб клавиши работали
                }
                onIsUdalitViborChanged: {//Слот сигнала изменения property isUdalitVibor(on...Changed)
                    lsvElement.isUdalitVibor ? rctBorder.border.color = "red"
                                             : rctBorder.border.color = "transparent";
                    lsvElement.fnFocus();//Установить фокус на lsvZona в lsvElement, чтоб клавиши работали
                }
                onIsSortChanged: {//Слот изменения property isSort (on...Changed)
                    lsvElement.isSort ? rctBorder.border.color="#00CC99"
                                     : rctBorder.border.color="transparent"
                    lsvElement.fnFocus();//Установить фокус на lsvZona в lsvElement, чтоб клавиши работали
                }
                Connections {//Соединяем сигнал из C++ с действием в QML
                    target: cppqml;//Цель объект класса С++ DCCppQml
                    function onStrSpisokChanged(){//Слот Если изменился элемент Списка strSpisok (Q_PROPERTY)
                        lsvElement.model = JSZona.fnElementJSON();//Перегружаем модель ListView с нов данными.
                        if (lsvElement.lsvZona.count > 0 && lsvElement.lsvZona.currentIndex < 0)//Проверка
                            lsvElement.currentIndex = 0//Зафиксировать выбор на первом элементе
                    }
                    function onStrElementDBChanged(){//Слот Если изменился Элемент в strElementDB (Q_PROPERTY)
                        lsvElement.model = JSZona.fnElementJSON();//Перегружаем модель ListView с нов данными.
                        if (lsvElement.lsvZona.count > 0 && lsvElement.lsvZona.currentIndex < 0)//Проверка
                            lsvElement.lsvZona.currentIndex = 0//Зафиксировать выбор на первом элементе
                    }
                }
            }
            DCMenu {
				id: menuElement
				visible: false//Невидимое меню. 
				ntWidth: root.ntWidth
				ntCoff: root.ntCoff
				anchors.left: rctZona.left
				anchors.right: rctZona.right
				anchors.bottom: rctZona.bottom
				anchors.margins: root.ntCoff
                pctFona: 0.90//Прозрачность фона меню.
                clrTexta: root.clrMenuText; clrFona: root.clrMenuFon
				imyaMenu: "element"//Глянь в MenuSpisok все варианты меню в слоте окончательной отрисовки.
				onClicked: function(ntNomer, strMenu) {
					menuElement.visible = false;//Делаем невидимым меню.
                    if(ntNomer === 1){//Добавить.
                        fnMenuSozdat();//Функция нажат пункт меню Добавить.
                    }
                    if(ntNomer === 2){//Переименовать.
                        fnMenuPereimenovat();//Функция нажатия пункта меню Переименовать.
					}
                    if(ntNomer === 3){//Удалить.
                        fnMenuUdalit();//Функция нажатия пункта меню Удалить.
                    }
                    if(ntNomer === 4){//Сортировать.
                        fnMenuSort();//Функция нажатия пункта меню Сортировать.
                    }
                    if(ntNomer === 5){//Выход
						Qt.quit();//Закрыть приложение.
					}
				}
			}
			Rectangle{//Это Рамка поверх логотипа и списков для переименования и удаления.
				id: rctBorder
				anchors.fill: rctZona
				color: "transparent"
				border.width: root.ntCoff/2//Бордюр при переименовании и удалении.
			}
		}
	}	
	Item {//Состава Тулбар
		id: tmToolbar 
        DCKnopkaSozdat {
			id: knopkaSozdat
			ntWidth: root.ntWidth
			ntCoff: root.ntCoff
			anchors.verticalCenter: tmToolbar.verticalCenter
			anchors.left: tmToolbar.left
			clrKnopki: root.clrTexta
			clrFona: root.clrFona
			visible: root.appRedaktor ? true : false//Настройка вкл/вык Редактор приложения.
            tapHeight: root.ntWidth*root.ntCoff+root.ntCoff
            tapWidth: tapHeight*root.tapZagolovokLevi
            onClicked: {//Слот сигнала clicked кнопки Создать.
				txnZagolovok.visible ? fnClickedZakrit() : fnClickedSozdat()
            }
		}
        DCKnopkaNastroiki {
			ntWidth: root.ntWidth
			ntCoff: root.ntCoff
			anchors.verticalCenter: tmToolbar.verticalCenter
			anchors.right: tmToolbar.right
			clrKnopki: root.clrTexta
			clrFona: root.clrFona
            blVert: true//Вертикольное исполнение
			visible: root.appRedaktor ? true : false//Настройка вкл/вык Редактор приложения.
            tapHeight: root.ntWidth*root.ntCoff+root.ntCoff
            tapWidth: tapHeight*root.tapZagolovokLevi
            onClicked: {
                txnZagolovok.visible = false;//Отключаем создание Элемента списка.
                menuElement.visible ? menuElement.visible = false : menuElement.visible = true;
                lsvElement.isPereimenovat = false;//Запрещаем переименовывание (отмена)...(ок).
                lsvElement.isPereimenovatVibor = false;//Запрещаем выбор элементов для переименовывания.
                lsvElement.isUdalitVibor = false;//Запрещено выбирать Элементы на удаление.
                lsvElement.isSort = false;//Выключаем сортировку элементов.
                txuUdalit.visible = false;//Убираем запрос на удаление, если он есть.
                lsvElement.enabled = true;//Делаем кликабельную Зону.
                root.signalToolbar("");//Делаем пустую строку в Toolbar.
            }
		}
	}
}
