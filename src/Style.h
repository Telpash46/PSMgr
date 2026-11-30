#pragma once

#include <QMap>
#include <QString>

// Material 3 (Material You) color roles, typography and shape tokens.
// Light and dark palettes follow the M3 baseline scheme; every widget uses
// semantic roles instead of hard-coded colors so both themes stay consistent.
inline QString appStyleSheet(const QString &theme = QStringLiteral("light"))
{
    QMap<QString, QString> c;
    if (theme == QStringLiteral("dark")) {
        c[QStringLiteral("{{bg}}")] = QStringLiteral("#141218");
        c[QStringLiteral("{{surface}}")] = QStringLiteral("#141218");
        c[QStringLiteral("{{surfaceAlt}}")] = QStringLiteral("#2a282e");
        c[QStringLiteral("{{surfaceTop}}")] = QStringLiteral("#1e1b20");
        c[QStringLiteral("{{surfaceVariant}}")] = QStringLiteral("#49454f");
        c[QStringLiteral("{{text}}")] = QStringLiteral("#e6e0e9");
        c[QStringLiteral("{{muted}}")] = QStringLiteral("#cac4d0");
        c[QStringLiteral("{{outline}}")] = QStringLiteral("#938f99");
        c[QStringLiteral("{{outlineVariant}}")] = QStringLiteral("#49454f");
        c[QStringLiteral("{{primary}}")] = QStringLiteral("#d0bcff");
        c[QStringLiteral("{{primaryHover}}")] = QStringLiteral("#e1d2ff");
        c[QStringLiteral("{{primaryPressed}}")] = QStringLiteral("#bfa5f7");
        c[QStringLiteral("{{primaryContainer}}")] = QStringLiteral("#4f378b");
        c[QStringLiteral("{{onPrimary}}")] = QStringLiteral("#381e72");
        c[QStringLiteral("{{onPrimaryContainer}}")] = QStringLiteral("#eaddff");
        c[QStringLiteral("{{secondary}}")] = QStringLiteral("#ccc2dc");
        c[QStringLiteral("{{secondaryContainer}}")] = QStringLiteral("#4a4458");
        c[QStringLiteral("{{onSecondaryContainer}}")] = QStringLiteral("#e8def8");
        c[QStringLiteral("{{tertiary}}")] = QStringLiteral("#efb8c8");
        c[QStringLiteral("{{tertiaryContainer}}")] = QStringLiteral("#633b48");
        c[QStringLiteral("{{onTertiaryContainer}}")] = QStringLiteral("#ffd8e4");
        c[QStringLiteral("{{error}}")] = QStringLiteral("#f2b8b5");
        c[QStringLiteral("{{errorContainer}}")] = QStringLiteral("#8c1d18");
        c[QStringLiteral("{{onError}}")] = QStringLiteral("#601410");
        c[QStringLiteral("{{onErrorContainer}}")] = QStringLiteral("#f9dedc");
        c[QStringLiteral("{{success}}")] = QStringLiteral("#6dd58c");
        c[QStringLiteral("{{successContainer}}")] = QStringLiteral("#12351f");
        c[QStringLiteral("{{onSuccessContainer}}")] = QStringLiteral("#b7e1c1");
        c[QStringLiteral("{{info}}")] = QStringLiteral("#8ab4f8");
        c[QStringLiteral("{{infoContainer}}")] = QStringLiteral("#1a2e42");
        c[QStringLiteral("{{onInfoContainer}}")] = QStringLiteral("#cfe2ff");
        c[QStringLiteral("{{yellow}}")] = QStringLiteral("#e8c465");
        c[QStringLiteral("{{red}}")] = QStringLiteral("#f2b8b5");
        c[QStringLiteral("{{disabled}}")] = QStringLiteral("#49454f");
        c[QStringLiteral("{{inverseSurface}}")] = QStringLiteral("#e6e0e9");
        c[QStringLiteral("{{inverseOnSurface}}")] = QStringLiteral("#322f35");
        c[QStringLiteral("{{tooltipBg}}")] = QStringLiteral("#e6e0e9");
        c[QStringLiteral("{{tooltipText}}")] = QStringLiteral("#322f35");
        c[QStringLiteral("{{shadow}}")] = QStringLiteral("rgba(0, 0, 0, 90)");
        c[QStringLiteral("{{scrim}}")] = QStringLiteral("rgba(0, 0, 0, 120)");
    } else {
        c[QStringLiteral("{{bg}}")] = QStringLiteral("#fffbfe");
        c[QStringLiteral("{{surface}}")] = QStringLiteral("#fffbfe");
        c[QStringLiteral("{{surfaceAlt}}")] = QStringLiteral("#f3edf7");
        c[QStringLiteral("{{surfaceTop}}")] = QStringLiteral("#f7f2fa");
        c[QStringLiteral("{{surfaceVariant}}")] = QStringLiteral("#e7e0ec");
        c[QStringLiteral("{{text}}")] = QStringLiteral("#1d1b20");
        c[QStringLiteral("{{muted}}")] = QStringLiteral("#49454f");
        c[QStringLiteral("{{outline}}")] = QStringLiteral("#79747e");
        c[QStringLiteral("{{outlineVariant}}")] = QStringLiteral("#cac4d0");
        c[QStringLiteral("{{primary}}")] = QStringLiteral("#6750a4");
        c[QStringLiteral("{{primaryHover}}")] = QStringLiteral("#57418d");
        c[QStringLiteral("{{primaryPressed}}")] = QStringLiteral("#463374");
        c[QStringLiteral("{{primaryContainer}}")] = QStringLiteral("#eaddff");
        c[QStringLiteral("{{onPrimary}}")] = QStringLiteral("#ffffff");
        c[QStringLiteral("{{onPrimaryContainer}}")] = QStringLiteral("#21005d");
        c[QStringLiteral("{{secondary}}")] = QStringLiteral("#625b71");
        c[QStringLiteral("{{secondaryContainer}}")] = QStringLiteral("#e8def8");
        c[QStringLiteral("{{onSecondaryContainer}}")] = QStringLiteral("#1d192b");
        c[QStringLiteral("{{tertiary}}")] = QStringLiteral("#7d5260");
        c[QStringLiteral("{{tertiaryContainer}}")] = QStringLiteral("#ffd8e4");
        c[QStringLiteral("{{onTertiaryContainer}}")] = QStringLiteral("#31111d");
        c[QStringLiteral("{{error}}")] = QStringLiteral("#b3261e");
        c[QStringLiteral("{{errorContainer}}")] = QStringLiteral("#f9dedc");
        c[QStringLiteral("{{onError}}")] = QStringLiteral("#ffffff");
        c[QStringLiteral("{{onErrorContainer}}")] = QStringLiteral("#410e0b");
        c[QStringLiteral("{{success}}")] = QStringLiteral("#276e3b");
        c[QStringLiteral("{{successContainer}}")] = QStringLiteral("#e6f4ea");
        c[QStringLiteral("{{onSuccessContainer}}")] = QStringLiteral("#1b5e20");
        c[QStringLiteral("{{info}}")] = QStringLiteral("#1565c0");
        c[QStringLiteral("{{infoContainer}}")] = QStringLiteral("#e8f0fe");
        c[QStringLiteral("{{onInfoContainer}}")] = QStringLiteral("#0b3d71");
        c[QStringLiteral("{{yellow}}")] = QStringLiteral("#8a5a00");
        c[QStringLiteral("{{red}}")] = QStringLiteral("#b3261e");
        c[QStringLiteral("{{disabled}}")] = QStringLiteral("#cac4d0");
        c[QStringLiteral("{{inverseSurface}}")] = QStringLiteral("#322f35");
        c[QStringLiteral("{{inverseOnSurface}}")] = QStringLiteral("#f5eff7");
        c[QStringLiteral("{{tooltipBg}}")] = QStringLiteral("#322f35");
        c[QStringLiteral("{{tooltipText}}")] = QStringLiteral("#f5eff7");
        c[QStringLiteral("{{shadow}}")] = QStringLiteral("rgba(29, 27, 32, 32)");
        c[QStringLiteral("{{scrim}}")] = QStringLiteral("rgba(0, 0, 0, 60)");
    }

    QString style = QStringLiteral(R"qss(
/* ---------- M3 typography and surfaces ---------- */
QWidget {
    background: {{bg}};
    color: {{text}};
    font-family: Roboto, "Google Sans", "Segoe UI", sans-serif;
    font-size: 14px;
}

QLabel {
    background: transparent;
    color: {{text}};
    border: 0;
}

QLabel#display {
    font-size: 36px;
    font-weight: 400;
    color: {{text}};
}

QLabel#headline {
    font-size: 28px;
    font-weight: 400;
    color: {{text}};
}

