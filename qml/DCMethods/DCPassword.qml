import QtQuick //2.15

import DCButtons 1.0//Импортируем кнопки
//DCPassword - ШАБЛОН ДЛЯ РАБОТЫ С ВВОДОМ ПАРОЛЕЙ.
Item {
    id: root
	property real rlOpacity: 1//Сквозная прозрачность виджета (приложение задаёт извне).
    //Свойства
    property alias password: txnTextInput.text //Текст
	property alias textInput: txnTextInput//Передаём в виде свойства весь объект TextInput
    property alias radius: rctTextInput.radius//Радиус рабочей зоны
    property color clrFona: "transparent"//Цвет фона (плотность rlOpacity наложенная).
    property color clrFonaPass: "transparent"//Цвет фона поля (плотность rlOpacity).
    property bool passTrue: true;//false - пароль неверный.
    property color clrTexta: "black"//цвет текста
    property color clrKnopki: "yellow"//цвет Кнопок
    property color clrBorder: "transparent"//цвет границы
    property int  ntWidth: 2
    property int ntCoff: 8
    property real tapKnopkaZakrit: 1
    property real tapKnopkaOk: 1
    property string placeholderTextTrue: ""//Текст в строке, подсказывающий, что нужно вводить юзеру
    property string placeholderTextFalse: ""//Текст в строке,подсказывающий,что нужно вводить юзеру при ошибке
    property alias placeholderColor: txtTextInput.color//Цвет текста подсказки
    //Сигналы
	signal clickedOk(var strPassword);//Сигнал нажатия Enter
	signal clickedOtmena();//Сигнал нажатия Escape
    //Функции
	Rectangle {
		id: rctPassword
		anchors.fill: root
        color: Qt.alpha(root.clrFona, root.rlOpacity)//Фон с плотностью rlOpacity.
        radius: root.ntCoff/2
		visible: {
			if(root.visible){//Если видимый виджет, то...
				txnTextInput.readOnly = false;//Можно редактировать.
				txnTextInput.focus = true;//Фокусируемся.
				txnTextInput.forceActiveFocus();//Напрямую форсируем фокус, по другому не работает.
				return true;//Видимый
			}
			else{//Если невидимый виджет, то...
				txnTextInput.readOnly = true;//Нельзя редактировать.
				txnTextInput.focus = false;//Не фокусируемся.
				return false;//Невидимый
			}
		}			
        DCKnopkaZakrit {//Кнопка Отмены удаления.
            opacity: root.rlOpacity//Кнопка гасится вместе с контейнером.
            id: knopkaOtmena
            ntWidth: root.ntWidth
            ntCoff: root.ntCoff
            anchors.verticalCenter: rctPassword.verticalCenter
            anchors.left:rctPassword.left
            clrKnopki: root.clrKnopki
            tapHeight: root.ntWidth*root.ntCoff+root.ntCoff; tapWidth: tapHeight*root.tapKnopkaZakrit
            onClicked: root.clickedOtmena();//Запускаем сигнал Отмены удаления.
        }
		Rectangle {
			id: rctTextInput
			anchors.top: rctPassword.top
            anchors.bottom: rctPassword.bottom
            anchors.left: knopkaOtmena.right
            anchors.right: knopkaOk.left

			color: Qt.alpha(root.clrFonaPass, root.rlOpacity)//Фон с плотностью rlOpacity.
			border.color: root.clrBorder
            border.width: root.ntCoff/8
            radius: root.ntCoff/2
			clip: true//Обрезаем текст, который выходит за границы этого прямоугольника.
			TextInput {//Область текста.
				id: txnTextInput
				anchors.centerIn: rctTextInput
                color: root.passTrue ? clrTexta : "#9c3a3a"//Заданный цвет текста или серо красный.
				horizontalAlignment: TextInput.AlignHCenter
				verticalAlignment: TextInput.AlignVCenter
				echoMode: TextInput.Password
				text: ""
				font.pixelSize: rctTextInput.height - root.ntCoff//размер шрифта текста.
				maximumLength: 32//Максимальная длина пароля pdf документа. Но не меньше 6 символов.
				readOnly: true//Запрещено редакрировать.
				focus: false//Без фокуса.
				selectByMouse: true//пользователь может использовать мышь/палец для выделения текста.
				//cursorPosition: text.length;//Курсор в конец текста
				cursorVisible: true//Курсор сделать видимым
				Keys.onPressed: (event) => {//Это запись для Qt6, для Qt5 нужно удалить event =>
					if((event.key === 16777220)||(event.key === 16777221)){//Код 16777220 и 16777221 - Enter
						root.clickedOk(txnTextInput.text);//Излучаем сигнал о том, что нажат Enter.
                        event.accepted = true;//Enter не использовался в сочетания клавишь с другими клавишами
					}
					if(event.key === Qt.Key_Escape){
						root.clickedOtmena();//Излучаем сигнал о том, что нажат Ecape
					}
					//console.log(event.key);
				}
				Text {//Текст, подсказывающий пользователю, что нужно вводить.
					id: txtTextInput
					anchors.centerIn: txnTextInput
                    text: root.passTrue ? root.placeholderTextTrue : placeholderTextFalse
                    font.pixelSize: root.ntWidth*root.ntCoff//размер шрифта текста.
                    horizontalAlignment: Text.AlignHCenter
					verticalAlignment: Text.AlignVCenter
                    color: root.passTrue ? "#F0F0F0" : "#9c3a3a"//Светло серый цвет или серо красный
					visible: !txnTextInput.text
					onVisibleChanged: {//Если изменилась видимость, то...
						if(text){//(Защита от пустого текста) Если не пустой текст, то...
							if(visible){//Если подсказка становится видимой, то...
								if (!rctTextInput || !txtTextInput) return;//Если объект уничтожен, выходим
								if (rctTextInput.height <= 0) return; //от отрицательного или нулевого размера
								if(rctTextInput.width > txtTextInput.width){//Если длина строки > длины текста
                                    for(var ltShag = txtTextInput.font.pixelSize;
													ltShag < rctTextInput.height-root.ntCoff; ltShag++){
										if(txtTextInput.width < rctTextInput.width){//длина текста<динны строк
											txtTextInput.font.pixelSize = ltShag;//Увеличиваем размер шрифта
											if(txtTextInput.width > rctTextInput.width){//Но, если переборщили
												txtTextInput.font.pixelSize--;//То уменьшаем размер шрифта и..
												return;//Выходим из увеличения шрифта.
											}
										}
									}
								}
								else{//Если длина строки меньше длины текста, то...
									for(let ltShag = txtTextInput.font.pixelSize; ltShag > 0; ltShag--){
										if(txtTextInput.width > rctTextInput.width)//текст дилиннее строки,то.
											txtTextInput.font.pixelSize = ltShag;//Уменьшаем размер шрифта.
										else break;//Для выхода из цикла, как только условие выполнено
									}
								}
							}
						}
					}	
				}
			}
			onWidthChanged: {//Если если изменилась ширина прямоугольника, то...
				if(txtTextInput.text){//(Защита от пустого текста) Если не пустой текст, то...
					if(txtTextInput.visible){//Если подсказка становится видимой, то...
						if (!rctTextInput || !txtTextInput) return;//Если объект уничтожен, выходим
						if (rctTextInput.height <= 0) return; //от отрицательного или нулевого размера
						if(rctTextInput.width > txtTextInput.width){//Если длина строки > длины текста
                            for(var ltShag = txtTextInput.font.pixelSize;
											ltShag < rctTextInput.height-root.ntCoff; ltShag++){
								if(txtTextInput.width < rctTextInput.width){//длина текста<динны строк
									txtTextInput.font.pixelSize = ltShag;//Увеличиваем размер шрифта
									if(txtTextInput.width > rctTextInput.width){//Но, если переборщили
										txtTextInput.font.pixelSize--;//То уменьшаем размер шрифта и..
										return;//Выходим из увеличения шрифта.
									}
								}
							}
						}
						else{//Если длина строки меньше длины текста, то...
							for(let ltShag = txtTextInput.font.pixelSize; ltShag > 0; ltShag--){
								if(txtTextInput.width > rctTextInput.width)//текст дилиннее строки,то.
									txtTextInput.font.pixelSize = ltShag;//Уменьшаем размер шрифта.
								else break;//Для выхода из цикла, как только условие выполнено
							}
						}
					}
				}
				if(txnTextInput.text){//(Защита от пустого текста) Если не пустой текст, то...
					if(txnTextInput.visible){//Если Пароль становится видимой, то...
						if (!rctTextInput || !txtTextInput) return;//Если объект уничтожен, выходим
						if (rctTextInput.height <= 0) return; //от отрицательного или нулевого размера
						if(rctTextInput.width > txnTextInput.width){//Если длина строки > длины текста
							for(let ltShag = txnTextInput.font.pixelSize;
											ltShag < rctTextInput.height-root.ntCoff; ltShag++){
								if(txnTextInput.width < rctTextInput.width){//длина текста<динны строк
									txnTextInput.font.pixelSize = ltShag;//Увеличиваем размер шрифта
									if(txnTextInput.width > rctTextInput.width){//Но, если переборщили
										txnTextInput.font.pixelSize--;//То уменьшаем размер шрифта и..
										return;//Выходим из увеличения шрифта.
									}
								}
							}
						}
						else{//Если длина строки меньше длины текста, то...
							for(let ltShag = txnTextInput.font.pixelSize; ltShag > 0; ltShag--){
								if(txnTextInput.width > rctTextInput.width)//текст дилиннее строки,то.
									txnTextInput.font.pixelSize = ltShag;//Уменьшаем размер шрифта.
								else break;//Для выхода из цикла, как только условие выполнено
							}
						}
					}
				}
			}
		}
        DCKnopkaOk{//Кнопка подтверждения пароля.
            id: knopkaOk
            ntWidth: root.ntWidth
            ntCoff: root.ntCoff
            anchors.verticalCenter: rctPassword.verticalCenter
            anchors.right: rctPassword.right
            clrKnopki: root.clrKnopki
            tapHeight: root.ntWidth*root.ntCoff+root.ntCoff; tapWidth: tapHeight*root.tapKnopkaOk
            onClicked: {
				var password = txnTextInput.text;
				txnTextInput.text = "";
                root.clickedOk(password);//Сигнал подтверждения Пароля.
            }
        }
	}
	onPassTrueChanged: {//Если изменился флаг правильного пароля или нет, то...
		if(txtTextInput.text){//(Защита от пустого текста) Если не пустой текст, то...
			if(txtTextInput.visible){//Если подсказка становится видимой, то...
				if (!rctTextInput || !txtTextInput) return;//Если объект уничтожен, выходим
				if (rctTextInput.height <= 0) return; //от отрицательного или нулевого размера
				if(rctTextInput.width > txtTextInput.width){//Если длина строки > длины текста
                    for(var ltShag = txtTextInput.font.pixelSize;
									ltShag < rctTextInput.height-root.ntCoff; ltShag++){
						if(txtTextInput.width < rctTextInput.width){//длина текста<динны строк
							txtTextInput.font.pixelSize = ltShag;//Увеличиваем размер шрифта
							if(txtTextInput.width > rctTextInput.width){//Но, если переборщили
								txtTextInput.font.pixelSize--;//То уменьшаем размер шрифта и..
								return;//Выходим из увеличения шрифта.
							}
						}
					}
				}
				else{//Если длина строки меньше длины текста, то...
					for(let ltShag = txtTextInput.font.pixelSize; ltShag > 0; ltShag--){
						if(txtTextInput.width > rctTextInput.width)//текст дилиннее строки,то.
							txtTextInput.font.pixelSize = ltShag;//Уменьшаем размер шрифта.
						else break;//Для выхода из цикла, как только условие выполнено
					}
				}
			}
		}
	}
	onPasswordChanged: {//Если вводится пароль, то...
		if(txnTextInput.text){//(Защита от пустого текста) Если не пустой текст, то...
			if(txnTextInput.visible){//Если Пароль становится видимой, то...
				if (!rctTextInput || !txnTextInput) return;//Если объект уничтожен, выходим
				if (rctTextInput.height <= 0) return; //от отрицательного или нулевого размера
				if(rctTextInput.width > txnTextInput.width){//Если длина строки > длины текста
                    for(var ltShag = txnTextInput.font.pixelSize;
									ltShag < rctTextInput.height-root.ntCoff; ltShag++){
						if(txnTextInput.width < rctTextInput.width){//длина текста<динны строк
							txnTextInput.font.pixelSize = ltShag;//Увеличиваем размер шрифта
							if(txnTextInput.width > rctTextInput.width){//Но, если переборщили
								txnTextInput.font.pixelSize--;//То уменьшаем размер шрифта и..
								return;//Выходим из увеличения шрифта.
							}
						}
					}
				}
				else{//Если длина строки меньше длины текста, то...
					for(let ltShag = txnTextInput.font.pixelSize; ltShag > 0; ltShag--){
						if(txnTextInput.width > rctTextInput.width)//текст дилиннее строки,то.
							txnTextInput.font.pixelSize = ltShag;//Уменьшаем размер шрифта.
						else break;//Для выхода из цикла, как только условие выполнено
					}
				}
			}
		}
	}
}
