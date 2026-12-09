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

#include "tool_bar_test.hpp"

#include "../../common/constants.hpp"
#include "../../common/test_mode.hpp"
#include "../../infra/settings.hpp"
#include "../../view/menus/tool_bar.hpp"
#include "../../view/widgets/font_button.hpp"
#include "../test_settings.hpp"

#include <QCheckBox>
#include <QCoreApplication>
#include <QDoubleSpinBox>
#include <QEvent>
#include <QFont>
#include <QLabel>
#include <QLineEdit>
#include <QSettings>
#include <QSignalSpy>
#include <QSpinBox>
#include <QTest>
#include <QTranslator>

namespace {

QCheckBox * findCheckBox(Menus::ToolBar & toolBar, QString text)
{
    for (auto && checkBox : toolBar.findChildren<QCheckBox *>()) {
        if (checkBox->text() == text) {
            return checkBox;
        }
    }
    return nullptr;
}

QCheckBox * showGridCheckBox(Menus::ToolBar & toolBar)
{
    return findCheckBox(toolBar, "Show grid");
}

QCheckBox * autoSnapCheckBox(Menus::ToolBar & toolBar)
{
    return findCheckBox(toolBar, "Auto snap");
}

QCheckBox * copyOnDragCheckBox(Menus::ToolBar & toolBar)
{
    return findCheckBox(toolBar, "Copy on drag");
}

QLabel * findLabel(Menus::ToolBar & toolBar, const QString & text)
{
    for (auto && label : toolBar.findChildren<QLabel *>()) {
        if (label->text() == text) {
            return label;
        }
    }
    return nullptr;
}

template<typename T>
T * findLabeledWidget(Menus::ToolBar & toolBar, const QString & labelText)
{
    if (const auto label = findLabel(toolBar, labelText); label && label->parentWidget()) {
        return label->parentWidget()->findChild<T *>();
    }
    return nullptr;
}

void changeLanguage(Menus::ToolBar & toolBar)
{
    QEvent event { QEvent::LanguageChange };
    QCoreApplication::sendEvent(&toolBar, &event);
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
}

struct TranslatorGuard
{
    explicit TranslatorGuard(QTranslator & translator)
      : m_translator { translator }
    {
    }

    ~TranslatorGuard()
    {
        QCoreApplication::removeTranslator(&m_translator);
        QCoreApplication::processEvents();
    }

    QTranslator & m_translator;
};

} // namespace

void ToolBarTest::initTestCase()
{
    TestMode::setEnabled(true);

    // The translations are in a resource of the static library, which is not
    // automatically linked into the test as nothing refers to it.
    Q_INIT_RESOURCE(translations);

    // Never touch the real user settings
    TestSettings::isolate();
}

void ToolBarTest::init()
{
    m_waitForAsyncTimers = false;
    QSettings {}.clear();
}

void ToolBarTest::cleanup()
{
    if (m_waitForAsyncTimers) {
        // Flush delayed settings writes (e.g. Settings::Custom::saveGridSize) before clearing QSettings
        QTest::qWait(static_cast<int>(Constants::View::tooQuickActionDelay().count()) + 50);
    }
    QSettings {}.clear();
}

void ToolBarTest::cleanupTestCase()
{
    QSettings {}.clear();
}

void ToolBarTest::test_showGrid_checkingShouldEmitCheckedAndSaveState()
{
    Menus::ToolBar toolBar;
    const auto checkBox = showGridCheckBox(toolBar);
    QVERIFY(checkBox);
    QSignalSpy spy { &toolBar, &Menus::ToolBar::gridVisibleChanged };

    checkBox->setChecked(true);

    QCOMPARE(spy.size(), 1);
    QCOMPARE(spy.at(0).at(0).toInt(), static_cast<int>(Qt::Checked));
    QCOMPARE(Settings::Custom::loadGridVisibleState(), Qt::Checked);
}

void ToolBarTest::test_showGrid_uncheckingShouldEmitUncheckedAndSaveState()
{
    Menus::ToolBar toolBar;
    const auto checkBox = showGridCheckBox(toolBar);
    QVERIFY(checkBox);
    checkBox->setChecked(true);
    QSignalSpy spy { &toolBar, &Menus::ToolBar::gridVisibleChanged };

    checkBox->setChecked(false);

    QCOMPARE(spy.size(), 1);
    QCOMPARE(spy.at(0).at(0).toInt(), static_cast<int>(Qt::Unchecked));
    QCOMPARE(Settings::Custom::loadGridVisibleState(), Qt::Unchecked);
}