QLabel#title {
    font-size: 22px;
    font-weight: 500;
    color: {{text}};
}

QLabel#sectionTitle {
    font-size: 18px;
    font-weight: 500;
    color: {{text}};
}

QLabel#eyebrow {
    font-size: 12px;
    font-weight: 600;
    color: {{primary}};
}

QLabel#subtitle, QLabel#hint, QLabel#message, QLabel#detailLabel,
QLabel#groupHeader, QLabel#statusText, QLabel#helper {
    background: transparent;
    color: {{muted}};
    font-size: 13px;
}

QLabel#error {
    background: transparent;
    color: {{error}};
    font-size: 13px;
}

/* Form status messages are colored alert banners rather than plain hints. */
QLabel#messageLabel {
    background: {{infoContainer}};
    color: {{onInfoContainer}};
    border: 1px solid {{info}};
    border-left: 4px solid {{info}};
    border-radius: 10px;
    padding: 10px 14px;
    font-size: 13px;
    font-weight: 500;
}
QLabel#messageLabel[state="success"] {
    background: {{successContainer}};
    color: {{onSuccessContainer}};
    border-color: {{success}};
    border-left-color: {{success}};
}
QLabel#messageLabel[state="error"] {
    background: {{errorContainer}};
    color: {{onErrorContainer}};
    border-color: {{error}};
    border-left-color: {{error}};
}

