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

#ifndef NODE_TEST_HPP
#define NODE_TEST_HPP

#include "../unit_test_base.hpp"

class NodeTest : public UnitTestBase
{
    Q_OBJECT

public:
    NodeTest();

private slots:

    void cleanup();

    void test_containsText();

    void test_bodyRect_shouldExcludeSelectionRing();

    void test_paint_shouldDrawSelectionRingOnlyWhenSelected();

    void test_handles_shouldBeOutsideNodeAtAllZoomLevels();

    void test_roundedRectShadow_shouldBeSolidInsideAndFadeOutside();

    void test_hoverSwitchBetweenNodes_shouldLowerPreviousNode();

    void test_rapidHoverAcrossNodeCluster_shouldLowerAllNodes();

    void test_hideHandlesWithAnimation_shouldClearLastHoveredNodeAndLowerEvenIfSettingDisabled();

    void test_rehoverAlreadyRaisedZoomedOutNode_shouldPreserveTargetScale();

    void test_bodyRectAndSceneBodyRect_shouldNotDoubleScaleWhenRaised();

    void test_removeFromSceneWithAnimation_shouldClearLastHoveredNodeAndFinishRemoval();

    void test_hoverOnDummyNode_shouldNotRaiseOrClaimLastHovered();
};

#endif // NODE_TEST_HPP
