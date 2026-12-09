// This file is part of Heimer.
// Copyright (C) 2021 Jussi Lind <jussi.lind@iki.fi>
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

#include "node_test.hpp"

#include "../../application/service_container.hpp"
#include "../../application/settings_proxy.hpp"
#include "../../common/test_mode.hpp"
#include "../../domain/shadow_effect_params.hpp"
#include "../../view/scene_items/graphics_factory.hpp"
#include "../../view/scene_items/layers.hpp"
#include "../../view/scene_items/node.hpp"
#include "../../view/scene_items/node_handle.hpp"

#include <QGraphicsScene>
#include <QGraphicsSceneHoverEvent>
#include <QGraphicsView>
#include <QImage>
#include <QPainter>
#include <QTest>

#include <algorithm>
#include <cmath>

using SceneItems::Layers;
using SceneItems::Node;

NodeTest::NodeTest()
{
    TestMode::setEnabled(true);
}

void NodeTest::cleanup()
{
    if (Node::lastHoveredNode()) {
        Node::lastHoveredNode()->hideHandlesWithAnimation();
    }
    SC::instance().settingsProxy()->setRaiseNodeOnMouseHover(true);
}

void NodeTest::test_containsText()
{
    Node node;
    node.setText("Foobar");
    QVERIFY(node.containsText("Foobar"));
    QVERIFY(node.containsText("foobar"));
    QVERIFY(node.containsText("foo"));
    QVERIFY(node.containsText("bar"));
}

void NodeTest::test_bodyRect_shouldExcludeSelectionRing()
{
    const Node node;

    const auto bodyRect = node.bodyRect();
    const auto boundingRect = node.boundingRect();

    QVERIFY(boundingRect.contains(bodyRect));
    QVERIFY(boundingRect.width() > bodyRect.width());
    QVERIFY(boundingRect.height() > bodyRect.height());
    QCOMPARE(boundingRect.center(), bodyRect.center());
    QCOMPARE(node.shape().boundingRect(), bodyRect);
}

namespace {
QColor renderPixelAtSelectionRing(Node & node)
{
    QGraphicsScene scene;
    scene.setBackgroundBrush(Qt::white);
    scene.addItem(&node);
    const auto rect = node.boundingRect();
    QImage image { rect.size().toSize(), QImage::Format_ARGB32 };
    image.fill(Qt::white);
    {
        QPainter painter { &image };
        scene.render(&painter, QRectF { image.rect() }, rect);
    }
    // Painting adds the handles to the scene, but they are owned by the node
    for (auto && item : scene.items()) {
        scene.removeItem(item);
    }
    // The middle of the top edge of the ring
    return image.pixelColor(image.width() / 2, 1);
}
} // namespace

void NodeTest::test_paint_shouldDrawSelectionRingOnlyWhenSelected()
{
    Node node;
    node.setColor(Qt::white);
    node.setShadowEffect({ 0, 0, 0, QColor { 0, 0, 0, 0 }, QColor { 255, 0, 0 } });

    QCOMPARE(renderPixelAtSelectionRing(node), QColor { Qt::white });

    node.setSelected(true);
    const auto ringColor = renderPixelAtSelectionRing(node);
    QVERIFY2(ringColor.red() > 200 && ringColor.green() < 80 && ringColor.blue() < 80, qPrintable(ringColor.name()));
}