QLabel#mono {
    font-family: "Cascadia Mono", Consolas, "Courier New", monospace;
    font-size: 13px;
    color: {{muted}};
}

QLabel#wordText {
    font-size: 15px;
    font-weight: 500;
    color: {{onPrimaryContainer}};
}

QLabel#wordIndex {
    background: {{primary}};
    color: {{onPrimary}};
    border-radius: 12px;
    min-width: 24px;
    max-width: 24px;
    qproperty-alignment: AlignCenter;
    font-size: 11px;
    font-weight: 600;
}

QFrame#detailCard {
    background: {{surfaceVariant}};
    border: 0;
    border-radius: 20px;
}

QLabel#detailValue {
    background: transparent;
    color: {{text}};
    font-size: 16px;
}

QLabel#shortcut {
    background: transparent;
    color: {{primary}};
    font-family: "Cascadia Mono", Consolas, monospace;
    font-size: 12px;
    font-weight: 600;
}

QLabel#avatar {
    background: {{primaryContainer}};
    color: {{onPrimaryContainer}};
    border: 0;
    border-radius: 28px;
    min-width: 56px;
    max-width: 56px;
    min-height: 56px;
    max-height: 56px;
    font-size: 22px;
    font-weight: 500;
    qproperty-alignment: AlignCenter;
}

QLabel#appMark {
    background: {{primaryContainer}};
    color: {{onPrimaryContainer}};
    border: 0;
    border-radius: 20px;
    min-width: 40px;
    max-width: 40px;
    min-height: 40px;
    max-height: 40px;
    qproperty-alignment: AlignCenter;
}

