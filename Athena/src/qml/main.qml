import QtQuick 2.7
import QtQuick.Window 2.3
import QtQuick.Controls 1.4
import QtQuick.Controls.Styles 1.4
import QtQuick.Layouts 1.0
import QtQml 2.2
import ZSS 1.0 as ZSS
Window {
    id:roots;
    visible: true;
    width: screen.width;
    height: screen.height - 100;
//    onScreenChanged: {
//        width = screen.width;
//        height = screen.height - 100;
//        minimumHeight = height;
//        minimumWidth = width;
//        maximumHeight = height;
//        maximumWidth = width;
//    }

    minimumHeight: height;
    minimumWidth: width;
    maximumHeight: height;
    maximumWidth: width;
    color:"transparent";
//    flags:Qt.FramelessWindowHint
    flags: Qt.WA_TranslucentBackground
//    Shortcut{
//        sequence: "Ctrl+q"
//        onActivated: {
//            Qt.quit();
//        }
//    }
    property int mouse_x : 0
    property int mouse_y : 0
    property int pos_x : 0
    property int pos_y : 0
    property bool ctrlC : false;
    property bool coordination_mode_float : false;
    Shortcut{
        sequence: "esc";
        onActivated: {
            roots.coordination_mode_float = !roots.coordination_mode_float
        }
    }
    Shortcut{
        sequence: "Ctrl+c";
        onActivated: {
            interaction.setCtrlC();
            ctrlC = !ctrlC;
        }
    }
    Timer{
        id:fpsTimer;
        interval:1000;
        running:true;
        repeat:true;
        onTriggered: {
            fps.text = (interaction.getFPS()).toString() + "\n" + (interaction.getMedusaFPS(0)).toString()+ "\n" + (interaction.getMedusaFPS(1)).toString();
        }
    }
    ZSS.Interaction4Field { id : interaction }
    Row {
        spacing: 0;

        TabView{
            property int tabHeight : 20
            property int viewerWidth : 95;
            property int viewerHeight : roots.height - tabHeight;
            property int fieldWidth : (roots.height - tabHeight)*4/3;
            property int fieldHeight : roots.height - tabHeight;
            id:fields;
            width:(roots.height - fields.tabHeight)*4/3 + fields.viewerWidth;
            height:roots.height;
            currentIndex:1;
            Repeater{
                model:["Origin","Filtered B","Filtered Y"];
                Tab{
                    anchors.fill: parent;
                    title:modelData;
                    Rectangle{
                        border.color: "#555";
                        border.width: 1;
                        color:"transparent";
                        width:parent.width;
                        height:parent.height;
                        ZSS.Field{
                            property int _index:index;
                            type:_index+1;
                            draw:_index == fields.currentIndex;
                            width:fields.fieldWidth;
                            height:fields.fieldHeight;
                            anchors.right: parent.right;
                            onWidthChanged: {
                                resetSize(width,height);
                            }
                            onHeightChanged: {
                                resetSize(width,height);
                            }
                            Component.onCompleted: {
                                resetSize(width,height);
                            }
                        }
                        SideRobotViewer{
                            property int _index:index;
                            type:_index+1;
                            draw:_index == fields.currentIndex;
                            width:fields.viewerWidth;
                            height:fields.viewerHeight;
                        }
                    }
                }
            }
            style: TabViewStyle {
                frameOverlap: 0
                tabOverlap: 0
                tab: Rectangle {
                    color: styleData.selected ? "#303030" : "grey"
                    implicitWidth: fields.width/fields.count;
                    implicitHeight: 20
                    Text {
                        id: text
                        anchors.centerIn: parent
                        text: styleData.title
                        color: styleData.selected ? "#dddddd" : "black"
                    }
                }
            }
            Text{
               id : fpsWord;
               text : qsTr("FPS");
               x:parent.width - 70;
               y:5;
               color:"white";
               font.pointSize: 10;
               font.weight:  Font.Bold;
            }
            Text{
               id : fps;
               text : "0"
               x:parent.width - 30;
               y:5;
               color:"#3CC77F";
               font.pointSize: 12;
               font.weight:  Font.Bold;
            }
            Text{
                x:fields.viewerWidth + 10;
                y:5;
                visible:!coordination_mode_float;//roots.mouse_x > 0 && roots.mouse_y > 0
                color:"white";
                id:positionDisplay;
                text:qsTr("( " + roots.pos_x + " , " + roots.pos_y + " )");
                font.pointSize: 10;
                font.weight:  Font.Bold;
            }
            Text{
                x:roots.mouse_x+10;
                y:roots.mouse_y+5;
                visible:roots.mouse_x > 0 && roots.mouse_y > 0
                color:"white";
                id:positionDisplay2;
                text:qsTr("( " + roots.pos_x + " , " + roots.pos_y + " )");
                font.pointSize: 10;
//                font.weight:  Font.Bold;
            }
            Rectangle{
                visible:coordination_mode_float;
                width:fields.fieldWidth;
                height:1;
                x:fields.viewerWidth;
                y:roots.mouse_y;
            }
            Rectangle{
                visible:coordination_mode_float;
                width:1;
                height:fields.fieldHeight;
                x:roots.mouse_x;
                y:0;
            }
            MouseArea{
                anchors.fill: parent;
                width:fields.fieldWidth;
                height:fields.fieldHeight;
                hoverEnabled: true;
                acceptedButtons: Qt.NoButton;
                cursorShape:(mouseX < fields.viewerWidth || !coordination_mode_float) ? Qt.ArrowCursor : Qt.CrossCursor
                onPositionChanged: {
                    if(mouseX < fields.viewerWidth){
                        roots.mouse_x = -1
                        roots.mouse_y = -1
                        return;
                    }
                    if (roots.coordination_mode_float){
                        roots.mouse_x = mouseX
                        roots.mouse_y = mouseY
                    }else{
                        roots.mouse_x = -1
                        roots.mouse_y = -1
                    }
                    roots.pos_x = (interaction.getRealX(mouseX - fields.viewerWidth)).toString();
                    roots.pos_y = (interaction.getRealY(mouseY)).toString();
                }
                onExited: {
                    roots.mouse_x = -1
                    roots.mouse_y = -1
                }
            }
        }
        ControlBoard{
            id:controlBoard;
            width:roots.width - fields.width;
            height:parent.height;
        }
    }

    Timer {
        id: startAthenaTimer;
        interval: 100;
        running: false;
        repeat: false;
        onTriggered: {
            startRest();
        }
    }

    // Auto initialization : added by Teleporter-20001
    property bool quickStart : false;
    property bool shouldBeYellow : false;
    property bool shouldBeRight : false;
    property bool shouldBeReal : true;

    function considerToStartgrsim() {
        // start grsim if in simulation
        if (controlBoard.simConnectButton) {
            var simConnectButton = controlBoard.simConnectButton;
            console.log("Sim Connect Button found.");
            if (simConnectButton.enabled && !shouldBeReal && !simConnectButton.checked) {
                simConnectButton.clicked();
                console.log("Sim Connect Button clicked.");
            } else {
                console.log("Sim Connect Button is not enabled or not used.");
            }
        } else {
            console.log("Sim Connect Button not found or ControlBoard not ready.");
        }
    }

    function startRest() {
        console.log("Main window loaded, starting auto initialization...");

        // set vision channel
        // Use the alias 'visionComboBox' defined in ControlBoard.qml
        if (controlBoard.visionComboBox) {
            var comboBox = controlBoard.visionComboBox; // Access via alias
            console.log("ComboBox found via alias.");
            // find camera system
            var targetString = shouldBeReal ? "en" : "wl";
            var foundIndex = -1;
            
            var interfaceList = comboBox.model;
            for (var i = 0; i < interfaceList.length; i++) {
                var itemText = interfaceList[i].text || interfaceList[i].display || (typeof interfaceList[i] === 'string' ? interfaceList[i] : JSON.stringify(interfaceList[i]));
                console.log("Checking item:", i, itemText); // Debug output
                if (itemText && itemText.startsWith(targetString)) {
                    foundIndex = i;
                    break;
                }
            }

            if (foundIndex !== -1) {
                // Ensure the model item exists before trying to access it
                var foundItemText = comboBox.textAt(foundIndex);
                 if (!foundItemText) {
                     if (typeof comboBox.model.get === 'function') {
                        var itemObj = comboBox.model.get(foundIndex);
                        foundItemText = itemObj.text || itemObj.display || (typeof itemObj === 'string' ? itemObj : JSON.stringify(itemObj));
                     } else if (Array.isArray(comboBox.model)) {
                         foundItemText = comboBox.model[foundIndex].toString();
                     }
                 }
                console.log("Found camera system: " + foundItemText);
                comboBox.currentIndex = foundIndex;
            } else {
                console.log("Camera system starting with '" + targetString + "' not found");
            }
        } else {
            console.log("Vision ComboBox alias 'visionComboBox' not found or ControlBoard not ready.");
        }

        // connect to real robots
        if (controlBoard.visionSetRealSwitch) {
            var isReal = controlBoard.visionSetRealSwitch.checked;
            console.log("Vision Set Real Switch found, current state: " + isReal);
            if (!isReal && shouldBeReal) {
                controlBoard.visionSetRealSwitch.checked = true;
                console.log("Vision Set Real Switch set to true.");
            } else if (isReal && !shouldBeReal) {
                controlBoard.visionSetRealSwitch.checked = false;
                console.log("Vision Set Real Switch set to false.");
            } else {
                console.log("Vision Set Real Switch is already in the desired state.");
            }
        } else {
            console.log("Vision Set Real Switch not found or ControlBoard not ready.");
        }

        // check all cameras
        if (controlBoard.allCameraButton) {
            var allCameraButton = controlBoard.allCameraButton;
            console.log("All Camera Button found.");
            for (var i = 0; i < allCameraButton.children.length; ++i) {
                var checkbox = allCameraButton.children[i];
                if (checkbox && checkbox.hasOwnProperty('checked')) {
                    if (!checkbox.checked) {
                        checkbox.checked = true;
                        console.log("Checkbox " + i + " set to true.");
                    } else {
                        console.log("Checkbox " + i + " is already true.");
                    }
                }
                break;  // for only check the first camera
            }
        } else {
            console.log("All Camera Button not found or ControlBoard not ready.");
        }

        // connect vision
        if (controlBoard.visionConnectButton) {
            var connectButton = controlBoard.visionConnectButton;
            console.log("Vision Connect Button found.");
            if (connectButton.enabled) {
                connectButton.clicked();
                console.log("Vision Connect Button clicked.");
            } else {
                console.log("Vision Connect Button is not enabled.");
            }
        } else {
            console.log("Vision Connect Button not found or ControlBoard not ready.");
        }


        // choose Medusa channel
        if (controlBoard.medusaComboBox) {
            var medusaComboBox = controlBoard.medusaComboBox;
            console.log("Medusa ComboBox found.");
            // find Medusa channel
            var targetString = shouldBeReal ? "wl" : "lo";
            var foundIndex = -1;
            
            var interfaceList = medusaComboBox.model;
            for (var i = 0; i < interfaceList.length; i++) {
                var itemText = interfaceList[i].text || interfaceList[i].display || (typeof interfaceList[i] === 'string' ? interfaceList[i] : JSON.stringify(interfaceList[i]));
                console.log("Checking item:", i, itemText); // Debug output
                if (itemText && itemText.startsWith(targetString)) {
                    foundIndex = i;
                    break;
                }
            }

            if (foundIndex !== -1) {
                // Ensure the model item exists before trying to access it
                var foundItemText = medusaComboBox.textAt(foundIndex);
                 if (!foundItemText) {
                     if (typeof medusaComboBox.model.get === 'function') {
                        var itemObj = medusaComboBox.model.get(foundIndex);
                        foundItemText = itemObj.text || itemObj.display || (typeof itemObj === 'string' ? itemObj : JSON.stringify(itemObj));
                     } else if (Array.isArray(medusaComboBox.model)) {
                         foundItemText = medusaComboBox.model[foundIndex].toString();
                     }
                 }
                console.log("Found Medusa channel: " + foundItemText);
                medusaComboBox.currentIndex = foundIndex;
            } else {
                console.log("Medusa channel starting with '" + targetString + "' not found");
            }
        } else {
            console.log("Medusa ComboBox alias 'medusaComboBox' not found or ControlBoard not ready.");
        }

        // select Medusa side
        if (controlBoard.medusaSide) {
            var isRight = controlBoard.medusaSide.checked;
            console.log("Medusa Side found, current state: " + isRight);
            if (!isRight && shouldBeRight) {
                controlBoard.medusaSide.checked = true;
                console.log("Medusa Side set to right.");
            } else if (isRight && !shouldBeRight) {
                controlBoard.medusaSide.checked = false;
                console.log("Medusa Side set to left.");
            } else {
                console.log("Medusa Side is already in the desired state.");
            }
        } else {
            console.log("Medusa Side not found or ControlBoard not ready.");
        }

        // set Medusa color
        if (!shouldBeYellow) {  // blue
            if (controlBoard.medusaConnectBlue) {
                var blueButton = controlBoard.medusaConnectBlue;
                console.log("Medusa Connect Blue Button found.");
                if (blueButton.enabled) {
                    blueButton.clicked();
                    blueButton.clicked();
                    console.log("Medusa Connect Blue Button clicked twice.");
                } else {
                    console.log("Medusa Connect Blue Button is not enabled.");
                }
            } else {
                console.log("Medusa Connect Blue Button not found or ControlBoard not ready.");
            }
        } else {    // yellow
            if (controlBoard.medusaConnectYellow) {
                var yellowButton = controlBoard.medusaConnectYellow;
                console.log("Medusa Connect Yellow Button found.");
                if (yellowButton.enabled) {
                    yellowButton.clicked();
                    yellowButton.clicked();
                    console.log("Medusa Connect Yellow Button clicked twice.");
                } else {
                    console.log("Medusa Connect Yellow Button is not enabled.");
                }
            } else {
                console.log("Medusa Connect Yellow Button not found or ControlBoard not ready.");
            }
        }

        // start Medusa
        if (controlBoard.medusaStart) {
            var medusaStartButton = controlBoard.medusaStart;
            console.log("Medusa start button found");
            if (medusaStartButton.enabled) {
                medusaStartButton.clicked();
                console.log("Medusa start button clicked");
            } else {
                console.log("Medusa start button is not enabled");
            }
        } else {
            console.log("Medusa start button not found or ControlBoard not ready.");
        }

        // click "Filtered Y" if should be yellow
        if (fields.currentIndex !== 2 && shouldBeYellow) {
            fields.currentIndex = 2;
            console.log("Filtered Y tab selected.");
        } else if (fields.currentIndex !== 1 && !shouldBeYellow) {
            fields.currentIndex = 1;
            console.log("Filtered B tab selected.");
        } else {
            console.log("Filtered tab is already right.");
        }

        console.log("Auto initialization completed.");
    }

    Component.onCompleted: {
        if (quickStart) {
            considerToStartgrsim();
            if (!shouldBeReal) {
                startAthenaTimer.start();
            } else {
                startRest();
            }
        }
    }
}