void NodeTest::test_handles_shouldBeOutsideNodeAtAllZoomLevels()
{
    for (const auto raiseOnHover : { false, true }) {
        SC::instance().settingsProxy()->setRaiseNodeOnMouseHover(raiseOnHover);

        for (auto && zoom : { 0.25, 0.5, 1.0, 2.0, 4.0 }) {
            QGraphicsScene scene;
            Node node;
            node.setAnimationDuration(20);
            node.setIndex(0);
            node.setText("Foo");
            scene.addItem(&node);
            QGraphicsView view { &scene };
            view.scale(zoom, zoom);
            view.resize(400, 300);
            view.show();

            QGraphicsSceneHoverEvent hoverEvent { QEvent::GraphicsSceneHoverEnter };
            scene.sendEvent(&node, &hoverEvent);
            QTRY_COMPARE_WITH_TIMEOUT(node.scale(), node.targetScale(), 1000);
            view.grab(); // Adds the handles to the scene

            std::vector<SceneItems::NodeHandle *> handles;
            for (auto && item : scene.items()) {
                if (const auto handle = dynamic_cast<SceneItems::NodeHandle *>(item); handle) {
                    handles.push_back(handle);
                }
            }
            QCOMPARE(handles.size(), size_t { 4 });

            const auto body = node.sceneBodyRect();
            for (auto && handle : handles) {
                // The handles have a constant size on the screen
                const auto radiusInScene = handle->radius() / zoom;
                const auto center = handle->pos();
                const auto dx = std::max({ body.left() - center.x(), 0.0, center.x() - body.right() });
                const auto dy = std::max({ body.top() - center.y(), 0.0, center.y() - body.bottom() });
                QVERIFY2(std::hypot(dx, dy) > radiusInScene, qPrintable(QString { "raise %1, zoom %2, role %3" }.arg(raiseOnHover).arg(zoom).arg(static_cast<int>(handle->role()))));
                // ..but close enough to be reachable
                QVERIFY(!node.pointBeyondHideHandlesDistance(center));
            }

            node.hideHandlesWithAnimation();
            for (auto && item : scene.items()) {
                scene.removeItem(item);
            }
        }
    }
}

void NodeTest::test_roundedRectShadow_shouldBeSolidInsideAndFadeOutside()
{
    const int blurRadius = 12;
    const QColor color { 0, 0, 0, 200 };

    const auto shadow = GraphicsFactory::createRoundedRectShadow({ 100, 50 }, 8, blurRadius, color);

    QCOMPARE(shadow.size(), (QSize { 100 + blurRadius * 2, 50 + blurRadius * 2 }));
    // Solid in the middle..
    QVERIFY(std::abs(shadow.pixelColor(shadow.width() / 2, shadow.height() / 2).alpha() - color.alpha()) <= 2);
    // ..half way at the edge of the rect..
    const auto edgeAlpha = shadow.pixelColor(shadow.width() / 2, blurRadius).alpha();
    QVERIFY2(edgeAlpha > color.alpha() / 4 && edgeAlpha < color.alpha() * 3 / 4, qPrintable(QString::number(edgeAlpha)));
    // ..and fades out completely
    QCOMPARE(shadow.pixelColor(0, 0).alpha(), 0);
    QCOMPARE(shadow.pixelColor(shadow.width() / 2, 0).alpha(), 0);
}

void NodeTest::test_hoverSwitchBetweenNodes_shouldLowerPreviousNode()
{
    SC::instance().settingsProxy()->setRaiseNodeOnMouseHover(true);

    QGraphicsScene scene;
    Node nodeA;
    Node nodeB;
    nodeA.setAnimationDuration(25);
    nodeB.setAnimationDuration(25);
    nodeA.setIndex(0);
    nodeB.setIndex(1);
    nodeA.setLocation({ 0, 0 });
    nodeB.setLocation({ 20, 0 });
    scene.addItem(&nodeA);
    scene.addItem(&nodeB);

    QGraphicsView view { &scene };
    view.resize(800, 600);
    view.show();

    QGraphicsSceneHoverEvent enterA { QEvent::GraphicsSceneHoverEnter };
    scene.sendEvent(&nodeA, &enterA);
    view.grab(); // Adds nodeA's handles to the scene
    QCOMPARE(Node::lastHoveredNode(), &nodeA);
    QVERIFY(nodeA.targetScale() > 1.0);
    QTRY_COMPARE_WITH_TIMEOUT(nodeA.scale(), nodeA.targetScale(), 1000);

    std::vector<SceneItems::NodeHandle *> handlesA;
    for (auto && item : scene.items()) {
        if (const auto handle = dynamic_cast<SceneItems::NodeHandle *>(item); handle && &handle->parentNode() == &nodeA) {
            handlesA.push_back(handle);
        }
    }
    QCOMPARE(handlesA.size(), size_t { 4 });

    QGraphicsSceneHoverEvent enterB { QEvent::GraphicsSceneHoverEnter };
    scene.sendEvent(&nodeB, &enterB);
    QCOMPARE(Node::lastHoveredNode(), &nodeB);
    QCOMPARE(nodeA.targetScale(), 1.0);
    QCOMPARE(nodeA.zValue(), static_cast<qreal>(Layers::Node));
    for (auto && handle : handlesA) {
        QCOMPARE(handle->zValue(), static_cast<qreal>(Layers::NodeHandle));
    }
    QTRY_COMPARE_WITH_TIMEOUT(nodeA.scale(), 1.0, 1000);

    nodeB.hideHandlesWithAnimation();
    QTRY_COMPARE_WITH_TIMEOUT(nodeB.scale(), 1.0, 1000);

    for (auto && item : scene.items()) {
        scene.removeItem(item);
    }
}