QLabel#chip {
    background: {{surfaceVariant}};
    color: {{muted}};
    border: 0;
    border-radius: 16px;
    padding: 5px 12px;
    font-size: 12px;
    font-weight: 500;
}

QLabel#chipHighlight { background: {{secondaryContainer}}; color: {{onSecondaryContainer}}; }

QLabel#syncDot {
    background: {{disabled}};
    border: 0;
    border-radius: 6px;
    min-width: 12px;
    max-width: 12px;
    min-height: 12px;
    max-height: 12px;
}

QLabel#syncDot[state="ok"] { background: {{success}}; }
QLabel#syncDot[state="busy"] { background: {{yellow}}; }
QLabel#syncDot[state="error"] { background: {{error}}; }

/* ---------- App bar, navigation rail and panes ---------- */
QFrame#titleBar {
    background: {{surface}};
    border: 0;
}

QLabel#titleBarName {
    font-size: 18px;
    font-weight: 500;
    color: {{text}};
}

QFrame#appBar {
    background: {{surface}};
    border: 0;
    border-bottom: 1px solid {{outlineVariant}};
}

QFrame#toolRail {
    background: {{surfaceTop}};
    border: 0;
    border-right: 1px solid {{outlineVariant}};
}

QPushButton#verticalTextButton {
    background: transparent;
    border: 0;
    color: {{muted}};
}
QPushButton#verticalTextButton:hover { background: {{surfaceVariant}}; }
QPushButton#verticalTextButton:pressed { background: {{secondaryContainer}}; }

QFrame#vaultToolbar { background: {{surface}}; border: 0; }
QFrame#groupPane {
    background: {{surfaceTop}};
    border: 0;
    border-right: 1px solid {{outlineVariant}};
}
QFrame#entryList { background: {{surface}}; border: 0; }
QFrame#statusBar {
    background: {{surfaceTop}};
    border: 0;
    border-top: 1px solid {{outlineVariant}};
}

QFrame#card, QFrame#listCard, QFrame#dialogCard {
    background: {{surfaceTop}};
    border: 1px solid {{outlineVariant}};
    border-radius: 28px;
}

QFrame#listCard { border-radius: 20px; }
QFrame#dialogCard { background: {{surface}}; border: 0; }

QFrame#wordCell {
    background: {{primaryContainer}};
    border: 1px solid {{outlineVariant}};
    border-radius: 16px;
}

QFrame#divider { background: {{outlineVariant}}; border: 0; min-height: 1px; max-height: 1px; }

/* ---------- Menus (M3 menus) ---------- */
QMenuBar#mainMenuBar {
    background: {{surface}};
    border: 0;
    padding: 2px 8px;
}

QMenuBar#mainMenuBar::item {
    background: transparent;
    color: {{text}};
    padding: 8px 14px;
    border-radius: 18px;
}

QMenuBar#mainMenuBar::item:selected {
    background: {{secondaryContainer}};
    color: {{onSecondaryContainer}};
}

QMenu {
    background: {{surfaceTop}};
    color: {{text}};
    border: 1px solid {{outlineVariant}};
    border-radius: 12px;
    padding: 8px 4px;
}

QMenu::item {
    padding: 10px 28px 10px 16px;
    border-radius: 8px;
    font-size: 14px;
}

QMenu::item:selected {
    background: {{secondaryContainer}};
    color: {{onSecondaryContainer}};
}

QMenu::item:disabled { color: {{disabled}}; }
QMenu::separator { height: 1px; background: {{outlineVariant}}; margin: 6px 12px; }

/* ---------- Buttons ---------- */
QPushButton {
    background: transparent;
    color: {{primary}};
    border: 1px solid transparent;
    border-radius: 20px;
    padding: 9px 20px;
    min-height: 22px;
    font-weight: 500;
}

