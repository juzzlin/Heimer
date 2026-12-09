// This file is part of Heimer.
// Copyright (C) 2026 Jussi Lind <jussi.lind@iki.fi>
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

#include "editor_view_test.hpp"

#include "../../application/application_service.hpp"
#include "../../application/service_container.hpp"
#include "../../application/settings_proxy.hpp"
#include "../../domain/graph.hpp"
#include "../../domain/mind_map_data.hpp"
#include "../../view/editor_view.hpp"
#include "../../view/main_window.hpp"
#include "../../view/node_action.hpp"
#include "../../view/scene_items/node.hpp"

#include <QApplication>
#include <QClipboard>
#include <QCoreApplication>
#include <QEvent>
#include <QMouseEvent>
#include <QTest>

namespace {

void sendMouseMove(EditorView & view, QPointF scenePos)
{
    const auto viewPos = view.mapFromScene(scenePos);
    QMouseEvent moveEvent { QEvent::MouseMove, QPointF { viewPos }, QPointF { view.viewport()->mapToGlobal(viewPos) }, Qt::NoButton, Qt::NoButton, Qt::NoModifier };
    QCoreApplication::sendEvent(view.viewport(), &moveEvent);
}

void setShortAnimationDuration(const ApplicationService & appService, int durationMs)
{
    for (auto && node : appService.mindMapData()->graph().getNodes()) {
        node->setAnimationDuration(durationMs);
    }
}

} // namespace

void EditorViewTest::initTestCase()
{
    m_mainWindow = std::make_shared<MainWindow>();
    SC::instance().setMainWindow(m_mainWindow);

    m_editorView = new EditorView;
    m_editorView->setParent(m_mainWindow.get());
    SC::instance().applicationService()->setEditorView(*m_editorView);

    m_mainWindow->initialize();
    m_mainWindow->resize(800, 600);
    m_mainWindow->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_mainWindow.get()));
}

void EditorViewTest::init()
{
    QApplication::clipboard()->clear();
    SC::instance().settingsProxy()->setRaiseNodeOnMouseHover(true);

    const auto appService = SC::instance().applicationService();
    appService->initializeNewMindMap();
    QCoreApplication::processEvents();
    setShortAnimationDuration(*appService, 25);
}

void EditorViewTest::cleanup()
{
    if (SceneItems::Node::lastHoveredNode()) {
        SceneItems::Node::lastHoveredNode()->hideHandlesWithAnimation();
    }
    QApplication::clipboard()->clear();
}

void EditorViewTest::test_continuousMouseMoveAfterLeavingNode_shouldNotStarveShrinkAnimation()
{
    const auto appService = SC::instance().applicationService();
    const auto node = appService->getNodeByIndex(0);
    QVERIFY(node);
    node->setAnimationDuration(60);

    sendMouseMove(*m_editorView, node->pos());
    QCOMPARE(SceneItems::Node::lastHoveredNode(), node.get());
    QVERIFY(node->targetScale() > 1.0);
    QTRY_COMPARE_WITH_TIMEOUT(node->scale(), node->targetScale(), 1000);

    const auto outsidePos = node->pos() + QPointF { node->bodyRect().width() + 200, 0 };
    for (int i = 0; i < 15; i++) {
        sendMouseMove(*m_editorView, outsidePos + QPointF { static_cast<qreal>(i * 2), 0 });
        QTest::qWait(5);
    }

    QCOMPARE(SceneItems::Node::lastHoveredNode(), nullptr);
    QCOMPARE(node->targetScale(), 1.0);
    QTRY_COMPARE_WITH_TIMEOUT(node->scale(), 1.0, 1000);
}

void EditorViewTest::test_leaveEvent_shouldLowerLastHoveredNode()
{
    const auto appService = SC::instance().applicationService();
    const auto node = appService->getNodeByIndex(0);
    QVERIFY(node);

    sendMouseMove(*m_editorView, node->pos());
    QCOMPARE(SceneItems::Node::lastHoveredNode(), node.get());
    QVERIFY(node->targetScale() > 1.0);
    QTRY_COMPARE_WITH_TIMEOUT(node->scale(), node->targetScale(), 1000);

    QEvent leaveEvent { QEvent::Leave };
    QCoreApplication::sendEvent(m_editorView, &leaveEvent);

    QCOMPARE(SceneItems::Node::lastHoveredNode(), nullptr);
    QCOMPARE(node->targetScale(), 1.0);
    QTRY_COMPARE_WITH_TIMEOUT(node->scale(), 1.0, 1000);
}

void EditorViewTest::test_pasteClusterAndSweepMouse_shouldNotLeaveAnyNodeStuckRaised()
{
    const auto appService = SC::instance().applicationService();
    const auto rootNode = appService->getNodeByIndex(0);
    QVERIFY(rootNode);

    const auto node1 = appService->createAndAddNode(rootNode->index(), { rootNode->bodyRect().width() + 20, 0 });
    const auto node2 = appService->createAndAddNode(rootNode->index(), { 0, rootNode->bodyRect().height() + 20 });
    QVERIFY(node1);
    QVERIFY(node2);
    setShortAnimationDuration(*appService, 40);

    appService->addNodeToSelectionGroup(*rootNode);
    appService->addNodeToSelectionGroup(*node1);
    appService->addNodeToSelectionGroup(*node2);
    appService->performNodeAction({ NodeAction::Type::Copy });
    QApplication::clipboard()->clear();

    // Hover a node while pasting a cluster around a nearby target point
    sendMouseMove(*m_editorView, rootNode->pos());
    QCOMPARE(SceneItems::Node::lastHoveredNode(), rootNode.get());
    QTRY_COMPARE_WITH_TIMEOUT(rootNode->scale(), rootNode->targetScale(), 1000);

    const QPointF pasteCenter { 200, 150 };
    sendMouseMove(*m_editorView, pasteCenter);
    appService->performNodeAction({ NodeAction::Type::Paste });
    setShortAnimationDuration(*appService, 40);

    const auto allNodes = appService->mindMapData()->graph().getNodes();
    QCOMPARE(allNodes.size(), size_t { 6 });

    // Rapidly sweep across every node in the cluster without waiting for animations
    for (auto && node : allNodes) {
        sendMouseMove(*m_editorView, node->pos());
        QTest::qWait(5);
    }

    // Move away into the background well outside hideHandlesDistance
    sendMouseMove(*m_editorView, { -1000, -1000 });
    QCOMPARE(SceneItems::Node::lastHoveredNode(), nullptr);

    for (auto && node : allNodes) {
        QCOMPARE(node->targetScale(), 1.0);
        QTRY_COMPARE_WITH_TIMEOUT(node->scale(), 1.0, 1000);
    }
}

QTEST_MAIN(EditorViewTest)
