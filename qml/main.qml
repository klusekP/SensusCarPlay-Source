import QtQuick 2.0

Item {
    id: root
    width: 768; height: 1024
    property int placeX: 0
    property int placeY: 0
    property int placeWidth: 0
    property int placeHeight: 0
    property int banner: 0
    property int full: 0
    property string version: "1.0.10 beta"
    property int activePane: 0
    property int nativeHost: 0
    property int running: 0
    property int ms: 0
    property int step: 0
    property int problem: 0
    property int wall: 0
    property int shownToPhone: 0
    property int phone: 0
    property int asked: 0
    property int joined: 0
    property int paired: 0
    property int verified: 0
    property int chip: 0
    property int session: 0
    property int offers: 0
    property int live: 0
    property int mainPictures: 0
    property int mainWidth: 0
    property int mainHeight: 0
    property int mapPictures: 0
    property int mapWidth: 0
    property int mapHeight: 0
    property int exported: 0
    property int now: 0
    property int playing: 0
    property int mainError: 0
    property int mapDecoder: 0
    property int mapDrawn: 0
    property int mapDisplay: 0
    property int soundKind: 0
    property int sounded: 0
    property int saving: 0
    property int wiped: 0
    property int sure: 0
    // Copying the radio's libraries: 1 it goes on, 2 done, 3 no stick, 4 failed
    property int libraries: 0
    property int libraryDone: 0
    property int libraryCount: 0
    property int libraryKept: 0
    property int libraryCopying: 0
    property string libraryGuide: libraries===1 ? (libraryCopying ? "Copying to the USB stick" : "Reading the screen programs")+(libraryCount ? ": "+libraryDone+" of "+libraryCount : "")+". Keep the stick in and this screen open." :
        libraries===2 ? "Saved "+libraryKept+" of "+libraryCount+" files. You can remove the USB stick." :
        libraries===3 ? "No USB stick found. Plug one in and tap again." : "The screen programs could not be copied. The report on the USB stick says why."
    // CarPlay without a cable: 1 it works, 2 it is over, 3 it broke off. How far it came over Bluetooth;
    // the car's hotspot: 1 ready, 2 not told, 3 it does not go on; knocks: 1 our answer is lost, 2 the phone got through;
    // far: 1 a guest of the hotspot answers the radio, 2 the iPhone was found there, 4 it agreed to connect
    property int blue: 0
    property int blueStep: 0
    property int blueError: 0
    property int hotspot: 0
    property int knocks: 0
    property int far: 0
    property string blueGuide: "Wireless test: "+(blue===1 ?
        (now ? (mainPictures ? "it works, CarPlay runs without a cable." : "the iPhone is connected, waiting for the picture.") : live ? "the iPhone disconnected. It may come again." : joined ? "the iPhone has reached us over Wi-Fi. Unlock it and allow CarPlay." :
         blueStep<2 ? "starting." : blueStep===2 ? "on the iPhone turn Bluetooth off and on. If nothing happens in a minute, remove the car there and pair it again." :
         blueStep<7 ? "the iPhone is talking to us. Please wait." :
         blueStep===7 ? (hotspot===2 || hotspot===3 ? "please open the car’s Wi-Fi hotspot settings and turn the hotspot on." : "the iPhone wants the Wi-Fi, getting the car’s hotspot ready.") :
         far>=4 ? "the iPhone agreed to connect. Unlock it and wait." : far>=2 ? "the iPhone was found on the hotspot, asking it to connect." : "check that the iPhone is on the car’s hotspot, then wait.") :
        (mainPictures ? "success, CarPlay ran without a cable." : live ? "the iPhone connected, but no picture came." : joined ? "the iPhone reached us over Wi-Fi, but did not finish." :
         blue===3 ? "it stopped unexpectedly." :
         blueStep<2 ? "the car did not let us in, error "+blueError+"." : blueStep===2 ? "the iPhone did not come." :
         blueStep<5 ? "the iPhone came, but did not accept us." : blueStep===5 ? "the iPhone accepted us, but not the signature." :
         blueStep===6 ? "the iPhone accepted us, but did not ask for CarPlay." : blueStep===7 ? "the car did not give us its hotspot." :
         knocks===1 ? "the iPhone called us over Wi-Fi, but our answer did not get back." : far>=4 ? "the iPhone agreed to connect, but did not reach us." : far>=2 ? "the iPhone was found on the hotspot, but did not agree to connect." : far===1 ? "a device on the hotspot answered, but no iPhone with CarPlay." : "nothing on the hotspot answered the radio.")+(exported===1 ? " The report is on the USB stick." : " Save the report to a USB stick (Settings, Test)."))
    Timer { running: !!sure; interval: 5000; onTriggered: sure=0 }
    onRunningChanged: sure=0
    signal wantsFullScreen()
    signal probe(int what)
    property bool over: running>1
    property string guide: running===4 ? "The receiver did not start." :
        running===3 ? "The receiver stopped unexpectedly. Save the report to a USB stick (Settings, Test)." :
        running===2 ? (problem ? "The receiver could not begin." : live ? "Disconnected." : joined ? "The iPhone joined but did not finish connecting." : phone ? "The iPhone was found but did not connect." : "The car did not see the iPhone.")+(exported===1 ? " The report is on the USB stick." : " Save the report to a USB stick (Settings, Test).") :
        running===1 ? (saving ? "Saving the report and files for analysis. Do not remove the USB stick." : step<2 ? "Preparing the receiver. Do not plug in the iPhone yet." :
                       now ? (mainError ? "iPhone connected, but the centre picture does not work. Stop and save the report (Settings, Test)." : "iPhone connected.") :
                       live ? "The iPhone disconnected. Plug it in again or stop the receiver." :
                       joined ? "The iPhone is connecting. Unlock it and allow CarPlay." :
                       phone ? "Calling the iPhone. Unlock it and allow CarPlay." :
                               "Now unlock the iPhone and plug it in with a cable.") :
        "Unplug the iPhone, then tap Connect."
    // 0 waiting, 1 good, 2 bad
    function none(text) { return over ? text : "waiting" }
    function row(name,good,bad,yes,no) { return [name, good ? yes : bad ? no : none("not reached"), good ? 1 : bad ? 2 : 0] }
    property var rows: [
        row("Car firewall", wall===1, wall, "open", "error "+(wall&65535)),
        row("Our receiver", shownToPhone===1, shownToPhone || problem, "announced", "error "+(problem || (shownToPhone&65535))),
        row("iPhone", asked>=200 && asked<300, asked, "accepted the call", asked===1 ? "no answer" : "refused: "+asked),
        row("Connection to us", joined, false, "yes", ""),
        row("Pairing", verified===1, verified===2 || paired===2, "done", "rejected"),
        row("Apple authorisation", chip>0 && chip<65536, chip>=65536, "signed", "chip did not sign"),
        row("Sound", sounded, false, soundKind===1 ? "music" : soundKind===2 ? "speech" : "received", ""),
        row("Centre picture", mainPictures && !mainError, mainError, mainWidth+" × "+mainHeight+"   •   "+mainPictures, "error "+mainError),
        row("Driver display map", mapDrawn && !mapDecoder && !mapDisplay, mapDecoder || mapDisplay, "drawn   •   "+mapDrawn, mapDisplay ? "display error "+mapDisplay : "decoder error "+(mapDecoder&65535))
    ]
    property int autoStart: 0
    property int oldMusic: 0                             // music goes the way it did before 1.0.7
    property int autoFailed: 0                           // 1 it could not be changed, 2 it went off by itself
    property bool big: !!full || !nativeHost
    property int page: 0                                 // 0 the first screen, 1 settings, 2 test
    property bool settings: big && page>0
    onNowChanged: if(now) page=0                         // when the phone has gone, the first screen is there again
    property string words: libraries && running!==1 && blue!==1 ? libraryGuide : blue ? blueGuide : guide
    // The top of the open tile, where the unit takes the touches: a line like those of the radio's own tiles, with nothing to press
    Rectangle {
        objectName: "header"
        visible: !!activePane && banner>0
        x: placeX; y: placeY-banner; width: placeWidth; height: banner
        color: "#07131d"; clip: true
        Rectangle {
            width: parent.width; height: Math.min(96,parent.height); color: "#1a242c"
            Rectangle { id: corner; width: 168; height: parent.height; color: "#24313b" }
            Image { objectName: "logo"; anchors.centerIn: corner; source: "logo.png" }
            Text { objectName: "headerText"; x: 190; anchors.verticalCenter: parent.verticalCenter; font.pixelSize: 36; color: "white"; text: "SensusCarPlay" }
        }
    }
    Rectangle {
        id: pane
        visible: activePane || !nativeHost
        x: placeX; y: placeY
        width: placeWidth || root.width; height: placeHeight || root.height
        color: "#07131d"; clip: true
        Text {
            id: title
            visible: big
            x: 28; y: 24; font.pixelSize: 32; color: "white"; text: settings ? "Settings" : "SensusCarPlay"
        }
        // Settings, while no phone is connected, and the way back
        Item {
            objectName: "gear"
            visible: big && (!now || !!mainError || page>0)
            width: 84; height: 84; anchors.right: parent.right; anchors.rightMargin: 8; y: 2
            Repeater {
                model: settings ? 0 : 4
                Rectangle { anchors.centerIn: parent; width: 40; height: 9; radius: 2; color: "#c9dbe5"; rotation: index*45 }
            }
            Rectangle { visible: !settings; anchors.centerIn: parent; width: 29; height: 29; radius: 15; color: "#c9dbe5" }
            Rectangle { visible: !settings; anchors.centerIn: parent; width: 13; height: 13; radius: 7; color: "#07131d" }
            Repeater {
                model: settings ? 2 : 0
                Rectangle { anchors.centerIn: parent; width: 38; height: 5; radius: 2; color: "#c9dbe5"; rotation: index ? 45 : -45 }
            }
            MouseArea { anchors.fill: parent; onClicked: page=page ? 0 : 1 }
        }
        // ---- the tile: how it stands, and below it the way to the whole screen. The picture is only there.
        Column {
            visible: !big
            anchors.centerIn: parent; width: parent.width-56; spacing: 22
            Text {
                visible: !banner && pane.height>300
                width: parent.width; horizontalAlignment: Text.AlignHCenter; font.pixelSize: 32; color: "white"; text: "SensusCarPlay"
            }
            Text {
                objectName: "tileWords"
                width: parent.width; horizontalAlignment: Text.AlignHCenter; wrapMode: Text.WordWrap; maximumLineCount: 3; elide: Text.ElideRight
                font.pixelSize: 26; color: running===3 || running===4 ? "#ffca81" : "#77e4d3"
                text: running || blue || libraries===1 ? words : "Not connected."
            }
            Rectangle {
                objectName: "wide"
                anchors.horizontalCenter: parent.horizontalCenter
                width: 320; height: 88; radius: 44; color: larger.pressed ? "#36b8a3" : "#44dec4"
                Text { objectName: "wideText"; anchors.centerIn: parent; font.pixelSize: 34; color: "#07131d"; text: "Full screen" }
            }
        }
        // ---- the first screen
        Item {
            visible: big && page===0
            anchors.fill: parent
            Rectangle {
                objectName: "connect"
                anchors.horizontalCenter: parent.horizontalCenter; y: Math.floor(parent.height/2)-190
                width: 264; height: 264; radius: 132
                color: !start.enabled ? "#2b4352" : running===1 ? "#12303f" : start.pressed ? "#36b8a3" : "#44dec4"
                border.width: running===1 ? 4 : 0; border.color: "#44dec4"
                Text {
                    anchors.centerIn: parent; font.pixelSize: 40; color: !start.enabled ? "#9db6c4" : running===1 ? "white" : "#07131d"
                    text: running===1 ? "Stop" : running ? "Reconnect" : "Connect"
                }
                MouseArea {
                    id: start
                    anchors.fill: parent; enabled: libraries!==1 && blue!==1 && (running!==1 || step>1)
                    onClicked: { libraries=0; root.probe(running===1 ? 3 : 1) }
                }
            }
            Text {
                objectName: "words"
                anchors.horizontalCenter: parent.horizontalCenter; y: Math.floor(parent.height/2)+112; width: parent.width-120
                horizontalAlignment: Text.AlignHCenter; wrapMode: Text.WordWrap; font.pixelSize: 27
                color: running===3 || running===4 ? "#ffca81" : "#77e4d3"; text: words
            }
            Text {
                anchors.horizontalCenter: parent.horizontalCenter; anchors.bottom: parent.bottom; anchors.bottomMargin: 28
                font.pixelSize: 20; color: "#7f98a6"; text: root.version+(autoStart ? "   •   starts with the car" : "")
            }
        }
        // ---- the two tabs
        Row {
            visible: settings
            x: 28; y: 84; spacing: 12
            Repeater {
                model: 2
                Rectangle {
                    objectName: "tab"+index
                    width: (pane.width-68)/2; height: 58; radius: 12; color: page===index+1 ? "#1f4a5c" : "#0f2431"
                    Text { anchors.centerIn: parent; font.pixelSize: 25; color: page===index+1 ? "white" : "#9db6c4"; text: index ? "Test" : "Settings" }
                    MouseArea { anchors.fill: parent; onClicked: page=index+1 }
                }
            }
        }
        Item {
            visible: big && page===1
            x: 28; y: 166; width: parent.width-56; height: parent.height-166
            Rectangle {
                width: parent.width; height: explain.y+explain.height+24; radius: 14; color: "#0f2431"
                Text { id: what; x: 24; y: 28; font.pixelSize: 28; color: "white"; text: "Start with the car" }
                Rectangle {
                    objectName: "switch"
                    anchors.right: parent.right; anchors.rightMargin: 24; y: 20; width: 96; height: 52; radius: 26
                    color: autoStart ? "#44dec4" : "#2b4352"
                    Rectangle { x: autoStart ? 48 : 4; y: 4; width: 44; height: 44; radius: 22; color: "white" }
                    // Larger than what is seen: it is used in a car
                    MouseArea { anchors.fill: parent; anchors.margins: -18; enabled: libraries!==1; onClicked: root.probe(autoStart ? 8 : 7) }
                }
                Text {
                    id: explain
                    objectName: "explain"
                    x: 24; y: 88; width: parent.width-48; wrapMode: Text.WordWrap; font.pixelSize: 23; color: autoFailed ? "#ffca81" : "#9db6c4"
                    text: autoFailed===2 ? "It went off by itself: the app did not open the last two times it was started with the car. You can turn it on again." :
                          autoFailed ? "The setting could not be changed. Close the app, open it and try again." :
                          autoStart ? "On (experimental). SensusCarPlay gets ready about a minute after the car is started. After the next start, open the app once: only then does it stay on. If the app does not open, restart the car once more, or plug in a USB stick with a file named SensusCarPlay-off." :
                                      "Off. Experimental: turn it on to have CarPlay open by itself when you plug in the iPhone."
                }
            }
            Text {
                anchors.bottom: parent.bottom; anchors.bottomMargin: 28; width: parent.width; wrapMode: Text.WordWrap; font.pixelSize: 19; color: "#7f98a6"
                text: "SensusCarPlay "+root.version+"\nBased on LIVI by Lasse Heitgres (https://github.com/f-io/LIVI). GPL-3.0, no warranty."
            }
        }
        // ---- the test: how far it has come, and the reports
        Item {
            visible: big && page===2
            anchors.fill: parent
            Text {
                id: help
                x: 28; y: 158; width: parent.width-56; height: 90
                wrapMode: Text.WordWrap; font.pixelSize: 23; color: running===3 || running===4 ? "#ffca81" : "#77e4d3"; text: words
            }
            Text {
                anchors.right: parent.right; anchors.rightMargin: 28; anchors.bottom: rowsList.top; anchors.bottomMargin: 2
                font.pixelSize: 19; color: "#9db6c4"; text: running===1 ? Math.floor(ms/1000)+" s" : ""
            }
            Column {
                id: rowsList
                x: 28; y: 262; width: parent.width-56
                Repeater {
                    model: 9
                    Item {
                        width: parent.width; height: 44
                        Rectangle { width: parent.width; height: 1; color: "#1d3444" }
                        Text { anchors.verticalCenter: parent.verticalCenter; font.pixelSize: 24; color: "white"; text: rows[index][0] }
                        Text {
                            objectName: "row"+index
                            anchors.verticalCenter: parent.verticalCenter; anchors.right: parent.right; font.pixelSize: 24
                            color: ["#9db6c4","#44dec4","#ffca81"][rows[index][2]]; text: rows[index][1]
                        }
                    }
                }
            }
            Rectangle {
                objectName: "button4"
                anchors.bottom: parent.bottom; anchors.bottomMargin: 104; x: 28; width: (parent.width-68)/2; height: 56; radius: 12
                color: copying.enabled ? "#c9b8ff" : "#2b4352"
                Text {
                    anchors.centerIn: parent; font.pixelSize: 19; color: copying.enabled ? "#07131d" : "#9db6c4"
                    text: libraries===1 ? "Copying…" : "Get screen programs (USB)"
                }
                MouseArea { id: copying; anchors.fill: parent; enabled: running!==1 && blue!==1 && libraries!==1; onClicked: root.probe(6) }
            }
            Rectangle {
                objectName: "button5"
                anchors.bottom: parent.bottom; anchors.bottomMargin: 104; x: 40+width; width: (parent.width-68)/2; height: 56; radius: 12
                color: oldMusic ? "#ffe494" : "#8fc7ff"
                Text { anchors.centerIn: parent; font.pixelSize: 19; color: "#07131d"; text: oldMusic ? "Music output: old way" : "Music output: media" }
                MouseArea { anchors.fill: parent; enabled: libraries!==1; onClicked: root.probe(oldMusic ? 9 : 10) }
            }
            Row {
                anchors.bottom: parent.bottom; anchors.bottomMargin: 24; x: 28; spacing: 12
                Repeater {
                    model: 4
                    Rectangle {
                        objectName: "button"+index
                        width: (pane.width-92)/4; height: 68; radius: 12
                        color: !tap.enabled ? "#2b4352" : index===3 ? "#8fc7ff" : index===2 ? (sure ? "#ff9b8a" : "#9db6c4") : index ? "#ffe494" : "#44dec4"
                        Text {
                            anchors.centerIn: parent; font.pixelSize: 21; color: tap.enabled ? "#07131d" : "#9db6c4"
                            text: index===3 ? (blue===1 ? "Stop test" : "Wireless test") : index===2 ? (sure ? "Really delete?" : ["Clear data","Data deleted","Not all deleted"][wiped]) : index ? ["Save to USB","Saved to USB","No USB stick","Save failed"][exported] : running===1 ? "Stop" : running ? "Reconnect" : "Connect"
                        }
                        MouseArea { id: tap; anchors.fill: parent; 
                            enabled: libraries!==1 && (index===3 ? running!==1 || blue===1 : blue!==1 && (index===2 ? running!==1 : index ? over || blue>1 : running!==1 || step>1))
                            onClicked: {
                                if(index!==1) libraries=0;
                                if(index===3) root.probe(5);
                                else if(index!==2) root.probe(index ? 2 : running===1 ? 3 : 1);
                                else if(sure) { sure=0; root.probe(4) }
                                else sure=1;
                            }
                        }
                    }
                }
            }
        }
        // The host draws the phone's picture over this.
        Rectangle {
            objectName: "carplay"
            anchors.fill: parent; visible: !!playing && big; z: 1; color: "black"
            Text { anchors.centerIn: parent; font.pixelSize: 26; color: "#9db6c4"; text: "Waiting for the picture" }
            MouseArea {
                id: finger
                anchors.fill: parent; enabled: !!full; preventStealing: true
                // One number: x, y, 1 the finger is down, 2 it moves
                function tell(m,bits) {
                    var x=Math.max(0,Math.min(747,Math.floor(m.x*748/width))), y=Math.max(0,Math.min(855,Math.floor(m.y*856/height)));
                    root.probe(0x1000000+x+y*1024+bits*0x100000);
                }
                property int lastX: 0
                property int lastY: 0
                onPressed: { lastX=mouse.x; lastY=mouse.y; tell(mouse,1) }
                onPositionChanged: { lastX=mouse.x; lastY=mouse.y; tell(mouse,3) }
                onReleased: tell(mouse,0)
                onCanceled: tell({x:lastX,y:lastY},0)
            }
        }
        // A touch anywhere in the tile opens the whole screen, nothing else.
        MouseArea { id: larger; anchors.fill: parent; z: 3; enabled: !full && !!nativeHost; onClicked: root.wantsFullScreen() }
    }
}
