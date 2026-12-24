import QtQuick //2.15
import QtQuick.Layouts//Для проверки родителя instanceof Row/Column/GridLayout.
//import QtQuick.Handlers//Не требуется в Qt 6.2+

Item {
    id: root
    //Свойства.
    property int ntCoff: 8
    property int ntHeight: 2
    property alias text: txtText.text
    property alias bold: txtText.font.bold
    property alias italic: txtText.font.italic
    property alias pixelSize: txtText.font.pixelSize
	property color clrKnopki: "transparent"
	property color clrTexta: "black"
    property real minDarker: 0.7//Миннимальная затемнённость кнопки, когда она не активная.
    property real maxDarker: 1.3//Максимальная затемнённость кнопки, когда она нажата.
    property bool enabled: true//true - активирована, false - деактивированна кнопка.
    property bool pressed: tphKnopkaOriginal.pressed//true - нажали false - не нажали
    property bool pressedTmr550: false//true - нажали false - не нажали
    property real opacityKnopki: 1//Прозрачность прямоугольника кнопки (Ментор).
    property real opacityTexta: 1//Прозрачность текста кнопки (Ментор).
    //property bool pressed: maKnopkaOriginal.pressed//true - нажали false - не нажали
    //Настройки.
    height: ntHeight*ntCoff+ntCoff
	opacity: 1
	//Длина кнопки расчитывается автоматически в слоте onCompleted в конце файла.
    //Максимальная ширина: для узких контейнеров (кнопка не должна вылезать за рамку).
    property int ntMaxShirina: 100000
	//Сигналы.
	signal clicked();
    //Функции. 
	//В layout binding ширины разрывается менеджером и размер берётся из
	//implicitWidth: задаём его без родителя (иначе цикл связывания с Flow).
	//Сжатие в layout обеспечивает Layout.minimumWidth у инстансов.
	implicitWidth: Math.min(text.length*height, ntMaxShirina)
	implicitHeight: ntHeight*ntCoff
	Component.onCompleted: {//Слот обрабатывает данные, когда сомпонет полностью отрисовался.
        //В Row/Column/GridLayout ширину отдаём менеджеру: binding ширины
        //перезаписывает слот layout и ломает распределение строк.
        var v = root.parent
        var vVnutri = v && (v instanceof RowLayout || v instanceof ColumnLayout
            || v instanceof GridLayout)
        if (!vVnutri) {
            //Живая привязка: пересчёт при смене текста и при изменении ntMaxShirina.
            root.width = Qt.binding(function(){
                //Резиновая кнопка: не шире родителя (иначе вылезает за Flow/окно).
                var ntRoditel = root.parent ? root.parent.width : 100000
                return Math.min(text.length*height,
                    Math.min(root.ntMaxShirina, Math.max(60, ntRoditel)));
            });
        }
	}
    //Для Авроры комментируем TapHandler, расскомментируем MouseArea и наоборот.
    TapHandler {//Обработка нажатия, замена MouseArea с Qt5.10
        id: tphKnopkaOriginal
		enabled: root.enabled
        onTapped: {
            if(root.enabled)//Если активирована кнопка, то...
                root.clicked();//Обрабатываем клик.
        }
		onPressedChanged: {//Если изменилось состояние, то...
			if(pressed && root.enabled) {//Если нажато, то...
				root.pressedTmr550 = true//Взводим флаг.
				tmrPressed.restart()//Взводим таймер на изменение флага.
			}
		}
    }
    /*
    MouseArea {
        id: maKnopkaOriginal
        anchors.fill: root
		enabled: root.enabled
        onClicked: {
            if(root.enabled)//Если активирована кнопка, то...
                root.clicked();//Обрабатываем клик.
        }
    }
    */
   Timer {//Таймер оставляет флаг pressed взведённым на интервал,чтоб обработчики сигнала страболи в програме
		id: tmrPressed
		interval: 550; running: false; repeat: false
        onTriggered: {
			root.pressedTmr550 = false
		}
	}
    Rectangle {
        id: rctKnopka
        anchors.fill: root

        color: {
            if(root.enabled)//Если активирована кнопка, то...
                tphKnopkaOriginal.pressed ? Qt.darker(clrKnopki, root.maxDarker) : clrKnopki
                //maKnopkaOriginal.containsPress ? Qt.darker(clrKnopki, root.maxDarker) : clrKnopki
            else//Если деактивирована кнопка, то...
                Qt.darker(clrKnopki, root.minDarker)
        }
        radius: height/4
		smooth: true//Сглаживание.
        opacity: root.opacityKnopki//Прозрачность Кнопки.
        border.color: {
            if(root.enabled)
                Qt.darker(clrKnopki, root.maxDarker)//Граница чуть темнее цвета кнопки
            else
                clrKnopki
        }
        border.width: 1//Толщина граници кнопки один пиксель
        clip: true//Всё, что будет внутри прямоугольника и будет выходить за границы обрезается.

		Text {
            id: txtText
            anchors.horizontalCenter: rctKnopka.horizontalCenter
            anchors.verticalCenter: rctKnopka.verticalCenter
            color: {
                if(root.enabled)//Если активирована кнопка, то...
                    tphKnopkaOriginal.pressed ? Qt.darker(clrTexta, root.maxDarker) : clrTexta
                    //maKnopkaOriginal.containsPress ? Qt.darker(clrTexta, root.maxDarker) : clrTexta
                else//Если деактивирована кнопка, то...
                    Qt.darker(clrTexta, root.minDarker)
            }
            text: "Кнопка"
            font.pixelSize: root.height - root.ntCoff
			font.bold: false//Не жирный текст
            font.italic: false//Не курсивный текст
            opacity: root.opacityTexta//Прозрачность Текста.
            onTextChanged: {//Если поменяется текст в кнопке, то и размер шрифта пересчитается.
				if (!rctKnopka || !txtText) return;//Если объект уничтожен, выходим
				if (rctKnopka.height <= 0) return; //от отрицательного или нулевого размера
                if(rctKnopka.width > txtText.width){//Если длина строки больше длины текста, то...
                    for(var ltShag=txtText.font.pixelSize; ltShag<rctKnopka.height-root.ntCoff; ltShag++){
                        if(txtText.width < rctKnopka.width){//Если длина текста меньше динны строки
                            txtText.font.pixelSize = ltShag;//Увеличиваем размер шрифта
                            if(txtText.width > rctKnopka.width){//Но, если переборщили
                                txtText.font.pixelSize--;//То уменьшаем размер шрифта и...
                                return;//Выходим из увеличения шрифта.
                            }
                        }
                    }
                }
                else{//Если длина строки меньше длины текста, то...
                    for(let ltShag = txtText.font.pixelSize; ltShag > 0; ltShag--){//Цикл уменьшения
                        if(txtText.width > rctKnopka.width)//Если текст дилиннее строки, то...
                            txtText.font.pixelSize = ltShag;//Уменьшаем размер шрифта.
						else break;//Для выхода из цикла, как только условие выполнено
                    }
                }
            }
        }
        onWidthChanged: {//При onComplited посчитается ширина, а на основании её, сработает этот сигнал.
			if (!rctKnopka || !txtText) return;//Если объект уничтожен, выходим
			if (rctKnopka.height <= 0) return; //от отрицательного или нулевого размера
            if(rctKnopka.width > txtText.width){//Если длина строки больше длины текста, то...
                for(var ltShag=txtText.font.pixelSize; ltShag<rctKnopka.height-root.ntCoff; ltShag++){
                    if(txtText.width < rctKnopka.width){//Если длина текста меньше динны строки
                        txtText.font.pixelSize = ltShag;//Увеличиваем размер шрифта
                        if(txtText.width > rctKnopka.width){//Но, если переборщили
                            txtText.font.pixelSize--;//То уменьшаем размер шрифта и...
                            return;//Выходим из увеличения шрифта.
                        }
                    }
                }
            }
            else{//Если длина строки меньше длины текста, то...
                for(let ltShag = txtText.font.pixelSize; ltShag > 0; ltShag--){//Цикл уменьшения
                    if(txtText.width > rctKnopka.width)//Если текст дилиннее строки, то...
                        txtText.font.pixelSize = ltShag;//Уменьшаем размер шрифта.
					else break;//Для выхода из цикла, как только условие выполнено
                }
            }
        }
	}	
	onHeightChanged: {//Если изменился ntHeight или ntCoff (размер шрифта), то...
		if (!rctKnopka || !txtText) return;//Если объект уничтожен, выходим
		if (rctKnopka.height <= 0) return; //от отрицательного или нулевого размера
		// Как в Менторе шрифт наследует высоту (font.pixelSize: root.height - ntCoff),
		// но onTextChanged/imperative цикл снимают это связывание. Восстанавливаем
		// формулу при каждой смене высоты: иначе при «средний -> маленький» высота
		// падает, текст в ширину влезает и цикл его не уменьшал (баг 18.12).
		txtText.font.pixelSize = rctKnopka.height - root.ntCoff
        if(rctKnopka.width > txtText.width){//Если длина строки больше длины текста, то...
            for(var ltShag=txtText.font.pixelSize; ltShag<rctKnopka.height-root.ntCoff; ltShag++){
                if(txtText.width < rctKnopka.width){//Если длина текста меньше динны строки
                    txtText.font.pixelSize = ltShag;//Увеличиваем размер шрифта
                    if(txtText.width > rctKnopka.width){//Но, если переборщили
                        txtText.font.pixelSize--;//То уменьшаем размер шрифта и...
                        return;//Выходим из увеличения шрифта.
                    }
                }
            }
        }
        else{//Если длина строки меньше длины текста, то...
            for(let ltShag = txtText.font.pixelSize; ltShag > 0; ltShag--){//Цикл уменьшения
                if(txtText.width > rctKnopka.width)//Если текст дилиннее строки, то...
                    txtText.font.pixelSize = ltShag;//Уменьшаем размер шрифта.
				else break;//Для выхода из цикла, как только условие выполнено
            }
        }
    }
}