void ToolBarTest::test_autoSnap_togglingShouldSaveState()
{
    Menus::ToolBar toolBar;
    const auto checkBox = autoSnapCheckBox(toolBar);
    QVERIFY(checkBox);

    checkBox->setChecked(true);
    QCOMPARE(Settings::Custom::loadAutoSnapState(), Qt::Checked);
    QVERIFY(toolBar.autoSnapEnabled());

    checkBox->setChecked(false);
    QCOMPARE(Settings::Custom::loadAutoSnapState(), Qt::Unchecked);
    QVERIFY(!toolBar.autoSnapEnabled());
}

void ToolBarTest::test_loadSettings_shouldRestoreCheckBoxStates()
{
    Settings::Custom::saveAutoSnapState(Qt::Checked);
    Settings::Custom::saveGridVisibleState(Qt::Checked);

    Menus::ToolBar toolBar;
    toolBar.loadSettings();

    QCOMPARE(autoSnapCheckBox(toolBar)->checkState(), Qt::Checked);
    QCOMPARE(showGridCheckBox(toolBar)->checkState(), Qt::Checked);
}

void ToolBarTest::test_loadSettings_shouldEmitGridVisibleChangedWhenGridIsVisible()
{
    // The editor view gets the initial grid visibility via this signal
    Settings::Custom::saveGridVisibleState(Qt::Checked);

    Menus::ToolBar toolBar;
    QSignalSpy spy { &toolBar, &Menus::ToolBar::gridVisibleChanged };
    toolBar.loadSettings();

    QCOMPARE(spy.size(), 1);
    QCOMPARE(spy.at(0).at(0).toInt(), static_cast<int>(Qt::Checked));
}

void ToolBarTest::test_loadSettings_shouldRestoreGridSizeAndEmitGridSizeChanged()
{
    m_waitForAsyncTimers = true;

    QSettings settings;
    settings.beginGroup("MainWindow");
    settings.setValue("gridSize", 5);
    settings.endGroup();

    Menus::ToolBar toolBar;
    const auto gridSizeSpinBox = findLabeledWidget<QSpinBox>(toolBar, "Grid size:");
    QVERIFY(gridSizeSpinBox);
    QSignalSpy spy { &toolBar, &Menus::ToolBar::gridSizeChanged };

    toolBar.loadSettings();

    QCOMPARE(gridSizeSpinBox->value(), 5);
    QCOMPARE(spy.size(), 1);
    QCOMPARE(spy.at(0).at(0).toInt(), 5);
}

