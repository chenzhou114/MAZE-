#include "client/MazeView.h"

#include <QFont>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPolygonF>

#include <algorithm>
#include <cmath>

namespace {
constexpr double kMinCell = 2.0;
}

MazeView::MazeView(QWidget* parent) : QWidget(parent) {
    setFocusPolicy(Qt::StrongFocus);
    setMinimumSize(220, 200);
}

void MazeView::setLevel(const core::GameLevel& level) {
    level_ = level;
    hasMaze_ = level_.maze.rows() > 0 && level_.maze.cols() > 0;
    signals_ = level_.circuit.signalValues();
    path_.clear();
    visited_.clear();
    consumed_.clear();
    players_.clear();
    update();
}

void MazeView::clearMaze() {
    hasMaze_ = false;
    level_ = core::GameLevel();
    signals_.clear();
    players_.clear();
    path_.clear();
    visited_.clear();
    consumed_.clear();
    update();
}

void MazeView::setSignals(const std::vector<std::uint8_t>& signals) {
    signals_ = signals;
    update();
}

void MazeView::setPlayers(const std::vector<PlayerMark>& players) {
    players_ = players;
    update();
}

void MazeView::setPath(const std::vector<core::Pos>& path) {
    path_ = path;
    update();
}

void MazeView::setConsumedTraps(const std::vector<core::Pos>& traps) {
    consumed_ = traps;
    update();
}

void MazeView::setVisited(const std::vector<core::Pos>& visited) {
    visited_ = visited;
    update();
}

void MazeView::setCompact(bool compact) {
    compact_ = compact;
    update();
}

QRectF MazeView::cellRect(int row, int col, double inset) const {
    return QRectF(origin_.x() + col * cellPx_ + inset, origin_.y() + row * cellPx_ + inset,
                  cellPx_ - 2.0 * inset, cellPx_ - 2.0 * inset);
}

QPointF MazeView::centerOf(core::Pos p) const {
    return QPointF(origin_.x() + (p.c + 0.5) * cellPx_, origin_.y() + (p.r + 0.5) * cellPx_);
}

bool MazeView::signalAt(core::Pos p) const {
    if (!hasMaze_) return false;
    if (!level_.maze.inBounds(p)) return false;
    const std::size_t idx = static_cast<std::size_t>(level_.maze.indexOf(p));
    if (idx >= signals_.size()) return false;
    return signals_[idx] != 0;
}

bool MazeView::isConsumed(core::Pos p) const {
    return std::find(consumed_.begin(), consumed_.end(), p) != consumed_.end();
}

// 陷阱当前是否"看得见"：有信号且还没被踩掉；否则按普通通路画
bool MazeView::trapVisible(core::Pos p) const {
    return signalAt(p) && !isConsumed(p);
}

QColor MazeView::cellBg(core::Cell cell, bool sig) {
    switch (cell) {
        case core::Cell::Start:  return QColor("#DCFCE7");
        case core::Cell::End:    return QColor("#FEF3C7");
        case core::Cell::Trap:   return sig ? QColor("#FEE2E2") : QColor("#F8FAFC");
        case core::Cell::Switch: return sig ? QColor("#FEF08A") : QColor("#E2E8F0");
        case core::Cell::Door:   return sig ? QColor("#86EFAC") : QColor("#78350F");
        case core::Cell::GateAnd:
        case core::Cell::GateOr:
        case core::Cell::GateNot:
        case core::Cell::GateXor: return QColor("#EDE9FE");
        case core::Cell::Wall:   return QColor("#334155");
        default:                 return QColor("#F8FAFC");
    }
}

