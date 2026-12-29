import QtQuick //2.15
//import QtQuick.Handlers//Не требуется в Qt 6.2+

Item {
    id: root
    //Свойства.
    property int ntWidth: 2
    property int ntCoff: 8
    property color clrKnopki: "grey"
    property color clrFona: "transparent"
    property real minDarker: 0.7//Миннимальная затемнённость кнопки, когда она не активная.
    property real maxDarker: 1.3//Максимальная затемнённость кнопки, когда она нажата.
    property bool enabled: true//true - активирована, false - деактивированна кнопка.
    property bool pressed: tphKnopkaPlan.pressed//true - нажали false - не нажали
    //property bool pressed: maKnopkaPlan.pressed//true - нажали false - не нажали
    property real tapHeight: ntWidth*ntCoff//Высота зоны нажатия пальцем или мышкой
    property real tapWidth: ntWidth*ntCoff//Ширина зоны нажатия пальцем или мышкой
    //Настройки.
    height: tapHeight
    width: tapWidth
    opacity: 1
    //Цвет штриха: общий для всей иконки
    property color clrShtrih: {
        if(root.enabled)//Если активирована кнопка, то...
            tphKnopkaPlan.pressed ? Qt.darker(clrKnopki, root.maxDarker) : clrKnopki
        else//Если деактивирована кнопка, то...
            Qt.darker(clrKnopki, root.minDarker)
    }
    //Сигналы
    signal clicked();
    //Функции.
    //Для Авроры комментируем TapHandler, расскомментируем MouseArea и наоборот.
    TapHandler {//Обработка нажатия, замена MouseArea с Qt5.10
        id: tphKnopkaPlan
		enabled: root.enabled
        onTapped: {
            if(root.enabled)//Если активирована кнопка, то...
                root.clicked();//Обрабатываем клик.
        }
    }
    /*
    MouseArea {
        id: maKnopkaPlan
        anchors.fill: root
		enabled: root.enabled
        onClicked: {
            if(root.enabled)//Если активирована кнопка, то...
                root.clicked();//Обрабатываем клик.
        }
    }
    */
    Rectangle {
        id: rctKnopkaPlan
        height: root.ntWidth*root.ntCoff
        width: height
        anchors.centerIn: root

        color: {
            if(root.enabled)//Если активирована кнопка, то...
                tphKnopkaPlan.pressed ? Qt.darker(clrFona, root.maxDarker) : clrFona
                //maKnopkaPlan.containsMouse ? Qt.darker(clrFona, root.maxDarker) : clrFona
            else//Если деактивирована кнопка, то...
                Qt.darker(clrFona, root.minDarker)
        }
        border.color: root.clrShtrih
        border.width: width/8/4
        radius: width/4

        //Стрелка вверх методом DCKnopkaVihod: сетка 8x8, штрих в одну точку
        //(единица = 1/8 ширины), окончания штрихов скруглены (radius = половина
        //штриха), наконечник заострён (залитый треугольник Canvas).
        Rectangle {//Стержень стрелки: вертикальная капсула по центру поля.
            id: rctVsterzhen
            width: rctKnopkaPlan.width/8
            height: rctKnopkaPlan.height/8*4.4
            x: (rctKnopkaPlan.width - width)/2
            y: rctKnopkaPlan.height/8*2.6
            color: root.clrShtrih
            radius: width/2
        }
        Canvas {//Наконечник: верхняя и нижняя грани сходятся в точку.
            id: cvNakonechnik
            anchors.fill: rctKnopkaPlan
            antialiasing: true
            onPaint: {
                const ctx = getContext("2d");
                ctx.reset();
                const ntEd = rctKnopkaPlan.width/8;
                const ntSer = rctKnopkaPlan.width/2;
                ctx.fillStyle = root.clrShtrih;
                ctx.beginPath();
                ctx.moveTo(ntSer, ntEd*0.9);
                ctx.lineTo(ntSer - ntEd*1.9, ntEd*2.9);
                ctx.lineTo(ntSer + ntEd*1.9, ntEd*2.9);
                ctx.closePath();
                ctx.fill();
            }
            Connections {
                target: root
                function onClrShtrihChanged() {
                    cvNakonechnik.requestPaint()//Активность и нажатие перекрашивают.
                }
            }
        }
    }
}