void NodeTest::test_rapidHoverAcrossNodeCluster_shouldLowerAllNodes()
{
    SC::instance().settingsProxy()->setRaiseNodeOnMouseHover(true);

    QGraphicsScene scene;
    std::vector<std::unique_ptr<Node>> nodes;
    for (int i = 0; i < 5; i++) {
        auto node = std::make_unique<Node>();
        node->setAnimationDuration(60);
        node->setIndex(i);
        node->setLocation({ static_cast<qreal>(i * 15), 0 });
        scene.addItem(node.get());
        nodes.push_back(std::move(node));
    }

    QGraphicsView view { &scene };
    view.resize(800, 600);
    view.show();

    for (auto && node : nodes) {
        QGraphicsSceneHoverEvent enterEvent { QEvent::GraphicsSceneHoverEnter };
        scene.sendEvent(node.get(), &enterEvent);
        QTest::qWait(5);
    }

    QCOMPARE(Node::lastHoveredNode(), nodes.back().get());
    nodes.back()->hideHandlesWithAnimation();
    QCOMPARE(Node::lastHoveredNode(), nullptr);

    for (auto && node : nodes) {
        QCOMPARE(node->targetScale(), 1.0);
        QCOMPARE(node->zValue(), static_cast<qreal>(Layers::Node));
        QTRY_COMPARE_WITH_TIMEOUT(node->scale(), 1.0, 1000);
    }

    for (auto && item : scene.items()) {
        scene.removeItem(item);
    }
}

void NodeTest::test_hideHandlesWithAnimation_shouldClearLastHoveredNodeAndLowerEvenIfSettingDisabled()
{
    SC::instance().settingsProxy()->setRaiseNodeOnMouseHover(true);

    QGraphicsScene scene;
    Node node;
    node.setAnimationDuration(25);
    node.setIndex(0);
    scene.addItem(&node);

    QGraphicsView view { &scene };
    view.resize(800, 600);
    view.show();

    QGraphicsSceneHoverEvent enterEvent { QEvent::GraphicsSceneHoverEnter };
    scene.sendEvent(&node, &enterEvent);
    QCOMPARE(Node::lastHoveredNode(), &node);
    QTRY_COMPARE_WITH_TIMEOUT(node.scale(), node.targetScale(), 1000);

    SC::instance().settingsProxy()->setRaiseNodeOnMouseHover(false);
    node.hideHandlesWithAnimation();

    QCOMPARE(Node::lastHoveredNode(), nullptr);
    QCOMPARE(node.targetScale(), 1.0);
    QCOMPARE(node.zValue(), static_cast<qreal>(Layers::Node));
    QTRY_COMPARE_WITH_TIMEOUT(node.scale(), 1.0, 1000);

    for (auto && item : scene.items()) {
        scene.removeItem(item);
    }
}

void NodeTest::test_rehoverAlreadyRaisedZoomedOutNode_shouldPreserveTargetScale()
{
    SC::instance().settingsProxy()->setRaiseNodeOnMouseHover(true);

    QGraphicsScene scene;
    Node node;
    node.setAnimationDuration(25);
    node.setIndex(0);
    scene.addItem(&node);

    QGraphicsView view { &scene };
    view.scale(0.2, 0.2);
    view.resize(1000, 800);
    view.show();

    QGraphicsSceneHoverEvent enter1 { QEvent::GraphicsSceneHoverEnter };
    scene.sendEvent(&node, &enter1);
    const auto raisedTargetScale = node.targetScale();
    QVERIFY(raisedTargetScale > 1.2);
    QTRY_COMPARE_WITH_TIMEOUT(node.scale(), raisedTargetScale, 1000);

    QGraphicsSceneHoverEvent enter2 { QEvent::GraphicsSceneHoverEnter };
    scene.sendEvent(&node, &enter2);
    QCOMPARE(node.targetScale(), raisedTargetScale);

    node.hideHandlesWithAnimation();
    for (auto && item : scene.items()) {
        scene.removeItem(item);
    }
}