QPushButton:hover { background: {{primaryContainer}}; color: {{onPrimaryContainer}}; }
QPushButton:pressed { background: {{secondaryContainer}}; color: {{onSecondaryContainer}}; }
QPushButton:disabled { color: {{disabled}}; background: transparent; }

QPushButton#primary {
    background: {{primary}};
    color: {{onPrimary}};
    border: 1px solid {{primary}};
    font-weight: 600;
}

QPushButton#primary:hover { background: {{primaryHover}}; border-color: {{primaryHover}}; }
QPushButton#primary:pressed { background: {{primaryPressed}}; border-color: {{primaryPressed}}; }
QPushButton#primary:disabled { background: {{disabled}}; border-color: {{disabled}}; color: {{surface}}; }

QPushButton#tonal {
    background: {{secondaryContainer}};
    color: {{onSecondaryContainer}};
    border: 1px solid {{secondaryContainer}};
    font-weight: 600;
}

QPushButton#tonal:hover { background: {{primaryContainer}}; color: {{onPrimaryContainer}}; border-color: {{primaryContainer}}; }
QPushButton#tonal:pressed { background: {{outlineVariant}}; color: {{text}}; border-color: {{outlineVariant}}; }

QPushButton#outlined {
    background: transparent;
    color: {{primary}};
    border: 1px solid {{outline}};
}

QPushButton#outlined:hover { background: {{primaryContainer}}; border-color: {{primary}}; }
QPushButton#outlined:pressed { background: {{secondaryContainer}}; }

QPushButton#danger {
    background: {{errorContainer}};
    color: {{onErrorContainer}};
    border: 1px solid {{errorContainer}};
    font-weight: 600;
}

QPushButton#danger:hover { background: {{error}}; color: {{onError}}; border-color: {{error}}; }
QPushButton#danger:pressed { background: {{onErrorContainer}}; color: {{errorContainer}}; }

QPushButton#topAction {
    background: {{surfaceVariant}};
    color: {{text}};
    border: 0;
    border-radius: 20px;
    padding: 9px 18px;
    font-weight: 500;
}

QPushButton#topAction:hover { background: {{primaryContainer}}; color: {{onPrimaryContainer}}; }
QPushButton#topAction:pressed { background: {{secondaryContainer}}; color: {{onSecondaryContainer}}; }

QPushButton#toolAction, QPushButton#toolPrimary {
    background: transparent;
    color: {{muted}};
    border: 0;
    border-radius: 18px;
    padding: 6px 12px;
    font-size: 13px;
    font-weight: 500;
}

QPushButton#toolAction:hover { background: {{surfaceVariant}}; color: {{text}}; }
QPushButton#toolAction:pressed { background: {{outlineVariant}}; }
QPushButton#toolPrimary { color: {{primary}}; }
QPushButton#toolPrimary:hover { background: {{primaryContainer}}; color: {{onPrimaryContainer}}; }

QPushButton#toolIcon {
    background: transparent;
    color: {{muted}};
    border: 0;
    border-radius: 20px;
    min-width: 40px;
    max-width: 40px;
    min-height: 40px;
    max-height: 40px;
    padding: 0;
}

QPushButton#toolIcon:hover { background: {{surfaceVariant}}; color: {{text}}; }
QPushButton#toolIcon:pressed { background: {{outlineVariant}}; }

QPushButton#fab {
    background: {{primaryContainer}};
    color: {{onPrimaryContainer}};
    border: 0;
    border-radius: 28px;
    min-width: 56px;
    max-width: 56px;
    min-height: 56px;
    max-height: 56px;
    padding: 0;
}

QPushButton#fab:hover { background: {{primary}}; color: {{onPrimary}}; }
QPushButton#fab:pressed { background: {{primaryPressed}}; }

QPushButton#chip {
    background: {{surfaceVariant}};
    color: {{text}};
    border: 0;
    border-radius: 16px;
    padding: 5px 14px;
    min-height: 22px;
    font-size: 12px;
    font-weight: 500;
}

