#include "mytablewidget.h"

MyTableWidget::MyTableWidget(QWidget *parent)
    : QTableWidget(parent)
{
    setAcceptDrops(true);
    setDragEnabled(false);
    setSelectionMode(QAbstractItemView::NoSelection);
}

void MyTableWidget::mousePressEvent(QMouseEvent *event)
{
    startPos = event->pos();
    QTableWidget::mousePressEvent(event);
}

void MyTableWidget::mouseMoveEvent(QMouseEvent *event)
{
    if (!(event->buttons() & Qt::LeftButton)) {
        return;
    }

    if ((event->pos() - startPos).manhattanLength() < QApplication::startDragDistance()) {
        return;
    }

    QModelIndex index = indexAt(startPos);
    if (!index.isValid()) {
        return;
    }

    dragIndex = index;

    QMimeData *mimeData = new QMimeData;
    mimeData->setData("application/x-qtablewidget-item", QByteArray());
    QDrag *drag = new QDrag(this);
    drag->setMimeData(mimeData);
    drag->exec(Qt::MoveAction);
}

void MyTableWidget::dragEnterEvent(QDragEnterEvent *event)
{
    if (event->mimeData()->hasFormat("application/x-qtablewidget-item")) {
        event->acceptProposedAction();
    }
}

void MyTableWidget::dragMoveEvent(QDragMoveEvent *event)
{
    if (event->mimeData()->hasFormat("application/x-qtablewidget-item")) {
        event->acceptProposedAction();
    }
}

void MyTableWidget::dropEvent(QDropEvent *event)
{
    if (!dragIndex.isValid()) {
        return;
    }

    QModelIndex targetIndex = indexAt(event->pos());

    if (!targetIndex.isValid() || targetIndex == dragIndex) {
        return;
    }

    QTableWidgetItem *dragItem = takeItem(dragIndex.row(), dragIndex.column());
    QTableWidgetItem *targetItem = takeItem(targetIndex.row(), targetIndex.column());

    setItem(dragIndex.row(), dragIndex.column(), targetItem);
    setItem(targetIndex.row(), targetIndex.column(), dragItem);
}
