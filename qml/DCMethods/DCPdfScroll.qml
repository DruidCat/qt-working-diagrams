import QtQuick
//DCPdfScroll - скролл страниц pdf документа
Item {
    id: root
    //Свойства
    property var flickable//Скрытый указатель на TabView внутри PdfMultiPageView
    property int currentPage: -1//Номер действующей страницы (привязывается к pmpDoc.currentPage)
    property int pageCount: 0//Количество страниц в документе
    readonly property int ntStepScroll: 10//Документ листается клавишами за 10 нажатий на страницу.
    readonly property real rlEps: 2//Допуск в пикселях при проверке достижения края страницы.
    readonly property real viewWidth: flickable ? flickable.width : 0//Ширина видимой области
    readonly property real viewHeight: flickable ? flickable.height : 0//Высота видимой области
    property bool blDovodIdet: false//true - движок доводит страницу до начала, клавиши игнорируются.
    readonly property int ntDovodIdleMs: 120//Сколько мс contentX/contentY стоят неподвижно: довод окончен.
    //Слушатели движущегося контента через биндинг-свойства: Connections с поздним
    //var-target печатает ложное предупреждение движка (issue #792), здесь его нет.
    readonly property real fkContentX: flickable ? flickable.contentX : 0//Зеркало contentX скрытого вида.
    readonly property real fkContentY: flickable ? flickable.contentY : 0//Зеркало contentY скрытого вида.
    onFkContentXChanged: { if(blDovodIdet) tmrDovodIdle.restart() }//Движение - взводим сторожа.
    onFkContentYChanged: { if(blDovodIdet) tmrDovodIdle.restart() }//Движение - взводим сторожа.
    //Сигналы.
    signal sgnGoToPage(int ntStranica)//Просьба перейти на страницу (вместо присваивания currentPage).
    //Настройки
    onFlickableChanged: {//Проверяем, что внутри действительно TableView.
		if(flickable && !flickable.itemAtCell)
			console.warn("DCPdfScroll: у flickable нет itemAtCell, скролл по страницам работать не будет.")
	}
    //Функции.
	function fnDovodNachat(){//Перед каждой просьбой перелистнуть страницу взводим блокировку клавиш.
		blDovodIdet = true//Клавиши игнорируются, пока движок доводит страницу до начала.
		tmrDovodIdle.restart();//Если сдвига contentX/contentY не будет вовсе, сторож снимет блокировку.
	}
    function pageRect(){//Геометрия действующей страницы в пикселях контента. null - делегата ещё нет.
		if(!flickable || !flickable.itemAtCell || currentPage < 0) return null
		const cnItem = flickable.itemAtCell(Qt.point(0, currentPage))//TableView: колонка 0, строка = страница
		if(!cnItem) return null
		return { top: cnItem.y, bottom: cnItem.y + cnItem.height, width: cnItem.width }
	} 
    function maxY(rect){//Максимальная contentY на странице. Если страница влезает во view, то равна верху.
		return Math.max(rect.top, rect.bottom - viewHeight + flickable.bottomMargin)
    }
    function clampX(x, rect){//Ограничение координаты X в пределах страницы.
        const cnWidth = Math.max(flickable.contentWidth, rect.width)//Ширина контента
		return Math.max(0, Math.min(x, Math.max(0, cnWidth + flickable.rightMargin - viewWidth)))
    }
	function clampY(y, rect){//Ограничение координаты Y в пределах страницы.
		const cur = flickable.contentY
		const lo = Math.min(rect.top, cur)//Уже выше верха - выше не пускаем, но и не дёргаем.
		const hi = Math.max(maxY(rect), cur)//Уже ниже низа - ниже не пускаем, но и не дёргаем.
		return Math.max(lo, Math.min(y, hi))
	}
	function stepY(rect){//Шаг скролла по вертикали.
		//Коэффициент 0.9 оставляет около 10 % перекрытия, чтобы взгляд не терял строку
		return Math.min((rect.bottom - rect.top) / ntStepScroll, viewHeight * 0.9)
	}
	function stepX(rect){//Шаг скролла по горизонтали.
		//Коэффициент 0.9 оставляет около 10 % перекрытия, чтобы взгляд не терял строку
		return Math.min(rect.width / ntStepScroll, viewWidth * 0.9)
	}
    function fnKeyVniz(){//Функция скролла вниз страницы.
        if(blDovodIdet) return//Идёт довод страницы движком — клавиша игнорируется, от дёрганья.
        const rect = pageRect()
        if(!rect) return//Страница ещё не готова.
        if(flickable.contentY >= maxY(rect) - rlEps && (currentPage + 1) < pageCount){//Достигли низа.
            fnDovodNachat()//Блокируем клавиши на время анимации довода.
            sgnGoToPage(currentPage + 1)//Листаем на +1 страницу.
        }
        else//Иначе двигаем документ на шаг.
            flickable.contentY = clampY(flickable.contentY + stepY(rect), rect)
    }
    function fnKeyVverh(){//Функция скролла вверх страницы.
        if(blDovodIdet) return//Идёт довод страницы движком — клавиша игнорируется, от дёрганья.
        const rect = pageRect()
        if(!rect) return
        if(flickable.contentY <= rect.top + rlEps && currentPage > 0){//Достигли верха страницы.
            fnDovodNachat()//Блокируем клавиши на время анимации довода.
            sgnGoToPage(currentPage - 1)//Листаем на -1 страницу.
        }
        else
            flickable.contentY = clampY(flickable.contentY - stepY(rect), rect)
    }
    function fnKeyVlevo(){//Функция скролла влево страницы.
        if(blDovodIdet) return//Идёт довод страницы движком — клавиша игнорируется, от дёрганья.
        const rect = pageRect()
        if(!rect) return
        flickable.contentX = clampX(flickable.contentX - stepX(rect), rect)
    }
    function fnKeyVpravo(){//Функция скролла вправо страницы.
        if(blDovodIdet) return//Идёт довод страницы движком — клавиша игнорируется, от дёрганья.
        const rect = pageRect()
        if(!rect) return
        flickable.contentX = clampX(flickable.contentX + stepX(rect), rect)
    }
    function fnPageMove(dx, dy){//Функция движения pdf мышкой с ограничением в границах страницы.
        const rect = pageRect()
        if(!rect) return
        flickable.contentX = clampX(flickable.contentX + dx, rect)
        flickable.contentY = clampY(flickable.contentY + dy, rect)
    }
    Timer {//Сторож окончания довода: срабатывает, когда контент перестал двигаться.
        id: tmrDovodIdle
        interval: root.ntDovodIdleMs; running: false; repeat: false
        onTriggered: root.blDovodIdet = false//Довод окончен, клавиши снова работают.
    }
}