void ToolBarTest::test_retranslate_shouldPreserveWidgetStatesAndNotEmitSignals()
{
    m_waitForAsyncTimers = true;

    Menus::ToolBar toolBar;

    const auto arrowSizeSpinBox = findLabeledWidget<QDoubleSpinBox>(toolBar, "Arrow size:");
    const auto edgeWidthSpinBox = findLabeledWidget<QDoubleSpinBox>(toolBar, "Edge width:");
    const auto textSizeSpinBox = findLabeledWidget<QSpinBox>(toolBar, "Text size:");
    const auto cornerRadiusSpinBox = findLabeledWidget<QSpinBox>(toolBar, "Corner radius:");
    const auto gridSizeSpinBox = findLabeledWidget<QSpinBox>(toolBar, "Grid size:");
    const auto searchLineEdit = findLabeledWidget<QLineEdit>(toolBar, "Search:");
    const auto fontButton = toolBar.findChild<Widgets::FontButton *>();
    const auto showGrid = showGridCheckBox(toolBar);
    const auto autoSnap = autoSnapCheckBox(toolBar);
    const auto copyOnDrag = copyOnDragCheckBox(toolBar);

    QVERIFY(arrowSizeSpinBox);
    QVERIFY(edgeWidthSpinBox);
    QVERIFY(textSizeSpinBox);
    QVERIFY(cornerRadiusSpinBox);
    QVERIFY(gridSizeSpinBox);
    QVERIFY(searchLineEdit);
    QVERIFY(fontButton);
    QVERIFY(showGrid);
    QVERIFY(autoSnap);
    QVERIFY(copyOnDrag);

    arrowSizeSpinBox->setValue(12.5);
    edgeWidthSpinBox->setValue(3.5);
    textSizeSpinBox->setValue(18);
    cornerRadiusSpinBox->setValue(7);
    gridSizeSpinBox->setValue(5);
    searchLineEdit->setText("test");
    const QFont customFont { "Serif", 14 };
    toolBar.changeFont(customFont);
    showGrid->setChecked(true);
    autoSnap->setChecked(true);
    copyOnDrag->setChecked(true);

    QSignalSpy arrowSizeSpy { &toolBar, &Menus::ToolBar::arrowSizeChanged };
    QSignalSpy edgeWidthSpy { &toolBar, &Menus::ToolBar::edgeWidthChanged };
    QSignalSpy textSizeSpy { &toolBar, &Menus::ToolBar::textSizeChanged };
    QSignalSpy cornerRadiusSpy { &toolBar, &Menus::ToolBar::cornerRadiusChanged };
    QSignalSpy gridSizeSpy { &toolBar, &Menus::ToolBar::gridSizeChanged };
    QSignalSpy gridVisibleSpy { &toolBar, &Menus::ToolBar::gridVisibleChanged };
    QSignalSpy fontSpy { &toolBar, &Menus::ToolBar::fontChanged };
    QSignalSpy searchTextSpy { &toolBar, &Menus::ToolBar::searchTextChanged };

    changeLanguage(toolBar);

    QCOMPARE(arrowSizeSpinBox->value(), 12.5);
    QCOMPARE(edgeWidthSpinBox->value(), 3.5);
    QCOMPARE(textSizeSpinBox->value(), 18);
    QCOMPARE(cornerRadiusSpinBox->value(), 7);
    QCOMPARE(gridSizeSpinBox->value(), 5);
    QCOMPARE(searchLineEdit->text(), QString { "test" });
    QCOMPARE(fontButton->font().family(), customFont.family());
    QCOMPARE(showGrid->checkState(), Qt::Checked);
    QCOMPARE(autoSnap->checkState(), Qt::Checked);
    QCOMPARE(copyOnDrag->checkState(), Qt::Checked);
    QVERIFY(toolBar.autoSnapEnabled());
    QVERIFY(toolBar.copyOnDragEnabled());

    QCOMPARE(arrowSizeSpy.size(), 0);
    QCOMPARE(edgeWidthSpy.size(), 0);
    QCOMPARE(textSizeSpy.size(), 0);
    QCOMPARE(cornerRadiusSpy.size(), 0);
    QCOMPARE(gridSizeSpy.size(), 0);
    QCOMPARE(gridVisibleSpy.size(), 0);
    QCOMPARE(fontSpy.size(), 0);
    QCOMPARE(searchTextSpy.size(), 0);
}

void ToolBarTest::test_retranslate_shouldNotLeakObjects()
{
    Menus::ToolBar toolBar;
    const auto objectCount = toolBar.findChildren<QObject *>().size();

    for (int i = 0; i < 3; i++) {
        changeLanguage(toolBar);
        QCOMPARE(toolBar.findChildren<QObject *>().size(), objectCount);
    }
}

void ToolBarTest::test_retranslate_bootWithTranslatorInstalled_shouldKeepLoadedGridSizeAndUpdateTranslations()
{
    m_waitForAsyncTimers = true;

    QSettings settings;
    settings.beginGroup("MainWindow");
    settings.setValue("gridSize", 5);
    settings.setValue("gridVisibleState", Qt::Unchecked);
    settings.setValue("autoSnap", Qt::Checked);
    settings.endGroup();

    QTranslator translator;
    QVERIFY(translator.load(Constants::Application::translationsResourceBase() + "fi"));
    QCoreApplication::installTranslator(&translator);
    TranslatorGuard guard { translator };

    Menus::ToolBar toolBar;
    const auto gridSizeSpinBox = findLabeledWidget<QSpinBox>(toolBar, "Ruudukko:");
    QVERIFY(gridSizeSpinBox);

    toolBar.loadSettings();
    QCOMPARE(gridSizeSpinBox->value(), 5);

    // Deliver the deferred QEvent::LanguageChange queued by installTranslator()
    QCoreApplication::processEvents();

    QCOMPARE(gridSizeSpinBox->value(), 5);
    QCOMPARE(findLabeledWidget<QSpinBox>(toolBar, "Ruudukko:"), gridSizeSpinBox);
    QVERIFY(toolBar.autoSnapEnabled());

    const auto showGrid = findCheckBox(toolBar, "Näytä ruudukko");
    QVERIFY(showGrid);
    QCOMPARE(showGrid->checkState(), Qt::Unchecked);

    const auto autoSnap = findCheckBox(toolBar, "Automaattinen napsautus");
    QVERIFY(autoSnap);
    QCOMPARE(autoSnap->checkState(), Qt::Checked);

    const auto fontButton = toolBar.findChild<Widgets::FontButton *>();
    QVERIFY(fontButton);
    QCOMPARE(fontButton->text(), QString { "Kirjasintyyppi" } + Constants::Misc::threeDots());
}

QTEST_MAIN(ToolBarTest)
