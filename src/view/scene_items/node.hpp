// This file is part of Heimer.
// Copyright (C) 2018 Jussi Lind <jussi.lind@iki.fi>
//
// Heimer is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
// Heimer is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with Heimer. If not, see <http://www.gnu.org/licenses/>.

#ifndef NODE_HPP
#define NODE_HPP

#include <QFont>
#include <QGraphicsItem>
#include <QImage>
#include <QObject>

#include <map>
#include <vector>

#include "../../common/types.hpp"
#include "../../domain/shadow_effect_params.hpp"

#include "edge.hpp"
#include "edge_point.hpp"
#include "node_handle.hpp"
#include "scene_item_base.hpp"

class Image;
class QGraphicsTextItem;
class TextEdit;

class SettingsProxy;

namespace SceneItems {

struct NodeModel;

//! Freely placeable target node.
class Node : public SceneItemBase
{
    Q_OBJECT

public:
    //! Constructor.
    Node();

    //! Copy constructor.
    Node(NodeCR other);

    ~Node() override;

    void addGraphicsEdge(EdgeR edge);

    void adjustSize();

    void applyImage(const Image & image);

    //! \return The bounding rect including the selection ring.
    QRectF boundingRect() const override;

    //! \return The rect of the node body, i.e. without the selection ring.
    QRectF bodyRect() const;

    //! \return The rect of the node body in scene coordinates.
    QRectF sceneBodyRect() const;

    QPainterPath shape() const override;

    QColor color() const;

    bool containsText(const QString & text) const;

    int cornerRadius() const;

    void enableShadowEffect(bool enable) override;

    static std::pair<EdgePoint, EdgePoint> getNearestEdgePoints(NodeCR node1, NodeCR node2);

    void hideHandlesWithAnimation();

    bool pointBeyondHideHandlesDistance(const QPointF & point) const;

    void highlightText(const QString & text);

    size_t imageRef() const;

    int index() const;

    static NodeP lastHoveredNode();

    QPointF location() const;

    QRectF placementBoundingRect() const;

    void removeGraphicsEdge(EdgeR edge);

    void removeFromScene() override;

    void removeFromSceneWithAnimation() override;

    bool selected() const;

    void setColor(const QColor & color);

    void setCornerRadius(int value);

    void changeFont(const QFont & font);

    void setHandlesVisible(bool visible);

    void setImageRef(size_t imageRef);

    void setIndex(int index);

    void setLocation(QPointF newLocation);

    void setSelected(bool selected);

    const ShadowEffectParams & shadowEffect() const;

    void setShadowEffect(const ShadowEffectParams & params);

    void setSize(const QSizeF & size);

    void setText(const QString & text);

    void setTextColor(const QColor & color);

    void setTextInputActive(bool active);

    void setTextSize(int textSize);

    QSizeF size() const;

    QString text() const;

    QColor textColor() const;

    void unselectText();

signals:

    void imageRequested(size_t imageRef, Node & node);

    void undoPointRequested();

protected:
    void hoverEnterEvent(QGraphicsSceneHoverEvent * event) override;

    void hoverMoveEvent(QGraphicsSceneHoverEvent * event) override;

    void hoverLeaveEvent(QGraphicsSceneHoverEvent * event) override;

    void mousePressEvent(QGraphicsSceneMouseEvent * event) override;

    void paint(QPainter * painter, const QStyleOptionGraphicsItem * option, QWidget * widget = nullptr) override;

private:
    void addHandlesToScene();

    void createEdgePoints();

    QPixmap createEmptyBackgroundPixmap() const;

    void createHandles();

    QRectF expandedTextEditRect() const;

    void initTextField();

    void paintBackground(QPainter & painter);

    void paintBackgroundPixmapOnNode(QPainter & painter, const QPixmap & emptyBackgroundPixmap);

    void paintBackgroundWithPixmap(QPainter & painter);

    void paintBackgroundWithSolidColor(QPainter & painter);

    void paintPatchForTextEdit(QPainter & painter);

    void paintSelectionRing(QPainter & painter);

    void paintPixmapOnEmptyBackgroundPixmap(QPixmap & emptyBackgroundPixmap);

    void lowerBody();

    void lowerHandles();

    double normalizedWidthInView() const;

    void raiseBody();

    void raiseHandles();

    void removeHandles();

    QBrush scaledBackgroundPixmapBrush() const;

    void updateEdgeLines();

    void updateHandlePositions();

    void updateShadowEffect();

    void paintShadow(QPainter & painter);

    //! \return The space needed around the body for the shadow and the selection ring.
    double margin() const;

    //! \return The zoom factor of the view showing the node.
    double viewScale() const;

    SettingsProxyS m_settingsProxy;

    ShadowEffectParams m_shadowEffectParams;

    std::unique_ptr<NodeModel> m_nodeModel;

    int m_cornerRadius = 0;

    int m_textSize = 11; // Not sure if we should set yet another default value here..

    QFont m_font;

    bool m_selected = false;

    bool m_hovered = false;

    bool m_shadowEffectEnabled = true;

    //! Cached blurred shadow and the parameters it was created with
    QImage m_shadowImage;

    QString m_shadowImageKey;

    std::map<NodeHandle::Role, NodeHandle *> m_handles;

    std::vector<EdgeP> m_graphicsEdges;

    std::vector<EdgePoint> m_edgePoints;

    TextEdit * m_textEdit;

    QPointF m_currentMousePos;

    QPixmap m_pixmap;

    static NodeP m_lastHoveredNode;

    const int m_contentPadding = 10;

    //! Space between the node body and the selection ring
    const double m_selectionRingGap = 2.5;

    const double m_selectionRingWidth = 2;

    //! The handles have a constant size on the screen, so these are in pixels
    const int m_handleRadius = 15;

    const int m_handleRadiusSmall = 13;

    //! Space between the node and its handles in pixels
    const int m_handleGap = 8;

    const QColor m_textEditBackgroundColorDark { 0x00, 0x00, 0x00, 0x10 };

    const QColor m_textEditBackgroundColorLight { 0xff, 0xff, 0xff, 0x10 };
};

} // namespace SceneItems

#endif // NODE_HPP
