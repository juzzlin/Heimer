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

#ifndef SCENE_ITEM_BASE_TEST_HPP
#define SCENE_ITEM_BASE_TEST_HPP

#include "../unit_test_base.hpp"

class SceneItemBaseTest : public UnitTestBase
{
    Q_OBJECT

public:
    SceneItemBaseTest() = default;

private slots:
    void test_raiseAndLower_shouldAnimateToTargetAndBackToOne();

    void test_repeatedLowerWithAnimation_shouldNotStarveShrink();

    void test_repeatedRaiseWithAnimation_shouldNotRestartForSameTarget();

    void test_interruptRaiseWithLower_andLowerWithRaise();

    void test_removeFromSceneWithAnimation_shouldNotBeInterruptedAndCallsRemoveOnce();

    void test_appearAndDisappearWithAnimation();
};

#endif // SCENE_ITEM_BASE_TEST_HPP
