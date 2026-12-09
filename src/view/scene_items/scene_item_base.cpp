// This file is part of Heimer.
// Copyright (C) 2023 Jussi Lind <jussi.lind@iki.fi>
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

#include "scene_item_base.hpp"
#include "application/language_service.hpp"
#include "application/service_container.hpp"

namespace SceneItems {

SceneItemBase::SceneItemBase()
  : m_opacityAnimation { this, "opacity" }
  , m_scaleAnimation { this, "scale" }
{
    connect(ServiceContainer::instance().languageService().get(), &LanguageService::activeLanguageChanged, this, &SceneItemBase::retranslate);
}

void SceneItemBase::appearWithAnimation()
{
    if (m_removingFromScene) {
        return;
    }

    const auto startScale = m_scaleAnimation.state() == QAbstractAnimation::Running ? scale() : 0.0;
    const auto startOpacity = m_opacityAnimation.state() == QAbstractAnimation::Running ? opacity() : 0.0;

    m_targetScale = 1.0;
    m_scaleAnimation.stop();
    m_scaleAnimation.setDuration(m_animationDuration);
    m_scaleAnimation.setStartValue(startScale);
    m_scaleAnimation.setEndValue(m_targetScale);
    m_scaleAnimation.start();

    m_opacityAnimation.stop();
    m_opacityAnimation.setDuration(m_animationDuration);
    m_opacityAnimation.setStartValue(startOpacity);
    m_opacityAnimation.setEndValue(m_animationOpacity);
    m_opacityAnimation.start();
}

void SceneItemBase::disappearWithAnimation()
{
    if (m_removingFromScene) {
        return;
    }

    m_targetScale = 0.0;
    m_scaleAnimation.stop();
    m_scaleAnimation.setDuration(m_animationDuration);
    m_scaleAnimation.setStartValue(scale());
    m_scaleAnimation.setEndValue(m_targetScale);
    m_scaleAnimation.start();

    m_opacityAnimation.stop();
    m_opacityAnimation.setDuration(m_animationDuration);
    m_opacityAnimation.setStartValue(opacity());
    m_opacityAnimation.setEndValue(0.0);
    m_opacityAnimation.start();
}

void SceneItemBase::removeFromScene()
{
}

void SceneItemBase::removeFromSceneWithAnimation()
{
    if (m_removingFromScene) {
        return;
    }

    m_removingFromScene = true;
    m_targetScale = 0.0;

    m_scaleAnimation.stop();
    connect(&m_scaleAnimation, &QPropertyAnimation::finished, this, &SceneItemBase::removeFromScene, Qt::SingleShotConnection);

    m_scaleAnimation.setDuration(m_animationDuration);
    m_scaleAnimation.setStartValue(scale());
    m_scaleAnimation.setEndValue(m_targetScale);
    m_scaleAnimation.start();
}

void SceneItemBase::startScaleAnimation(qreal targetScale)
{
    if (m_removingFromScene) {
        return;
    }

    if (qFuzzyCompare(m_targetScale, targetScale) && (m_scaleAnimation.state() == QAbstractAnimation::Running || qFuzzyCompare(scale(), targetScale))) {
        return;
    }

    m_targetScale = targetScale;
    m_scaleAnimation.stop();
    m_scaleAnimation.setDuration(m_animationDuration);
    m_scaleAnimation.setStartValue(scale());
    m_scaleAnimation.setEndValue(m_targetScale);
    m_scaleAnimation.start();
}

void SceneItemBase::raiseWithAnimation(double targetScale)
{
    startScaleAnimation(targetScale);
}

void SceneItemBase::lowerWithAnimation()
{
    startScaleAnimation(1.0);
}

bool SceneItemBase::isRemovingFromScene() const
{
    return m_removingFromScene;
}

void SceneItemBase::enableShadowEffect(bool)
{
}

void SceneItemBase::setAnimationDuration(int durationMs)
{
    m_animationDuration = durationMs;
}

void SceneItemBase::setAnimationOpacity(qreal animationOpacity)
{
    m_animationOpacity = animationOpacity;
}

void SceneItemBase::setAnimationEasingCurve(const QEasingCurve & easingCurve)
{
    m_opacityAnimation.setEasingCurve(easingCurve);
    m_scaleAnimation.setEasingCurve(easingCurve);
}

qreal SceneItemBase::targetScale() const
{
    return m_targetScale;
}

void SceneItemBase::retranslate()
{
}

SceneItemBase::~SceneItemBase() = default;

} // namespace SceneItems