void MazeView::paintEvent(QPaintEvent* /*event*/) {
    if (!hasMaze_) return;
    const core::Maze& maze = level_.maze;
    const int rows = maze.rows();
    const int cols = maze.cols();
    if (rows <= 0 || cols <= 0) return;

    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setRenderHint(QPainter::TextAntialiasing, true);

    // 1. 计算几何：整个迷宫等比塞进控件并居中
    const double margin = compact_ ? 6.0 : 12.0;
    const double availW = std::max(1.0, width() - margin * 2.0);
    const double availH = std::max(1.0, height() - margin * 2.0);
    cellPx_ = std::max(kMinCell, std::min(availW / cols, availH / rows));
    origin_ = QPointF((width() - cellPx_ * cols) / 2.0, (height() - cellPx_ * rows) / 2.0);

    const QRectF board(origin_.x(), origin_.y(), cellPx_ * cols, cellPx_ * rows);
    const double radius = compact_ ? 6.0 : 14.0;

    // 2. 白色圆角底板 + 裁剪：所有内容不超出板外
    QPainterPath clip;
    clip.addRoundedRect(board.adjusted(-1, -1, 1, 1), radius, radius);
    p.save();
    p.setClipPath(clip);
    p.fillPath(clip, QColor("#FFFFFF"));

    drawBoard(p);
    drawWires(p);
    drawCellMarks(p);
    drawVisitAndPath(p);
    drawPlayers(p);
    p.restore();

    // 9. 棋盘外描边
    p.setPen(QPen(QColor("#CBD5E1"), compact_ ? 1.5 : 2.0));
    p.setBrush(Qt::NoBrush);
    p.drawRoundedRect(board.adjusted(-1, -1, 1, 1), radius, radius);
}

void MazeView::drawBoard(QPainter& p) {
    const core::Maze& maze = level_.maze;
    p.setPen(Qt::NoPen);
    for (int r = 0; r < maze.rows(); ++r) {
        for (int c = 0; c < maze.cols(); ++c) {
            const core::Pos pos{r, c};
            const core::Cell cell = maze.at(r, c);
            if (cell == core::Cell::Wall) continue;
            if (cell == core::Cell::Start || cell == core::Cell::End) continue;  // 底板统一画在下面
            bool sig = signalAt(pos);
            const QColor bg = cellBg(cell, sig);
            p.setBrush(bg);
            p.drawRoundedRect(cellRect(r, c, cellPx_ * 0.06), cellPx_ * 0.16, cellPx_ * 0.16);
        }
    }
    // 墙与起点/终点：先画底色再压墙块，保证整体一致
    for (int r = 0; r < maze.rows(); ++r) {
        for (int c = 0; c < maze.cols(); ++c) {
            const core::Cell cell = maze.at(r, c);
            if (cell == core::Cell::Wall) {
                p.setBrush(QColor("#334155"));
                p.drawRoundedRect(cellRect(r, c, cellPx_ * 0.05), cellPx_ * 0.14, cellPx_ * 0.14);
            } else if (cell == core::Cell::Start || cell == core::Cell::End) {
                p.setBrush(cellBg(cell, false));
                p.drawRoundedRect(cellRect(r, c, cellPx_ * 0.06), cellPx_ * 0.16, cellPx_ * 0.16);
            }
        }
    }
}

void MazeView::drawWires(QPainter& p) {
    const double dotR = std::max(1.5, cellPx_ * 0.09);
    for (const core::Wire& w : level_.circuit.wires()) {
        if (!level_.maze.inBounds(w.from) || !level_.maze.inBounds(w.to)) continue;
        const bool powered = signalAt(w.from);
        const QPointF a = centerOf(w.from);
        const QPointF b = centerOf(w.to);
        const QColor lineColor = powered ? QColor("#EF4444") : QColor("#94A3B8");

        const double dx = b.x() - a.x();
        const double dy = b.y() - a.y();
        const double len = std::sqrt(dx * dx + dy * dy);
        if (len < 1.0) continue;
        const double ux = dx / len;
        const double uy = dy / len;

        // 线：从起点圆点边缘出发，到终点箭头之前结束
        const double stop = std::max(cellPx_ * 0.30, dotR * 2.0);
        if (len > dotR + stop + 1.0) {
            QPen pen(lineColor, std::max(1.4, cellPx_ * 0.08));
            pen.setCapStyle(Qt::RoundCap);
            p.setPen(pen);
            p.setBrush(Qt::NoBrush);
            p.drawLine(QPointF(a.x() + ux * dotR, a.y() + uy * dotR),
                       QPointF(b.x() - ux * stop, b.y() - uy * stop));
        }

        // 起点小圆点
        p.setPen(Qt::NoPen);
        p.setBrush(lineColor);
        p.drawEllipse(a, dotR, dotR);

        // 终点前箭头（单位向量 + 垂直向量算三角形三个点）
        const double ah = std::max(3.0, cellPx_ * 0.15);
        const QPointF tip(b.x() - ux * (cellPx_ * 0.26), b.y() - uy * (cellPx_ * 0.26));
        const QPointF base(tip.x() - ux * ah, tip.y() - uy * ah);
        const QPointF perp(-uy, ux);
        QPolygonF tri;
        tri << tip << (base + perp * (ah * 0.55)) << (base - perp * (ah * 0.55));
        p.drawPolygon(tri);
    }
}