void NodeTest::test_bodyRectAndSceneBodyRect_shouldNotDoubleScaleWhenRaised()
{
    SC::instance().settingsProxy()->setRaiseNodeOnMouseHover(true);

    QGraphicsScene scene;
    Node node;
    node.setAnimationDuration(25);
    node.setIndex(0);
    scene.addItem(&node);

    QGraphicsView view { &scene };
    view.scale(0.2, 0.2);
    view.resize(1000, 800);
    view.show();

    const auto baseSize = node.size();
    QCOMPARE(node.bodyRect().size(), baseSize);

    QGraphicsSceneHoverEvent enterEvent { QEvent::GraphicsSceneHoverEnter };
    scene.sendEvent(&node, &enterEvent);
    QTRY_COMPARE_WITH_TIMEOUT(node.scale(), node.targetScale(), 1000);

    QCOMPARE(node.bodyRect().size(), baseSize);
    QVERIFY(std::abs(node.sceneBodyRect().width() - baseSize.width() * node.scale()) < 1e-6);
    QVERIFY(std::abs(node.sceneBodyRect().height() - baseSize.height() * node.scale()) < 1e-6);

    node.hideHandlesWithAnimation();
    for (auto && item : scene.items()) {
        scene.removeItem(item);
    }
}

void NodeTest::test_removeFromSceneWithAnimation_shouldClearLastHoveredNodeAndFinishRemoval()
{
    SC::instance().settingsProxy()->setRaiseNodeOnMouseHover(true);

    QGraphicsScene scene;
    Node node;
    node.setAnimationDuration(25);
    node.setIndex(0);
    scene.addItem(&node);

    QGraphicsView view { &scene };
    view.resize(800, 600);
    view.show();

    QGraphicsSceneHoverEvent enterEvent { QEvent::GraphicsSceneHoverEnter };
    scene.sendEvent(&node, &enterEvent);
    QCOMPARE(Node::lastHoveredNode(), &node);
    QTRY_COMPARE_WITH_TIMEOUT(node.scale(), node.targetScale(), 1000);

    node.removeFromSceneWithAnimation();
    QCOMPARE(Node::lastHoveredNode(), nullptr);
    QTRY_VERIFY_WITH_TIMEOUT(node.scene() == nullptr, 1000);
    QCOMPARE(node.scale(), 0.0);

    for (auto && item : scene.items()) {
        scene.removeItem(item);
    }
}

void NodeTest::test_hoverOnDummyNode_shouldNotRaiseOrClaimLastHovered()
{
    SC::instance().settingsProxy()->setRaiseNodeOnMouseHover(true);

    QGraphicsScene scene;
    Node validNode;
    Node dummyNode;
    validNode.setAnimationDuration(25);
    dummyNode.setAnimationDuration(25);
    validNode.setIndex(0);
    dummyNode.setIndex(-1);
    scene.addItem(&validNode);
    scene.addItem(&dummyNode);

    QGraphicsView view { &scene };
    view.resize(800, 600);
    view.show();

    QGraphicsSceneHoverEvent enterValid { QEvent::GraphicsSceneHoverEnter };
    scene.sendEvent(&validNode, &enterValid);
    QCOMPARE(Node::lastHoveredNode(), &validNode);

    QGraphicsSceneHoverEvent enterDummy { QEvent::GraphicsSceneHoverEnter };
    scene.sendEvent(&dummyNode, &enterDummy);
    QCOMPARE(Node::lastHoveredNode(), &validNode);
    QCOMPARE(dummyNode.targetScale(), 1.0);
    QCOMPARE(dummyNode.scale(), 1.0);

    validNode.hideHandlesWithAnimation();
    for (auto && item : scene.items()) {
        scene.removeItem(item);
    }
}

QTEST_MAIN(NodeTest)
