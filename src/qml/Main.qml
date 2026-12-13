import QtQuick
import QtQml.Models
import Omarchy.Theme as Theme
import Omarchy.Ui as O
import WhereInTheWorld

Window {
    id: win
    width: 1280
    height: 800
    minimumWidth: 720
    minimumHeight: 480
    visible: true
    title: qsTr("Where in the World")
    color: Theme.Color.background

    // explore | quiz | results | history | settings
    property string page: "explore"
    property string exploreRegion: "world"
    property string selectedId: ""
    property string quizView: "map"
    property var quiz: app.quiz
    property string confirming: ""      // quit-quiz | quit-app | remove-player
    property var removing: ({})

    readonly property bool typing: activeFocusItem !== null && activeFocusItem.hasOwnProperty("cursorPosition")
    readonly property bool needsPlayer: players.list.length === 0
    readonly property bool modal: setup.visible || help.visible || confirm.visible || namePrompt.visible
    readonly property bool onMap: page === "explore" || page === "quiz"
    readonly property bool quizRunning: quiz !== null && !quiz.finished

    function startQuiz(config) {
        app.startQuiz(config)
        quizView = config.view || settings.view
        selectedId = ""
        setup.visible = false
        page = "quiz"
    }
    // A closed sheet keeps the keyboard unless it is taken back, which would
    // leave the shortcuts dead and let Enter act on a sheet no one can see.
    function takeFocusBack() {
        content.forceActiveFocus()
    }
    function openSetup(region) {
        if (page === "quiz")
            return
        // A new quiz starts on the region last picked in Explore, unless a
        // country card asked for its own.
        setup.open(region || exploreRegion)
    }
    function toggleView() {
        if (page === "quiz")
            quizView = quizView === "map" ? "globe" : "map"
        else
            settings.view = settings.view === "map" ? "globe" : "map"
    }
    function leaveQuiz() {
        app.quitQuiz()
        page = "explore"
    }
    function goBack() {
        // Escape first gives the keyboard back from a text field. The search
        // box also clears; the name fields keep what was typed.
        if (typing && activeFocusItem === topBar.search.input) topBar.search.done()
        else if (typing && !namePrompt.visible) content.forceActiveFocus()
        else if (help.visible) help.visible = false
        else if (confirm.visible) confirming = ""
        else if (namePrompt.visible && !needsPlayer) namePrompt.visible = false
        else if (setup.visible) setup.visible = false
        else if (topBar.picker.open) topBar.picker.open = false
        else if (page === "quiz" && quizRunning) confirming = "quit-quiz"
        else if (page === "quiz" || page === "results") leaveQuiz()
        else if (page === "history" || page === "settings") page = "explore"
        else if (selectedId !== "") selectedId = ""
    }
    function pickPlace(id) {
        // Search can find a place outside the current region; widen to it.
        if (app.place(id).water) {
            exploreRegion = "water"
        } else if (!app.inRegion(id, exploreRegion)) {
            exploreRegion = "world"
        }
        page = "explore"
        selectedId = id
        map.focusPlace(id)
    }

    Binding {
        target: win.quiz
        property: "active"
        value: Qt.application.state === Qt.ApplicationActive
        when: win.quiz !== null
    }

    Connections {
        target: app
        function onQuizFinished() { finishDelay.restart() }
    }
    Connections {
        target: win.quiz
        ignoreUnknownSignals: true
        function onAnswered(correct, placeId) {
            if (!correct && placeId !== "")
                map.flashWrong(placeId)
        }
    }
    // Let the last answer show green before the results.
    Timer { id: finishDelay; interval: 700; onTriggered: if (win.page === "quiz") win.page = "results" }

    Component.onCompleted: {
        if (app.startup.region && !needsPlayer)
            startQuiz({ region: app.startup.region, prompt: app.startup.prompt || "country", hard: !!app.startup.hard,
                        sticky: settings.sticky, view: app.startup.view || settings.view })
    }

    // Shortcuts. Letters stand down while a text field has the keyboard.
    Shortcut { sequence: "?"; context: Qt.ApplicationShortcut; enabled: !win.typing; onActivated: help.visible = !help.visible }
    Shortcut { sequence: "Escape"; context: Qt.ApplicationShortcut; onActivated: win.goBack() }
    Shortcut {
        sequence: "Q"; context: Qt.ApplicationShortcut; enabled: !win.typing && !win.modal
        onActivated: win.quizRunning ? win.confirming = "quit-app" : Qt.quit()
    }
    Shortcut { sequence: "M"; context: Qt.ApplicationShortcut; enabled: !win.typing && sound.available; onActivated: settings.toggleSound() }
    Shortcut { sequence: "G"; context: Qt.ApplicationShortcut; enabled: !win.typing && !win.modal && win.onMap; onActivated: win.toggleView() }
    Shortcut { sequence: "L"; context: Qt.ApplicationShortcut; enabled: !win.typing && !win.modal; onActivated: settings.labels = !settings.labels }
    Shortcut {
        sequence: "/"; context: Qt.ApplicationShortcut; enabled: !win.typing && !win.modal && win.page !== "quiz"
        onActivated: topBar.search.focusField()
    }
    Shortcut {
        sequence: "Space"; context: Qt.ApplicationShortcut; enabled: !win.typing && !confirm.visible && !namePrompt.visible
        onActivated: {
            if (help.visible) help.visible = false
            else if (setup.visible) setup.begin()
            else if (win.page === "results") app.result.missed && app.result.missed.length ? win.practise() : win.again()
            else if (win.page !== "quiz") win.openSetup("")
        }
    }
    Shortcut { sequence: "R"; context: Qt.ApplicationShortcut; enabled: !win.typing && !win.modal && win.page === "results"; onActivated: win.again() }
    Shortcut { sequence: "H"; context: Qt.ApplicationShortcut; enabled: !win.typing && !win.modal && win.page === "quiz" && win.quiz !== null; onActivated: win.quiz.showHint() }
    // 1 to 8 pick a region; in "name the currency" 1 to 4 pick an answer.
    Instantiator {
        model: 8
        delegate: Shortcut {
            required property int index
            sequence: String(index + 1)
            context: Qt.ApplicationShortcut
            enabled: !win.typing && !win.modal
                     && (win.page === "explore" || (win.page === "quiz" && win.quiz !== null && win.quiz.prompt === "currency-pick" && index < 4))
            onActivated: {
                if (win.page === "quiz") {
                    win.quiz.choose(index)
                } else {
                    win.exploreRegion = app.regions()[index].key
                    win.selectedId = ""
                }
            }
        }
    }
    Shortcut { sequences: ["+", "="]; context: Qt.ApplicationShortcut; enabled: !win.typing && !win.modal && win.onMap; onActivated: map.zoomBy(1.6) }
    Shortcut { sequence: "-"; context: Qt.ApplicationShortcut; enabled: !win.typing && !win.modal && win.onMap; onActivated: map.zoomBy(1 / 1.6) }
    Shortcut { sequence: "0"; context: Qt.ApplicationShortcut; enabled: !win.typing && !win.modal && win.onMap; onActivated: map.resetView() }
    Shortcut { sequence: "Left"; context: Qt.ApplicationShortcut; enabled: !win.typing && !win.modal && win.onMap; onActivated: map.nudge(60, 0) }
    Shortcut { sequence: "Right"; context: Qt.ApplicationShortcut; enabled: !win.typing && !win.modal && win.onMap; onActivated: map.nudge(-60, 0) }
    Shortcut { sequence: "Up"; context: Qt.ApplicationShortcut; enabled: !win.typing && !win.modal && win.onMap; onActivated: map.nudge(0, 60) }
    Shortcut { sequence: "Down"; context: Qt.ApplicationShortcut; enabled: !win.typing && !win.modal && win.onMap; onActivated: map.nudge(0, -60) }

    function practise() { app.practiseMissed(); quizView = app.quiz ? app.quiz.view : quizView; page = "quiz" }
    function again() { app.playAgain(); page = "quiz" }

    Item {
        id: content
        anchors.fill: parent
        LayoutMirroring.enabled: Qt.application.layoutDirection === Qt.RightToLeft
        LayoutMirroring.childrenInherit: true

        StyledMap {
            id: map
            anchors.fill: parent
            anchors.topMargin: win.page === "quiz" ? 0 : topBar.height
            anchors.bottomMargin: hintBar.height
            visible: win.onMap

            view: win.page === "quiz" ? win.quizView : settings.view
            region: win.page === "quiz" && win.quiz ? win.quiz.region : win.exploreRegion
            quizMode: win.page === "quiz"
            labels: settings.labels
            scopeIds: win.page === "quiz" && win.quiz ? win.quiz.scopeIds : []
            foundIds: win.page === "quiz" && win.quiz ? win.quiz.foundIds : []
            revealId: win.page === "quiz" && win.quiz ? win.quiz.revealId : ""
            selectedId: win.page === "quiz" ? (win.quiz ? win.quiz.targetId : "") : win.selectedId
            namesRevision: app.namesRevision

            topInset: win.page === "explore" ? regionBar.height + Theme.Style.space(24) : Theme.Style.space(16)
            leftInset: win.page === "quiz" ? quizPanel.width + Theme.Style.space(32) : 0
            focusRightInset: card.visible && !win.narrowCard ? card.width + Theme.Style.space(32) : 0


            onPlaceClicked: id => {
                if (win.page === "quiz") {
                    if (win.quiz)
                        win.quiz.submit(id)
                } else {
                    win.selectedId = id
                }
            }
        }

        // A thin progress line across the top during a quiz.
        O.ProgressBar {
            visible: win.page === "quiz" && win.quiz !== null
            anchors.top: parent.top
            width: parent.width
            value: win.quiz && win.quiz.total ? (win.quiz.index + (win.quiz.feedback === "right" ? 1 : 0)) / win.quiz.total : 0
        }

        RegionBar {
            id: regionBar
            visible: win.page === "explore"
            anchors.top: topBar.bottom
            anchors.topMargin: Theme.Style.space(16)
            anchors.left: parent.left
            anchors.leftMargin: Theme.Style.space(20)
            width: Math.min(contentWidth, parent.width - Theme.Style.space(40) - (card.visible && !win.narrowCard ? card.width + Theme.Style.space(20) : 0))
            region: win.exploreRegion
            onPicked: key => { win.exploreRegion = key; win.selectedId = "" }
        }

        CountryCard {
            id: card
            visible: win.page === "explore" && win.selectedId !== ""
            placeId: win.selectedId
            view: settings.view
            width: win.narrowCard ? parent.width - Theme.Style.space(40) : Theme.Style.space(330)
            anchors.right: parent.right
            anchors.rightMargin: Theme.Style.space(20)
            y: win.narrowCard ? parent.height - hintBar.height - height - Theme.Style.space(16) : topBar.height + Theme.Style.space(16)
            height: Math.min(implicitHeight, parent.height - topBar.height - hintBar.height - Theme.Style.space(32))
            onClosed: win.selectedId = ""
            onQuizRegion: region => win.openSetup(region)
            onToggleView: {
                win.toggleView()
                map.focusPlace(win.selectedId)
            }
        }

        QuizPanel {
            id: quizPanel
            quiz: win.quiz
            visible: win.page === "quiz" && win.quiz !== null
            x: Theme.Style.space(24)
            y: Theme.Style.space(28)
            width: Theme.Style.space(320)
            // Stops short of the zoom buttons, which stay in the bottom-left corner.
            height: Math.min(implicitHeight, parent.height - hintBar.height - zoomControls.height - Theme.Style.space(72))
            onQuit: win.goBack()
        }

        ZoomControls {
            id: zoomControls
            visible: win.onMap && !(win.narrowCard && card.visible)
            map: map
            anchors.left: parent.left
            anchors.leftMargin: Theme.Style.space(20)
            anchors.bottom: hintBar.top
            anchors.bottomMargin: Theme.Style.space(20)
        }

        ResultsScreen {
            visible: win.page === "results"
            anchors.fill: parent
            anchors.topMargin: topBar.height
            anchors.bottomMargin: hintBar.height
            onPractise: win.practise()
            onAgain: win.again()
            onBack: win.leaveQuiz()
        }
        HistoryScreen {
            visible: win.page === "history"
            anchors.fill: parent
            anchors.topMargin: topBar.height
            anchors.bottomMargin: hintBar.height
        }
        SettingsScreen {
            visible: win.page === "settings"
            anchors.fill: parent
            anchors.topMargin: topBar.height
            anchors.bottomMargin: hintBar.height
            onAddPlayer: { namePrompt.firstRun = false; namePrompt.open() }
            onRemovePlayer: (id, name, runs) => { win.removing = { id: id, name: name, runs: runs }; win.confirming = "remove-player" }
        }

        HintBar {
            id: hintBar
            anchors.bottom: parent.bottom
            width: parent.width
            hints: {
                if (win.page === "quiz") {
                    const list = []
                    if (win.quiz && win.quiz.prompt === "currency-pick") list.push({ key: "1 – 4", label: qsTr("Answer") })
                    else list.push({ key: qsTr("Click"), label: qsTr("Answer") })
                    if (win.quiz && !win.quiz.hard) list.push({ key: "H", label: qsTr("Hint") })
                    list.push({ key: "G", label: win.quizView === "map" ? qsTr("Globe") : qsTr("Map") })
                    list.push({ key: "0", label: qsTr("Reset view") })
                    list.push({ key: "M", label: qsTr("Sound") })
                    list.push({ key: "Esc", label: qsTr("Quit") })
                    return list
                }
                if (win.page === "results")
                    return [{ key: "Space", label: qsTr("Next") }, { key: "R", label: qsTr("Play again") }, { key: "Esc", label: qsTr("Back") }, { key: "?", label: qsTr("All shortcuts") }]
                if (win.page === "explore")
                    return [{ key: "Space", label: qsTr("Start a quiz") }, { key: "G", label: settings.view === "map" ? qsTr("Globe") : qsTr("Map") },
                            { key: "L", label: qsTr("Names") }, { key: "1 – 8", label: qsTr("Region") },
                            { key: "M", label: qsTr("Sound") }, { key: "?", label: qsTr("All shortcuts") }]
                return [{ key: "Esc", label: qsTr("Back") }, { key: "?", label: qsTr("All shortcuts") }]
            }
            trailing: win.width < 1000 ? "" : win.page === "quiz" ? players.currentName
                    : win.onMap ? (settings.view === "globe" ? qsTr("Drag to spin, scroll to zoom") : qsTr("Scroll to zoom, drag to pan")) : ""
        }

        TopBar {
            id: topBar
            z: 10
            visible: win.page !== "quiz"
            width: parent.width
            page: win.page
            view: settings.view
            onNavigate: key => {
                if (key === "quiz") {
                    if (win.page === "results") return
                    win.page = "explore"
                    win.openSetup("")
                } else {
                    win.page = key
                }
            }
            onToggleView: win.toggleView()
            onSearchPicked: id => win.pickPlace(id)
            onAddPlayer: { namePrompt.firstRun = false; namePrompt.open() }
        }

        QuizSetupSheet {
            id: setup
            onVisibleChanged: if (!visible) win.takeFocusBack()
            anchors.fill: parent
            z: 20
            onStart: config => win.startQuiz(config)
            onCancel: visible = false
            onAddPlayer: { namePrompt.firstRun = false; namePrompt.open() }
        }

        ShortcutOverlay {
            id: help
            onVisibleChanged: if (!visible) win.takeFocusBack()
            anchors.fill: parent
            visible: false
            z: 30
            onClosed: visible = false
        }

        O.ConfirmDialog {
            id: confirm
            // Return, Tab and the arrows go to the dialog's handleKey.
            onVisibleChanged: if (visible) forceActiveFocus(); else win.takeFocusBack()
            Keys.onPressed: event => event.accepted = handleKey(event)
            anchors.fill: parent
            z: 40
            opened: win.confirming !== ""
            message: (win.confirming === "quit-quiz" ? qsTr("Quit this quiz?")
                    : win.confirming === "quit-app" ? qsTr("Quit Where in the World?")
                    : qsTr("Remove %1?").arg(win.removing.name || ""))
                     + "\n\n"
                     + (win.confirming === "remove-player"
                        ? qsTr("This deletes %1 and their %n saved runs. It can't be undone.", "", win.removing.runs || 0).arg(win.removing.name || "")
                        : qsTr("This run isn't finished, so it won't be saved."))
            confirmText: win.confirming === "remove-player" ? qsTr("Remove") : qsTr("Quit")
            onCanceled: win.confirming = ""
            onConfirmed: {
                const kind = win.confirming
                win.confirming = ""
                if (kind === "quit-quiz") win.leaveQuiz()
                else if (kind === "quit-app") Qt.quit()
                else if (kind === "remove-player") players.remove(win.removing.id)
            }
        }

        NamePrompt {
            id: namePrompt
            onVisibleChanged: if (!visible) win.takeFocusBack()
            anchors.fill: parent
            z: 50
            firstRun: win.needsPlayer
            visible: win.needsPlayer
            onDone: visible = win.needsPlayer
        }

        // A problem loading the map data or the score database is said in
        // the window, not worked around.
        O.Banner {
            visible: app.problem !== ""
            z: 60
            tone: "error"
            text: app.problem
            anchors.bottom: hintBar.top
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottomMargin: Theme.Style.space(16)
            width: Math.min(parent.width - Theme.Style.space(40), 720)
        }
    }

    readonly property bool narrowCard: width < 900
}
