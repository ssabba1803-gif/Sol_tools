#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QShortcut>
#include <QSplitter>
#include <QToolButton>

#include "ui/AiChatDrawer.h"
#include "ui/FolderSidebar.h"
#include "ui/MailListView.h"
#include "ui/MailPreview.h"
#include "ui/MainWindow.h"
#include "ui/SettingsDrawer.h"

void MainWindow::wireSignals() {
  connect(m_sidebarToggle, &QToolButton::clicked, this,
          [this]() { onSidebarToggled(!m_settings.sidebarOpen); });
  connect(m_search, &QLineEdit::textChanged, this,
          &MainWindow::onSearchChanged);
  connect(m_fromChip, &QPushButton::toggled, this, &MainWindow::onFromChip);
  connect(m_toChip, &QPushButton::toggled, this, &MainWindow::onToChip);
  connect(m_attachChip, &QPushButton::toggled, this,
          &MainWindow::onAttachChip);
  connect(m_unreadChip, &QPushButton::toggled, this,
          &MainWindow::onUnreadChip);
  connect(m_flaggedChip, &QPushButton::toggled, this,
          &MainWindow::onFlaggedChip);
  connect(m_aiBtn, &QToolButton::clicked, this,
          [this]() { showAiChat(!m_aiChat->isVisible()); });
  connect(m_settingsBtn, &QToolButton::clicked, this,
          [this]() { showDrawer(!m_drawer->isVisible()); });
  connect(m_minBtn, &QToolButton::clicked, this, &MainWindow::onWinMinimize);
  connect(m_maxBtn, &QToolButton::clicked, this, &MainWindow::onWinMaximize);
  connect(m_closeBtn, &QToolButton::clicked, this, &MainWindow::onWinClose);
  connect(m_modeDateBtn, &QPushButton::clicked, this,
          [this]() { setListMode(ListMode::ByDate); });
  connect(m_modeSenderBtn, &QPushButton::clicked, this,
          [this]() { setListMode(ListMode::BySender); });
  connect(m_modeAiBtn, &QPushButton::clicked, this,
          [this]() { setListMode(ListMode::ByPriority); });
  connect(m_cleanupBanner, &QPushButton::clicked, this,
          &MainWindow::onCleanupBanner);
  connect(m_sidebar, &FolderSidebar::keyActivated, this,
          &MainWindow::onSidebarActivated);
  connect(m_list, &MailListView::mailSelected, this,
          &MainWindow::onMailSelected);
  connect(m_list, &MailListView::mailActivated, this,
          &MainWindow::onMailActivated);
  connect(m_list, &MailListView::deleteRequested, this,
          &MainWindow::onDeleteRequested);
  connect(m_list, &MailListView::flagToggleRequested, this,
          &MainWindow::onFlagToggleRequested);
  connect(m_preview, &MailPreview::flagToggleRequested, this,
          &MainWindow::onFlagToggleRequested);
  m_list->setContextMenuPolicy(Qt::CustomContextMenu);
  connect(m_list, &QWidget::customContextMenuRequested, this,
          &MainWindow::onListContextMenu);
  // v1.4: "N통 선택됨" in the list header while several mails are selected.
  connect(m_list, &QListWidget::itemSelectionChanged, this, [this]() {
    const int n = m_list->selectedCount();
    m_countLabel->setText(
        n > 1 ? QStringLiteral("%1통 선택됨").arg(n) : m_countBase);
    updateAiChatContext();
  });
  auto* flagKey = new QShortcut(QKeySequence(QStringLiteral("Ctrl+G")), this);
  connect(flagKey, &QShortcut::activated, this,
          [this]() { toggleSelectedFlags(); });
  connect(m_preview, &MailPreview::attachmentsSaved, this,
          [this](int n, const QString& dir) {
            setStatus(QStringLiteral("첨부 %1개 저장 → %2").arg(n).arg(dir));
          });
  connect(m_preview, &MailPreview::showImagesRequested, this,
          &MainWindow::onShowImages);
  connect(m_splitter, &QSplitter::splitterMoved, this,
          [this](int, int) { saveSplitterState(); });
  connect(m_drawer, &SettingsDrawer::saveRequested, this,
          &MainWindow::onDrawerSave);
  connect(m_drawer, &SettingsDrawer::closeRequested, this,
          &MainWindow::onDrawerClose);
  connect(m_aiChat, &AiChatDrawer::questionAsked, this,
          &MainWindow::onAiChatAsked);
  connect(m_aiChat, &AiChatDrawer::actionConfirmed, this,
          &MainWindow::onAiChatAction);
  connect(m_aiChat, &AiChatDrawer::closeRequested, this,
          [this]() { showAiChat(false); });
  connect(m_drawer, &SettingsDrawer::testAccountRequested, this,
          [this](const AppSettings&) { onTestAccount(); });
  connect(m_drawer, &SettingsDrawer::testLlmRequested, this,
          &MainWindow::onTestLlm);
  connect(m_drawer, &SettingsDrawer::fetchModelsRequested, this,
          &MainWindow::onFetchModels);
  connect(m_drawer, &SettingsDrawer::chatTestRequested, this,
          &MainWindow::onChatTest);
  connect(m_drawer, &SettingsDrawer::backupNowRequested, this,
          &MainWindow::onBackupNow);
  connect(m_drawer, &SettingsDrawer::installScheduleRequested, this,
          &MainWindow::onInstallSchedule);
  connect(m_drawer, &SettingsDrawer::cleanupScanRequested, this,
          &MainWindow::onCleanupScan);
  connect(m_drawer, &SettingsDrawer::pstBackupRequested, this,
          &MainWindow::onPstBackup);
  connect(m_drawer, &SettingsDrawer::pstImportRequested, this,
          &MainWindow::onPstImport);
  connect(m_drawer, &SettingsDrawer::naverSyncRequested, this,
          &MainWindow::onNaverSync);
  connect(m_drawer, &SettingsDrawer::naverDisconnectRequested, this,
          &MainWindow::onNaverDisconnect);
  connect(m_drawer, &SettingsDrawer::naverRestoreRequested, this,
          &MainWindow::onNaverRestore);
  connect(&m_ai, &AiClient::modelsFetched, this, &MainWindow::onLlmModels);
  connect(&m_ai, &AiClient::modelsError, this, &MainWindow::onLlmModelsError);
  connect(&m_ai, &AiClient::testFinished, this,
          &MainWindow::onLlmTestFinished);
  connect(&m_ai, &AiClient::chatFinished, this, &MainWindow::onChatReply);
  connect(&m_ai, &AiClient::chatAssistFinished, this,
          &MainWindow::onAiChatReply);
  connect(&m_ai, &AiClient::searchParsed, this,
          &MainWindow::onAiSearchParsed);
  connect(m_aiQueue.get(), &AiQueue::mailClassified, this,
          &MainWindow::onMailClassified);
  connect(m_aiQueue.get(), &AiQueue::drained, this,
          &MainWindow::onAiDrained);
}
