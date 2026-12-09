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

#include "scene_item_base_test.hpp"

#include "../../view/scene_items/scene_item_base.hpp"

#include <QTest>

namespace {

class TestSceneItem : public SceneItems::SceneItemBase
{
public:
    QRectF boundingRect() const override
    {
        return { -10, -10, 20, 20 };
    }

    void paint(QPainter *, const QStyleOptionGraphicsItem *, QWidget *) override
    {
    }

    void removeFromScene() override
    {
        m_removeFromSceneCount++;
    }

    int removeFromSceneCount() const
    {
        return m_removeFromSceneCount;
    }

private:
    int m_removeFromSceneCount = 0;
};

} // namespace

void SceneItemBaseTest::test_raiseAndLower_shouldAnimateToTargetAndBackToOne()
{
    TestSceneItem item;
    item.setAnimationDuration(25);

    item.raiseWithAnimation(1.5);
    QCOMPARE(item.targetScale(), 1.5);
    QTRY_COMPARE_WITH_TIMEOUT(item.scale(), 1.5, 1000);

    item.lowerWithAnimation();
    QCOMPARE(item.targetScale(), 1.0);
    QTRY_COMPARE_WITH_TIMEOUT(item.scale(), 1.0, 1000);
}

void SceneItemBaseTest::test_repeatedLowerWithAnimation_shouldNotStarveShrink()
{
    TestSceneItem item;
    item.setAnimationDuration(60);

    item.raiseWithAnimation(1.5);
    QTRY_COMPARE_WITH_TIMEOUT(item.scale(), 1.5, 1000);

    item.lowerWithAnimation();
    QCOMPARE(item.targetScale(), 1.0);

    for (int i = 0; i < 15; i++) {
        QTest::qWait(5);
        item.lowerWithAnimation();
    }

    QTRY_COMPARE_WITH_TIMEOUT(item.scale(), 1.0, 1000);
}

void SceneItemBaseTest::test_repeatedRaiseWithAnimation_shouldNotRestartForSameTarget()
{
    TestSceneItem item;
    item.setAnimationDuration(60);

    item.raiseWithAnimation(1.5);
    for (int i = 0; i < 15; i++) {
        QTest::qWait(5);
        item.raiseWithAnimation(1.5);
    }
    QTRY_COMPARE_WITH_TIMEOUT(item.scale(), 1.5, 1000);

    item.raiseWithAnimation(2.0);
    QCOMPARE(item.targetScale(), 2.0);
    QTRY_COMPARE_WITH_TIMEOUT(item.scale(), 2.0, 1000);
}

void SceneItemBaseTest::test_interruptRaiseWithLower_andLowerWithRaise()
{
    TestSceneItem item;
    item.setAnimationDuration(80);

    item.raiseWithAnimation(2.0);
    QTest::qWait(20);
    item.lowerWithAnimation();
    QCOMPARE(item.targetScale(), 1.0);
    QTRY_COMPARE_WITH_TIMEOUT(item.scale(), 1.0, 1000);

    item.raiseWithAnimation(2.0);
    QTRY_COMPARE_WITH_TIMEOUT(item.scale(), 2.0, 1000);

    item.lowerWithAnimation();
    QTest::qWait(20);
    item.raiseWithAnimation(1.75);
    QCOMPARE(item.targetScale(), 1.75);
    QTRY_COMPARE_WITH_TIMEOUT(item.scale(), 1.75, 1000);
}

void SceneItemBaseTest::test_removeFromSceneWithAnimation_shouldNotBeInterruptedAndCallsRemoveOnce()
{
    TestSceneItem item;
    item.setAnimationDuration(40);

    item.raiseWithAnimation(1.5);
    QTRY_COMPARE_WITH_TIMEOUT(item.scale(), 1.5, 1000);

    item.removeFromSceneWithAnimation();
    QTest::qWait(10);
    item.lowerWithAnimation();
    item.raiseWithAnimation(1.8);
    item.removeFromSceneWithAnimation();

    QTRY_COMPARE_WITH_TIMEOUT(item.removeFromSceneCount(), 1, 1000);
    QCOMPARE(item.scale(), 0.0);
    QCOMPARE(item.targetScale(), 0.0);
}

void SceneItemBaseTest::test_appearAndDisappearWithAnimation()
{
    TestSceneItem item;
    item.setAnimationDuration(60);
    item.setAnimationOpacity(0.8);

    item.appearWithAnimation();
    QTRY_COMPARE_WITH_TIMEOUT(item.scale(), 1.0, 1000);
    QTRY_COMPARE_WITH_TIMEOUT(item.opacity(), 0.8, 1000);

    item.disappearWithAnimation();
    QTest::qWait(20);
    item.appearWithAnimation();
    QTRY_COMPARE_WITH_TIMEOUT(item.scale(), 1.0, 1000);
    QTRY_COMPARE_WITH_TIMEOUT(item.opacity(), 0.8, 1000);

    item.disappearWithAnimation();
    QTRY_COMPARE_WITH_TIMEOUT(item.scale(), 0.0, 1000);
    QTRY_COMPARE_WITH_TIMEOUT(item.opacity(), 0.0, 1000);
}

QTEST_MAIN(SceneItemBaseTest)
