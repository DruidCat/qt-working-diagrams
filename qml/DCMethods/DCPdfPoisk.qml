import QtQuick //2.15

import DCButtons 1.0//Импортируем кнопки
//Шаблон DCPoisk.qml - состоит из области, которая показывает искать в pdf документе.
Item {
    id: root
	property real rlOpacity: 1//Сквозная прозрачность виджета (приложение задаёт извне).
    //Свойства.
    property int  ntWidth: 2
    property int ntCoff: 8
    property alias radius: rctPoisk.radius//Радиус зоны отображения виджета поиска.
    property bool enabled: true;//true - активны кнопки вверх и вниз, false - не активны.
    property color clrFona: "transparent"//Цвет фона (плотность rlOpacity наложенная).
    property alias clrTexta: txtPoisk.color//цвет текста
    property color clrKnopki: "red"//цвет Кнопок
    property color clrBorder: "transparent"//цвет границы
    property string text: ""//элемент поиска
    property int sumPoisk: 0//суммарный результат поиска
    property int currentResult: -1//номер поиска
    property bool blNomer: false//true - nomerPoisk обнуляю, false - namerPoisk обнулён.
    property alias bold: txtPoisk.font.bold
    property alias italic: txtPoisk.font.italic
    property alias textUdalit: txtPoisk//Передаём в виде свойства весь объект Text
    property real tapKnopkaZakrit: 1
    property real tapKnopkaVniz: 1
    property real tapKnopkaVverh: 1
    property bool isVidelit: false//true - режим выделения текства в pdf
    property bool isOpenedSidebar: false//true - открыта боковая панель
    property bool nichegoNet: false//true - поиск закончен и совпадений ноль (сигнал из C++)
    //Настройки
    focus: true
    //Сигналы.
    signal clickedNext();//Сигнал на следующий элемент поиска
    signal clickedPrevious();//Сигнал на предыдущий элемент поиска.
    signal clickedZakrit();//Сигнал на отмену поиска.
    signal clickedVidelit();//Сигнал о нажатии на кнопку Выделить/Захват pdf.
    signal clickedSidebar();//Сигнал о нажатии на кнопку боковой панели.
    signal sgnZakritSidebar();//Сигнал закрытия боковой панели.
    //Функции.
    onTextChanged: {//Если новый текст Поиска, то...
        root.blNomer = true;//Начало обнуления
        root.blNomer = false;//Окончание обнуления.
    }
    onIsVidelitChanged: {//Если статус флага выделить/захватить pdf изменился, то...
        knopkaVidelit.isVidelit = root.isVidelit;//Передаём сигнал кнопке, для отображения нужной анимации.
    }
    onIsOpenedSidebarChanged: {//Если статус флага открыта/закрыта боковая панель изменился, то...
        knopkaSidebar.opened = root.isOpenedSidebar;//Передаём сигнал кнопке, для отображения нужной позиции.
    }

	function fnClickedZakrit() {//Функция закрытия виджета.
		root.clickedZakrit();//Запускаем сигнал Отмены поиска.
        root.blNomer = true;//Начало обнуления
        root.currentResult = -1;//Обнуляем, от предыдущего поиска. Обнуление при повтороном таком же запросе.
        root.blNomer = false;//Окончание обнуления.
	}

    Rectangle {//Основной прямоугольник.
        id: rctPoisk
        anchors.fill: root
        color: Qt.alpha(root.clrFona, root.rlOpacity)//Фон с плотностью rlOpacity.
        radius: root.ntCoff/2
        visible: {
            if(root.visible){//Если видимый виджет, то...
                focus = true;//Фокусируемся.
                forceActiveFocus();//Напрямую форсируем фокус, по другому не работает.
                return true;//Видимый
            }
            else{//Если невидимый виджет, то...
                focus = false;//Не фокусируемся.
                return false;//Невидимый
            }
        }
        Keys.onPressed: (event) => {//Это запись для Qt6, для Qt5 нужно удалить event =>
            if(event.key === Qt.Key_Escape){//Если нажат Escape, то...
                if(!root.isOpenedSidebar) fnClickedZakrit()//Функция закрытия виджета.
                else root.sgnZakritSidebar()//Закрыть боковую панель
                event.accepted = true;//Завершаем обработку эвента.
            }
			//console.log(event.key);
		}
        DCKnopkaZakrit {//Кнопка Отмены поиска.
            opacity: root.rlOpacity//Кнопка гасится вместе с контейнером.
            id: knopkaZakrit
            ntWidth: root.ntWidth
            ntCoff: root.ntCoff
            anchors.verticalCenter: rctPoisk.verticalCenter
            anchors.left:rctPoisk.left
            clrKnopki: root.clrKnopki
            tapHeight: root.ntWidth*root.ntCoff+root.ntCoff; tapWidth: tapHeight*root.tapKnopkaZakrit
            onClicked: fnClickedZakrit();//Функция закрытия виджета.
        }
        DCKnopkaVidelit {//Кнопка Выделить/Заахватить pdf.
            opacity: root.rlOpacity//Кнопка гасится вместе с контейнером.
            id: knopkaVidelit
			isVidelit: root.isMobile ? true : false//По умолчанию Захватить документ, на мобилке выключен.
			enabled: root.isMobile ? false : true//На мобилке деактивирована кнопка.
			visible: root.isMobile ? false : true//На мобилке невидимая кнопка.
            ntWidth: root.ntWidth; ntCoff: root.ntCoff
            anchors.verticalCenter: rctPoisk.verticalCenter; anchors.left:knopkaZakrit.right
            clrKnopki: root.clrKnopki
            tapHeight: root.ntWidth*root.ntCoff+root.ntCoff; tapWidth: tapHeight*root.tapKnopkaZakrit
            onClicked: {
                knopkaVidelit.isVidelit = !knopkaVidelit.isVidelit//Реверсируем кнопку
                root.isVidelit = knopkaVidelit.isVidelit;//для изменения режима выделить/двигать.
                root.clickedVidelit();//Сигнал о нажатии на кнопку Выделить/Двигать pdf.
            }
        }
        DCKnopkaSidebar{//Кнопка Открытия/Закрытия боковой панели.
            id: knopkaSidebar
            ntWidth: root.ntWidth
            ntCoff: root.ntCoff
            anchors.verticalCenter: rctPoisk.verticalCenter
            anchors.left:knopkaVidelit.right
            clrKnopki: root.clrKnopki
            tapHeight: root.ntWidth*root.ntCoff+root.ntCoff; tapWidth: tapHeight*root.tapKnopkaZakrit
            onClicked: root.clickedSidebar();//Сигнал о нажатии на кнопку боковой панели.
        }
        Rectangle {
            id: rctText
            anchors.top: rctPoisk.top
            anchors.bottom: rctPoisk.bottom
            anchors.left: knopkaSidebar.right
            anchors.right: knopkaVverh.left

            color: "transparent"
            border.color: root.clrBorder
            border.width: root.ntCoff/8
            radius: root.ntCoff/2
            clip: true//Обрезаем всё что больше этого прямоугольника.
            Text {
                id: txtPoisk
				anchors.horizontalCenter: rctText.horizontalCenter
				anchors.verticalCenter: rctText.verticalCenter
                color: root.clrTexta
                font.pixelSize: rctText.height-root.ntCoff
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                text: {
                    if(root.nichegoNet)//Поиск окончен и совпадений нет — говорим прямо.
                        return root.text + qsTr("  Ничего не найдено")
                    return root.text + " [" + (root.currentResult + 1) + "|" + root.sumPoisk + "]"
                }
				onTextChanged: {//Если текст изменился, то...
					if (!rctText|| !txtPoisk) return;//Если объект уничтожен, выходим
					if (rctText.height <= 0) return; //от отрицательного или нулевого размера
					if(rctText.width > txtPoisk.width){//Если длина строки больше длины текста, то...
                    	for(var ltShag=txtPoisk.font.pixelSize; ltShag<root.ntWidth*root.ntCoff; ltShag++){
							if(txtPoisk.width < rctText.width){//Если длина текста меньше динны строки
								txtPoisk.font.pixelSize = ltShag;//Увеличиваем размер шрифта
								if(txtPoisk.width > rctText.width){//Но, если переборщили
									txtPoisk.font.pixelSize--;//То уменьшаем размер шрифта и...
									return;//Выходим из увеличения шрифта.
								}
							}
						}
					}
					else{//Если длина строки меньше длины текста, то...
						for(let ltShag = txtPoisk.font.pixelSize; ltShag > 0; ltShag--){//Цикл уменьшения 
							if(txtPoisk.width > rctText.width)//Если текст дилиннее строки, то...
								txtPoisk.font.pixelSize = ltShag;//Уменьшаем размер шрифта.
							else break;//Для выхода из цикла, как только условие выполнено
						}
					}
				}
			}
			onWidthChanged: {//Если длина строки измениасть, то...
				if (!rctText|| !txtPoisk) return;//Если объект уничтожен, выходим
				if (rctText.height <= 0) return; //от отрицательного или нулевого размера
				if(rctText.width > txtPoisk.width){//Если длина строки больше длины текста, то...
                	for(var ltShag = txtPoisk.font.pixelSize;
												ltShag<root.ntWidth*root.ntCoff; ltShag++){
						if(txtPoisk.width < rctText.width){//Если длина текста меньше динны строки
							txtPoisk.font.pixelSize = ltShag;//Увеличиваем размер шрифта
							if(txtPoisk.width > rctText.width){//Но, если переборщили
								txtPoisk.font.pixelSize--;//То уменьшаем размер шрифта и...
								return;//Выходим из увеличения шрифта.
							}
						}
					}
				}
				else{//Если длина строки меньше длины текста, то...
                    for(let ltShag = txtPoisk.font.pixelSize; ltShag > 0; ltShag--){//Цикл уменьшения
						if(txtPoisk.width > rctText.width)//Если текст дилиннее строки, то...
							txtPoisk.font.pixelSize = ltShag;//Уменьшаем размер шрифта.
						else break;//Для выхода из цикла, как только условие выполнено
					}
				}
			}
        }
        DCKnopkaVverh{//Кнопка предыдущего поиска
            id: knopkaVverh
            ntWidth: root.ntWidth
            ntCoff: root.ntCoff
            anchors.verticalCenter: rctPoisk.verticalCenter
            anchors.right: knopkaVniz.left
            clrKnopki: root.clrKnopki
            tapHeight: root.ntWidth*root.ntCoff+root.ntCoff; tapWidth: tapHeight*root.tapKnopkaVverh
            enabled: root.enabled//активная/неактивная кнопка.
            onClicked: root.clickedPrevious();//Сигнал предыдущего поиска.
        }
        DCKnopkaVniz{//Кнопка следующего поиска.
            id: knopkaVniz
            ntWidth: root.ntWidth
            ntCoff: root.ntCoff
            anchors.verticalCenter: rctPoisk.verticalCenter
            anchors.right: rctPoisk.right
            clrKnopki: root.clrKnopki
            tapHeight: root.ntWidth*root.ntCoff+root.ntCoff; tapWidth: tapHeight*root.tapKnopkaVniz
            enabled: root.enabled//активная/неактивная кнопка.
            onClicked: root.clickedNext();//Сигнал следующего поиска.
        }
    }
}
