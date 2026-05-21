#ifndef PUZZLE_DROP_ZONE_H
#define PUZZLE_DROP_ZONE_H

#include <QLabel>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QMimeData>

class PuzzleDropZone : public QLabel
{
    Q_OBJECT

public:
    explicit PuzzleDropZone(int expectedId, int row, int col, QWidget* parent = nullptr)
        : QLabel(parent), expectedPieceId(expectedId), gridRow(row), gridCol(col)
    {
        setFixedSize(120, 120);
        setStyleSheet("border: 2px dashed #999; background: #f0f0f0;");
        setAcceptDrops(true);
        currentPiece = nullptr;
    }

    int getExpectedId() const { return expectedPieceId; }
    bool hasPiece() const { return currentPiece != nullptr; }
    QLabel* getCurrentPiece() const { return currentPiece; }

protected:
    void dragEnterEvent(QDragEnterEvent* event) override
    {
        if (event->mimeData()->hasText()) {
            event->acceptProposedAction();
        }
    }

    void dropEvent(QDropEvent* event) override
    {
        int pieceId = event->mimeData()->text().toInt();

        if (pieceId == expectedPieceId && currentPiece == nullptr) {
            // Правильное размещение
            currentPiece = new QLabel(this);
            // ... настройка фрагмента
            emit piecePlacedCorrectly(gridRow, gridCol);
        } else {
            // Неправильное размещение
            emit wrongPlacement();
        }
        event->acceptProposedAction();
    }

signals:
    void piecePlacedCorrectly(int row, int col);
    void wrongPlacement();

private:
    int expectedPieceId;
    int gridRow;
    int gridCol;
    QLabel* currentPiece;
};

#endif // PUZZLE_DROP_ZONE_H