QPushButton#chip:hover { background: {{outlineVariant}}; }
QPushButton#chip:checked { background: {{secondaryContainer}}; color: {{onSecondaryContainer}}; }

/* ---------- Text fields ---------- */
QLineEdit, QPlainTextEdit, QComboBox, QSpinBox {
    background: {{surface}};
    color: {{text}};
    border: 1px solid {{outline}};
    border-radius: 12px;
    padding: 10px 14px;
    min-height: 20px;
    selection-background-color: {{primaryContainer}};
    selection-color: {{onPrimaryContainer}};
}

QPlainTextEdit { border-radius: 16px; }
QLineEdit:hover, QPlainTextEdit:hover, QComboBox:hover, QSpinBox:hover { border-color: {{text}}; }
QLineEdit:focus, QPlainTextEdit:focus, QComboBox:focus, QSpinBox:focus {
    border: 2px solid {{primary}};
    padding: 9px 13px;
}
QLineEdit:disabled, QPlainTextEdit:disabled, QComboBox:disabled, QSpinBox:disabled { color: {{disabled}}; border-color: {{outlineVariant}}; }

QLineEdit#searchField {
    background: {{surfaceVariant}};
    border: 0;
    border-radius: 28px;
    padding: 10px 16px;
    min-height: 26px;
    font-size: 14px;
}

QLineEdit#searchField:focus { border: 2px solid {{primary}}; padding: 9px 15px; }
QLineEdit#mono { font-family: "Cascadia Mono", Consolas, monospace; font-size: 13px; }

/* Let Qt draw its native arrow. The CSS border-triangle trick is not
   supported for subcontrols and renders as a solid black square. */
QComboBox::drop-down { border: 0; width: 26px; }

QComboBox QAbstractItemView {
    background: {{surfaceTop}};
    color: {{text}};
    border: 1px solid {{outlineVariant}};
    border-radius: 12px;
    selection-background-color: {{secondaryContainer}};
    selection-color: {{onSecondaryContainer}};
    padding: 6px;
}

/* Spin boxes keep their native up/down arrows: the CSS triangle subcontrols
   render as oversized blocks on Windows and do not scale with the theme. */

/* ---------- Selection controls ---------- */
QCheckBox {
    color: {{text}};
    spacing: 12px;
    background: transparent;
    min-height: 24px;
}

QCheckBox::indicator {
    width: 20px;
    height: 20px;
    border: 2px solid {{outline}};
    border-radius: 6px;
    background: {{surface}};
}

QCheckBox::indicator:hover { border-color: {{primary}}; background: {{primaryContainer}}; }
QCheckBox::indicator:checked { background: {{primary}}; border-color: {{primary}}; }
QCheckBox:disabled { color: {{disabled}}; }

QRadioButton { color: {{text}}; spacing: 12px; background: transparent; min-height: 24px; }
QRadioButton::indicator { width: 20px; height: 20px; border: 2px solid {{outline}}; border-radius: 10px; background: {{surface}}; }
QRadioButton::indicator:checked { border: 6px solid {{primary}}; background: {{surface}}; }

/* ---------- Settings navigation ---------- */
QListWidget#settingsNav {
    background: {{surfaceTop}};
    border: 1px solid {{outlineVariant}};
    border-radius: 20px;
    padding: 8px;
}

QListWidget#settingsNav::item {
    background: transparent;
    color: {{muted}};
    border: 0;
    border-radius: 16px;
    padding: 12px 14px;
    font-size: 14px;
    font-weight: 500;
}

QListWidget#settingsNav::item:hover { background: {{surfaceVariant}}; color: {{text}}; }
QListWidget#settingsNav::item:selected {
    background: {{secondaryContainer}};
    color: {{onSecondaryContainer}};
}
/* No native black focus rectangle around the active category. */
QListWidget#settingsNav::item:focus { border: 0; outline: 0; }
QListWidget#settingsNav { outline: 0; }
QWidget#settingsStack *:focus { outline: 0; }

