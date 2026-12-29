#include "ui/SettingsDrawer.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QSpinBox>
#include <QVBoxLayout>

#include "ui/ToggleSwitch.h"

QWidget* SettingsDrawer::buildAgentSection() {
  auto* w = new QWidget(this);
  auto* v = new QVBoxLayout(w);
  v->setContentsMargins(0, 0, 0, 0);
  v->setSpacing(6);
  v->addWidget(makeLabel(QStringLiteral("실행 모드 (파일·터미널 도구)")));

  auto* autoRow = new QHBoxLayout();
  autoRow->addWidget(makeLabel(
      QStringLiteral("자율 실행 모드 (Auto · 켜면 자동 실행, 끄면 확인 후 실행)")));
  autoRow->addStretch(1);
  m_autoMode = new ToggleSwitch(w);
  m_autoMode->setToolTip(QStringLiteral(
      "끔(기본): Qwen이 제안한 명령·수정을 [실행] 클릭 후에만 수행\n"
      "켬: 최대 스텝까지 자동으로 실행"));
  autoRow->addWidget(m_autoMode);
  v->addLayout(autoRow);

  auto* stepRow = new QHBoxLayout();
  stepRow->addWidget(makeLabel(QStringLiteral("자동 최대 스텝 (Auto 모드)")));
  stepRow->addStretch(1);
  m_maxSteps = new QSpinBox(w);
  m_maxSteps->setObjectName(QStringLiteral("field"));
  m_maxSteps->setRange(1, 32);
  m_maxSteps->setSuffix(QStringLiteral("스텝"));
  m_maxSteps->setFixedWidth(96);
  stepRow->addWidget(m_maxSteps);
  v->addLayout(stepRow);

  v->addWidget(makeLabel(QStringLiteral(
      "작업 폴더 (도구가 읽고 편집할 수 있는 폴더 · 이 밖은 차단)")));
  m_workDir = new QLineEdit(w);
  m_workDir->setObjectName(QStringLiteral("field"));
  m_workDir->setPlaceholderText(
      QStringLiteral("예: C:\\\\work 또는 /home/sol/work (비우면 현재 폴더)"));
  v->addWidget(m_workDir);

  v->addWidget(makeLabel(QStringLiteral(
      "파일 수정은 .qwen-backups 전용 백업 후 되돌리기 가능 · rm -rf·rm -r "
      "절대경로·format·Office 강제 종료·find -delete·git clean·xargs rm·"
      "셸 우회 패턴은 차단됩니다")));
  v->addWidget(makeLabel(QStringLiteral(
      "자동 모드 경계: 셸/인터프리터(sh·bash·cmd·powershell·cscript, "
      "env·timeout·busybox 래퍼 포함), python -c·node -e 인라인 코드, "
      "sed -i 덮어쓰기를 추가로 차단합니다. 확인 모드는 사용자 승인 후 "
      "실행하고, 파일 접근은 작업 폴더 안으로 제한됩니다.")));
  return w;
}