void MazeView::drawCellMarks(QPainter& p) {
    const core::Maze& maze = level_.maze;
    const bool tiny = cellPx_ < 18.0;

    QFont f = font();
    f.setBold(true);
    f.setPixelSize(std::max(8, static_cast<int>(cellPx_ * 0.38)));
    p.setFont(f);

    for (int r = 0; r < maze.rows(); ++r) {
        for (int c = 0; c < maze.cols(); ++c) {
            const core::Pos pos{r, c};
            const core::Cell cell = maze.at(r, c);
            if (cell == core::Cell::Wall) continue;
            if (cell == core::Cell::Path) continue;

            const bool sig = signalAt(pos);
            const QPointF ctr = centerOf(pos);
            const QRectF box = cellRect(r, c, 0.0);

            switch (cell) {
                case core::Cell::Start:
                    if (tiny) {
                        p.setPen(Qt::NoPen);
                        p.setBrush(QColor("#22C55E"));
                        p.drawEllipse(ctr, cellPx_ * 0.20, cellPx_ * 0.20);
                    } else {
                        p.setPen(QColor("#15803D"));
                        p.drawText(box, Qt::AlignCenter, QStringLiteral("起"));
                    }
                    break;

                case core::Cell::End:
                    if (tiny) {
                        p.setPen(Qt::NoPen);
                        p.setBrush(QColor("#F59E0B"));
                        p.drawEllipse(ctr, cellPx_ * 0.20, cellPx_ * 0.20);
                    } else {
                        p.setPen(QColor("#B45309"));
                        p.drawText(box, Qt::AlignCenter, QStringLiteral("终"));
                    }
                    break;

                case core::Cell::Trap: {
                    if (!trapVisible(pos)) break;  // 未激活或已踩掉：当普通通路
                    if (tiny) {
                        p.setPen(Qt::NoPen);
                        p.setBrush(QColor("#DC2626"));
                        p.drawEllipse(ctr, cellPx_ * 0.20, cellPx_ * 0.20);
                    } else {
                        const double h = cellPx_ * 0.30;
                        QPolygonF tri;
                        tri << QPointF(ctr.x(), ctr.y() - h)
                            << QPointF(ctr.x() + h * 0.9, ctr.y() + h * 0.7)
                            << QPointF(ctr.x() - h * 0.9, ctr.y() + h * 0.7);
                        p.setPen(Qt::NoPen);
                        p.setBrush(QColor("#FCA5A5"));
                        p.drawPolygon(tri);
                        p.setPen(QPen(QColor("#B91C1C"), 1.2));
                        p.setBrush(Qt::NoBrush);
                        p.drawPolygon(tri);
                        p.setPen(QColor("#B91C1C"));
                        p.drawText(box, Qt::AlignCenter, QStringLiteral("!"));
                    }
                    break;
                }

                case core::Cell::Switch:
                    if (tiny) {
                        p.setPen(Qt::NoPen);
                        p.setBrush(sig ? QColor("#EAB308") : QColor("#94A3B8"));
                        p.drawEllipse(ctr, cellPx_ * 0.20, cellPx_ * 0.20);
                    } else {
                        p.setPen(sig ? QColor("#A16207") : QColor("#475569"));
                        p.drawText(box, Qt::AlignCenter, sig ? QStringLiteral("开") : QStringLiteral("关"));
                    }
                    break;

                case core::Cell::Door:
                    if (tiny) {
                        p.setPen(Qt::NoPen);
                        p.setBrush(sig ? QColor("#22C55E") : QColor("#B45309"));
                        const double s = cellPx_ * 0.20;
                        p.drawRoundedRect(QRectF(ctr.x() - s, ctr.y() - s, s * 2, s * 2), 2, 2);
                    } else {
                        p.setPen(sig ? QColor("#166534") : QColor("#FDE68A"));
                        p.drawText(box, Qt::AlignCenter, QStringLiteral("门"));
                    }
                    break;

                case core::Cell::GateAnd:
                case core::Cell::GateOr:
                case core::Cell::GateNot:
                case core::Cell::GateXor:
                    if (tiny) {
                        p.setPen(Qt::NoPen);
                        p.setBrush(QColor("#8B5CF6"));
                        p.drawEllipse(ctr, cellPx_ * 0.18, cellPx_ * 0.18);
                    } else {
                        p.setPen(QColor("#6D28D9"));
                        p.drawText(box, Qt::AlignCenter, QString(QChar(core::cellChar(cell))));
                    }
                    break;

                default:
                    break;
            }
        }
    }
}