QScrollArea#settingsScroll { background: transparent; border: 0; }
QScrollArea { background: transparent; border: 0; }
QScrollArea > QWidget > QWidget { background: transparent; }

/* ---------- Progress ---------- */
QProgressBar {
    background: {{surfaceVariant}};
    border: 0;
    border-radius: 3px;
    height: 6px;
    text-align: center;
    color: transparent;
}

QProgressBar::chunk { background: {{primary}}; border-radius: 3px; }

/* ---------- Data table and lists ---------- */
QTableWidget {
    background: {{surface}};
    alternate-background-color: {{surfaceTop}};
    border: 1px solid {{outlineVariant}};
    border-radius: 0px;
    gridline-color: {{outlineVariant}};
    selection-background-color: {{secondaryContainer}};
    selection-color: {{onSecondaryContainer}};
}

QTableWidget::item {
    padding: 14px 16px;
    border: 0;
    border-right: 1px solid {{outlineVariant}};
    border-bottom: 1px solid {{outlineVariant}};
    background: transparent;
    color: {{text}};
    text-decoration: none;
}

QTableWidget::item:selected {
    background: {{secondaryContainer}};
    color: {{onSecondaryContainer}};
    border-right: 1px solid {{outlineVariant}};
    border-bottom: 1px solid {{outlineVariant}};
    text-decoration: none;
}

QTableWidget::item:hover { background: {{surfaceVariant}}; }
/* The delegate removes the focus rectangle; keep the normal cell borders so
   the table outline stays continuous on the focused cell. */
QTreeWidget#groupTree::item:focus { border: 0; }

QTreeWidget#groupTree {
    background: transparent;
    border: 0;
    padding: 2px;
    font-size: 12px;
}

QTreeWidget#groupTree::item {
    padding: 7px 10px;
    border: 0;
    border-radius: 12px;
    font-size: 12px;
    color: {{muted}};
    text-decoration: none;
}

QTreeWidget#groupTree::item:hover { background: {{surfaceVariant}}; color: {{text}}; }
QTreeWidget#groupTree::item:selected {
    background: {{secondaryContainer}};
    color: {{onSecondaryContainer}};
    border: 0;
    text-decoration: none;
}

QHeaderView { background: transparent; }
QHeaderView::section {
    background: {{surface}};
    color: {{muted}};
    border: 0;
    border-right: 1px solid {{outlineVariant}};
    border-bottom: 1px solid {{outlineVariant}};
    padding: 10px 16px;
    font-size: 12px;
    font-weight: 600;
}

QSplitter::handle:horizontal {
    background: {{outlineVariant}};
    width: 3px;
    margin: 8px 0;
}
QSplitter::handle:horizontal:hover { background: {{primary}}; }

QScrollBar:vertical { background: transparent; width: 12px; margin: 4px 2px; }
QScrollBar::handle:vertical { background: {{outlineVariant}}; border-radius: 6px; min-height: 32px; }
QScrollBar::handle:vertical:hover { background: {{outline}}; }
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
QScrollBar:horizontal { background: transparent; height: 12px; margin: 2px 4px; }
QScrollBar::handle:horizontal { background: {{outlineVariant}}; border-radius: 6px; min-width: 32px; }
QScrollBar::handle:horizontal:hover { background: {{outline}}; }
QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0; }

QToolTip {
    background: {{tooltipBg}};
    color: {{tooltipText}};
    border: 0;
    border-radius: 4px;
    padding: 6px 8px;
}

QDialog { background: {{bg}}; }
QDialog#dialogCard { background: {{bg}}; }
QMessageBox { background: {{bg}}; }
QMessageBox QLabel { color: {{text}}; }
)qss");

    for (auto it = c.constBegin(); it != c.constEnd(); ++it) {
        style.replace(it.key(), it.value());
    }
    return style;
}
