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

#ifndef EDITOR_VIEW_TEST_HPP
#define EDITOR_VIEW_TEST_HPP

#include "../unit_test_base.hpp"

#include "../../common/types.hpp"

class EditorView;

class EditorViewTest : public UnitTestBase
{
    Q_OBJECT

public:
    EditorViewTest() = default;

private slots:
    void initTestCase();

    void init();

    void cleanup();

    void test_continuousMouseMoveAfterLeavingNode_shouldNotStarveShrinkAnimation();

    void test_leaveEvent_shouldLowerLastHoveredNode();

    void test_pasteClusterAndSweepMouse_shouldNotLeaveAnyNodeStuckRaised();

private:
    MainWindowS m_mainWindow;

    EditorView * m_editorView = nullptr;
};

#endif // EDITOR_VIEW_TEST_HPP
