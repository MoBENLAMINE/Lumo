import QtQuick
import QtQuick.Layouts

// Settings → Updates and diagnostic.
ColumnLayout {
    id: page
    signal welcomeRequested()
    // Lumo has prepared a change to Claude Code's settings: show it.
    signal reviewRequested()
    spacing: 26

    SetGroup {
        title: qsTr("Updates")
        SetRow {
            title: updates.version ? qsTr("Lumo %1 is out").arg(updates.version) : qsTr("Lumo %1").arg(Qt.application.version)
            description: updates.status
            PillButton { visible: updates.progress < 0 && !updates.version; text: qsTr("Check now"); onClicked: updates.check() }
            PillButton { visible: updates.version.length > 0; text: qsTr("What's new"); onClicked: Qt.openUrlExternally(updates.page) }
            PillButton { visible: updates.version.length > 0 && updates.progress < 0; text: qsTr("Update"); primary: true; tint: Ui.accent; onClicked: updates.install() }
            Text { visible: updates.progress >= 0; text: Math.round(updates.progress * 100) + "%"; color: Ui.text; font.pixelSize: Ui.body }
        }
        SetRow { title: qsTr("Look for updates"); description: qsTr("Once a day, on GitHub. Nothing installs without your click."); Toggle { on: options.checkUpdates; onToggled: (v) => options.checkUpdates = v } }
    }

    SetGroup {
        title: qsTr("Diagnostic")
        footer: qsTr("The report has versions and what is on or off. No text of yours, no keys.")
        Component.onCompleted: health.run()
        onVisibleChanged: if (visible) health.run()
        Repeater {
            model: health.checks
            SetRow {
                required property var modelData
                title: modelData.title
                description: modelData.detail
                PillButton { visible: !!modelData.fix; text: modelData.fix; onClicked: {
                    const review = modelData.id === "hooks"
                    health.fix(modelData.id)
                    if (review && installer.preview.length > 0) page.reviewRequested()
                } }
                Icon { path: modelData.ok ? Ui.icons.check : Ui.icons.warning; tint: modelData.ok ? Ui.good : Ui.warn; size: 18 }
            }
        }
        SetRow {
            title: qsTr("Something wrong?")
            PillButton { text: qsTr("Check again"); onClicked: health.run() }
            PillButton { text: qsTr("Copy the report"); onClicked: shell.copyText(health.text()) }
        }
    }

    SetGroup {
        SetRow { title: qsTr("First steps"); description: qsTr("The short tour from the first start."); PillButton { text: qsTr("Show it again"); onClicked: page.welcomeRequested() } }
    }
}