void MazeView::drawVisitAndPath(QPainter& p) {
    // 访问标记：很淡的蓝点
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(59, 130, 246, 70));
    const double vr = std::max(1.2, cellPx_ * 0.07);
    for (const core::Pos& v : visited_) {
        if (!level_.maze.inBounds(v)) continue;
        p.drawEllipse(centerOf(v), vr, vr);
    }

    // 路径高亮：半透明粗蓝线
    if (path_.size() >= 2) {
        QPolygonF poly;
        for (const core::Pos& q : path_) {
            if (level_.maze.inBounds(q)) poly << centerOf(q);
        }
        if (poly.size() >= 2) {
            QPen pen(QColor(37, 99, 235, 150), std::max(2.0, cellPx_ * 0.22));
            pen.setCapStyle(Qt::RoundCap);
            pen.setJoinStyle(Qt::RoundJoin);
            p.setPen(pen);
            p.setBrush(Qt::NoBrush);
            p.drawPolyline(poly);
        }
    }
}

void MazeView::drawPlayers(QPainter& p) {
    if (players_.empty()) return;
    const double baseR = std::max(3.0, cellPx_ * 0.30);
    for (std::size_t i = 0; i < players_.size(); ++i) {
        const PlayerMark& m = players_[i];
        if (!level_.maze.inBounds(m.pos)) continue;

        QPointF ctr = centerOf(m.pos);

        // 两个棋子同格时左右错开半个身位，避免完全重叠
        int sameCount = 0;
        int order = 0;
        for (std::size_t j = 0; j < players_.size(); ++j) {
            if (players_[j].pos == m.pos) {
                if (j < i) ++order;
                ++sameCount;
            }
        }
        if (sameCount > 1) ctr.rx() += (order - (sameCount - 1) / 2.0) * cellPx_ * 0.42;

        const double r = sameCount > 1 ? baseR / 1.15 : baseR;

        // 眩晕中：额外画橙色虚线圈
        if (m.stunned) {
            QPen sp(QColor("#F97316"), std::max(1.5, cellPx_ * 0.07), Qt::DashLine);
            p.setPen(sp);
            p.setBrush(Qt::NoBrush);
            p.drawEllipse(ctr, r + cellPx_ * 0.12, r + cellPx_ * 0.12);
        }

        // 白边彩色圆
        const double whiteR = r + std::max(1.5, cellPx_ * 0.06);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor("#FFFFFF"));
        p.drawEllipse(ctr, whiteR, whiteR);
        p.setBrush(m.color);
        p.drawEllipse(ctr, r, r);

        // 格子够大时圆内写 A / B / 1
        if (!m.label.isEmpty() && r >= 6.0) {
            QFont f = font();
            f.setBold(true);
            f.setPixelSize(std::max(8, static_cast<int>(r * 1.1)));
            p.setFont(f);
            p.setPen(QColor("#FFFFFF"));
            p.drawText(QRectF(ctr.x() - r, ctr.y() - r, r * 2, r * 2), Qt::AlignCenter, m.label);
        }
    }
}

void MazeView::keyPressEvent(QKeyEvent* event) {
    int dir = -1;
    switch (event->key()) {
        case Qt::Key_Up:    case Qt::Key_W: dir = 0; break;
        case Qt::Key_Right: case Qt::Key_D: dir = 1; break;
        case Qt::Key_Down:  case Qt::Key_S: dir = 2; break;
        case Qt::Key_Left:  case Qt::Key_A: dir = 3; break;
        default: break;
    }
    if (dir >= 0) {
        emit moveRequested(dir);
        event->accept();
        return;
    }
    QWidget::keyPressEvent(event);
}

void MazeView::mousePressEvent(QMouseEvent* event) {
    setFocus(Qt::MouseFocusReason);
    QWidget::mousePressEvent(event);
}
