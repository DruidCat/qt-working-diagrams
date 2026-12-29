import QtQuick //2.15
import QtQuick.Layouts//Размеры слота в Row/ColumnLayout.
//import QtQuick.Handlers//Не требуется в Qt 6.2+

Item{
    id: root
    //Свойства.
	property int ntWidth: 2
	property int ntCoff: 8
	property color clrKnopki: "grey"
	property color clrFona: "transparent"
    property real minDarker: 0.7//Миннимальная затемнённость кнопки, когда она не активная.
    property real maxDarker: 1.3//Максимальная затемнённость кнопки, когда она нажата.
    property bool enabled: true//true - активирована, false - деактивированна кнопка.
    property bool pressed: tphKnopkaVpered.pressed//true - нажали false - не нажали
    //property bool pressed: maKnopkaVpered.pressed//true - нажали false - не нажали
    property real tapHeight: ntWidth*ntCoff//Высота зоны нажатия пальцем или мышкой
    property real tapWidth: ntWidth*ntCoff//Ширина зоны нажатия пальцем или мышкой
    //Настройки.
    height: tapHeight
    width: tapWidth
    opacity: 1
    //Без этого layout даёт нулевой слот и иконка наезжает на соседей.
    Layout.preferredWidth: tapWidth
    Layout.preferredHeight: tapHeight
    //Сигналы.
	signal clicked();
    //Функции.
    //Для Авроры комментируем TapHandler, расскомментируем MouseArea и наоборот.
    TapHandler {//Обработка нажатия, замена MouseArea с Qt5.10
        id: tphKnopkaVpered
		enabled: root.enabled
        onTapped: {
            if(root.enabled)//Если активирована кнопка, то...
                root.clicked();//Обрабатываем клик.
        }
    }
    /*
    MouseArea {
        id: maKnopkaVpered
        anchors.fill: root
		enabled: root.enabled
        onClicked: {
            if(root.enabled)//Если активирована кнопка, то...
                root.clicked();//Обрабатываем клик.
        }
    }
    */
    Rectangle {
		id: rctKnopkaVpered
        height: root.ntWidth*root.ntCoff
        width: height
        anchors.centerIn: root

        color: {
            if(root.enabled)//Если активирована кнопка, то...
                tphKnopkaVpered.pressed ? Qt.darker(clrFona, root.maxDarker) : clrFona
                //maKnopkaVpered.containsMouse ? Qt.darker(clrFona, root.maxDarker) : clrFona
            else//Если деактивирована кнопка, то...
                Qt.darker(clrFona, root.minDarker)
        }
        border.color: {
            if(root.enabled)//Если активирована кнопка, то...
                tphKnopkaVpered.pressed ? Qt.darker(clrKnopki, root.maxDarker) : clrKnopki
                //maKnopkaVpered.containsMouse ? Qt.darker(clrKnopki, root.maxDarker) : clrKnopki
            else//Если деактивирована кнопка, то...
                Qt.darker(clrKnopki, root.minDarker)
        }
        border.width: width/8/4
        radius: width/4

		//Стрелка «вперёд»: штрихи-капсулы и заострённый наконечник по методу
		//DCKnopkaVihod из dchelper (сетка 8x8, окончания штрихов скруглены). (#811)
		property real ntEdinitsa: width/8
		property color clrShtrih: root.enabled
			? (tphKnopkaVpered.pressed ? Qt.darker(clrKnopki, root.maxDarker)
			   : clrKnopki)
			: Qt.darker(clrKnopki, root.minDarker)
		Rectangle {//Стержень стрелки: горизонтальная капсула по центру поля.
			id: rctStrelkaSterzhen
			width: rctKnopkaVpered.ntEdinitsa*4
			height: rctKnopkaVpered.ntEdinitsa
			x: rctKnopkaVpered.ntEdinitsa*2
			y: (rctKnopkaVpered.height - height)/2
			color: rctKnopkaVpered.clrShtrih
			radius: height/2
		}
		Canvas {//Наконечник: залитый треугольник с остриём вправо.
			id: cvStrelkaNakonechnik
			anchors.fill: rctKnopkaVpered
			antialiasing: true
			onPaint: {
				const ctx = getContext("2d");
				ctx.reset();
				const ntEd = rctKnopkaVpered.ntEdinitsa;
				const ntSer = rctKnopkaVpered.height/2;
				ctx.fillStyle = rctKnopkaVpered.clrShtrih;
				ctx.beginPath();
				ctx.moveTo(ntEd*6.9, ntSer);
				ctx.lineTo(ntEd*4.6, ntSer - ntEd*1.7);
				ctx.lineTo(ntEd*4.6, ntSer + ntEd*1.7);
				ctx.closePath();
				ctx.fill();
			}
			Connections {
				target: rctKnopkaVpered
				function onClrShtrihChanged() {
					cvStrelkaNakonechnik.requestPaint()//Перекрашиваем наконечник.
				}
			}
		}
	}
}
