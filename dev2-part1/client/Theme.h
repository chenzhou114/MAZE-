#pragma once
// B 组 · 主题与通用工具：配色、QSS 样式表、单调时钟与时间格式化

#include <QColor>
#include <QString>
#include <chrono>

namespace theme {

inline constexpr const char* kBg = "#F3F5F9";
inline constexpr const char* kCard = "#FFFFFF";
inline constexpr const char* kText = "#1E293B";
inline constexpr const char* kMuted = "#64748B";
inline constexpr const char* kPrimary = "#2563EB";
inline constexpr const char* kSuccess = "#15803D";
inline constexpr const char* kDanger = "#DC2626";
inline constexpr const char* kWarning = "#D97706";
inline constexpr const char* kBorder = "#CBD5E1";

inline QColor qcolor(const char* hex) { return QColor(QString::fromLatin1(hex)); }

// 单调时钟毫秒：计时、眩晕、倒计时统一使用，不受系统时间调整影响
inline long long nowMs() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}

// 毫秒 → mm:ss.mmm（例如 00:01.246）
inline QString formatMs(long long ms) {
    if (ms < 0) ms = 0;
    const long long minutes = ms / 60000;
    const long long seconds = (ms / 1000) % 60;
    const long long milli = ms % 1000;
    return QString("%1:%2.%3")
        .arg(minutes, 2, 10, QChar('0'))
        .arg(seconds, 2, 10, QChar('0'))
        .arg(milli, 3, 10, QChar('0'));
}

// 全局 QSS：浅色卡片风格，按钮用动态属性 kind = primary / danger / menu 区分
inline QString appStyleSheet() {
    return QString::fromLatin1(R"QSS(
QMainWindow, QDialog { background: #F3F5F9; }
QLabel { color: #1E293B; background: transparent; }
QLabel#title { font-size: 22px; font-weight: 700; color: #0F172A; }
QLabel#sectionTitle { font-size: 16px; font-weight: 700; color: #0F172A; }
QLabel#muted { color: #64748B; }
QLabel#errorText { color: #B91C1C; font-weight: 600; }

QPushButton {
    background: #FFFFFF; border: 1px solid #CBD5E1; border-radius: 8px;
    padding: 8px 16px; color: #1E293B;
}
QPushButton:hover { background: #F1F5F9; border-color: #94A3B8; }
QPushButton:pressed { background: #E2E8F0; }
QPushButton:disabled { background: #E2E8F0; color: #94A3B8; border-color: #CBD5E1; }

QPushButton[kind="primary"] {
    background: #2563EB; border-color: #2563EB; color: #FFFFFF; font-weight: 600;
}
QPushButton[kind="primary"]:hover { background: #1D4ED8; border-color: #1D4ED8; }
QPushButton[kind="primary"]:pressed { background: #1E40AF; }
QPushButton[kind="primary"]:disabled { background: #BFDBFE; border-color: #BFDBFE; color: #FFFFFF; }

QPushButton[kind="danger"] {
    background: #DC2626; border-color: #DC2626; color: #FFFFFF; font-weight: 600;
}
QPushButton[kind="danger"]:hover { background: #B91C1C; border-color: #B91C1C; }
QPushButton[kind="danger"]:pressed { background: #991B1B; }

QPushButton[kind="menu"] {
    background: #FFFFFF; border: 1px solid #CBD5E1; border-radius: 10px;
    padding: 12px 20px; font-size: 15px; font-weight: 600;
}
QPushButton[kind="menu"]:hover { background: #EFF6FF; border-color: #2563EB; color: #1D4ED8; }

QLineEdit, QSpinBox {
    background: #FFFFFF; border: 1px solid #CBD5E1; border-radius: 6px; padding: 6px 8px;
    color: #1E293B; selection-background-color: #2563EB; selection-color: #FFFFFF;
}
QLineEdit:focus, QSpinBox:focus { border-color: #2563EB; }

QTreeWidget, QTableWidget, QListWidget {
    background: #FFFFFF; border: 1px solid #CBD5E1; border-radius: 8px;
    alternate-background-color: #F8FAFC; color: #1E293B;
}
QTreeWidget::item, QListWidget::item { padding: 4px 6px; }
QTreeWidget::item:selected, QListWidget::item:selected,
QTableWidget::item:selected { background: #DBEAFE; color: #1E3A8A; }

QHeaderView::section {
    background: #F1F5F9; border: none; border-bottom: 1px solid #CBD5E1;
    padding: 6px 8px; font-weight: 600; color: #334155;
}

QScrollBar:vertical { background: transparent; width: 10px; margin: 0; }
QScrollBar::handle:vertical { background: #CBD5E1; border-radius: 5px; min-height: 24px; }
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
)QSS");
}

}  // namespace theme
