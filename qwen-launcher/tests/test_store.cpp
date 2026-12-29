#include <QDir>
#include <QFile>
#include <QTemporaryDir>

#include "Check.h"
#include "core/ChatStore.h"
#include "core/Settings.h"

int main(int argc, char** argv) {
  QCoreApplication app(argc, argv);

  // Defaults: offline by default, quiet notify ON, toast popup OFF.
  AppSettings d;
  QTemporaryDir tmp;
  const QString ini = tmp.path() + "/settings.ini";
  const AppSettings loaded = AppSettings::load(ini);
  CHECK(loaded.baseUrl.isEmpty());
  CHECK(loaded.thinking == false);
  CHECK(loaded.maxTokens == 4096);
  CHECK(loaded.temperature > 0.19 && loaded.temperature < 0.21);
  CHECK(loaded.quietNotify == true);
  CHECK(loaded.toastPopup == false);
  CHECK(loaded.promptPreset == 0);
  CHECK(loaded.maxHistoryTurns == 6);
  CHECK(loaded.fontPx == 13);
  CHECK(loaded.modelId == QStringLiteral("qwen3-coder-30b-instruct"));
  CHECK(loaded.autoMode == false);
  CHECK(loaded.maxAutoSteps == 8);
  CHECK(loaded.workDir.isEmpty());

  // Save / load all fields incl. prompt presets + history turns.
  AppSettings s = loaded;
  s.baseUrl = QStringLiteral("http://10.0.0.5:8000/v1");
  s.apiKey = QStringLiteral("sk-local");
  s.modelId = QStringLiteral("qwen3-coder-30b");
  s.thinking = true;
  s.maxTokens = 2048;
  s.temperature = 0.7;
  s.quietNotify = true;
  s.toastPopup = true;
  s.sshHost = QStringLiteral("sol@10.0.0.5");
  s.pathMap = QStringLiteral("Z:\\ -> /home/sol/work/");
  s.promptPreset = 2;  // 문서·메일 요약
  s.maxHistoryTurns = 4;
  s.fontPx = 18;
  s.autoMode = true;
  s.maxAutoSteps = 12;
  s.workDir = QStringLiteral("/home/sol/work");
  s.save(ini);
#ifdef Q_OS_UNIX
  // Settings holding the API key must stay owner-only (0600).
  const QFileDevice::Permissions perm = QFile::permissions(ini);
  CHECK((perm & (QFileDevice::ReadGroup | QFileDevice::WriteGroup |
                 QFileDevice::ReadOther | QFileDevice::WriteOther |
                 QFileDevice::ExeOther | QFileDevice::ExeGroup |
                 QFileDevice::ExeOwner)) == QFileDevice::Permissions());
#endif
  const AppSettings back = AppSettings::load(ini);
  CHECK(back.baseUrl == s.baseUrl);
  CHECK(back.apiKey == s.apiKey);
  CHECK(back.modelId == s.modelId);
  CHECK(back.thinking);
  CHECK(back.maxTokens == 2048);
  CHECK(back.temperature > 0.69 && back.temperature < 0.71);
  CHECK(back.toastPopup);
  CHECK(back.sshHost == s.sshHost);
  CHECK(back.pathMap == s.pathMap);
  CHECK(back.promptPreset == 2);
  CHECK(back.maxHistoryTurns == 4);
  CHECK(back.fontPx == 18);
  CHECK(back.autoMode);
  CHECK(back.maxAutoSteps == 12);
  CHECK(back.workDir == s.workDir);
  s.promptPreset = 3;  // custom
  s.customPrompt = QStringLiteral("always answer in one line");
  s.save(ini);
  const AppSettings custom = AppSettings::load(ini);
  CHECK(custom.promptPreset == 3);
  CHECK(custom.customPrompt == s.customPrompt);

  // ChatStore: save / load / list ordering / remove / removeAll.
  ChatStore store(tmp.path() + "/chats");
  Conversation c1 = store.create();
  c1.title = QStringLiteral("첫 대화");
  c1.updated = QDateTime::currentDateTime().addSecs(-60);
  c1.messages = {{QStringLiteral("user"), QStringLiteral("안녕")},
                 {QStringLiteral("assistant"), QStringLiteral("반가워요")}};
  CHECK(store.save(c1));
  Conversation c2 = store.create();
  c2.title = QStringLiteral("둘째 대화");
  c2.updated = QDateTime::currentDateTime();
  c2.messages = {{QStringLiteral("user"), QStringLiteral("make?")}};
  CHECK(store.save(c2));
  const QVector<ConversationSummary> list = store.list();
  CHECK(list.size() == 2);
  CHECK(list.first().id == c2.id);
  CHECK(list.first().title == QStringLiteral("둘째 대화"));
  const Conversation r1 = store.load(c1.id);
  CHECK(r1.id == c1.id);
  CHECK(r1.messages.size() == 2);
  CHECK(r1.messages.at(1).text == QStringLiteral("반가워요"));

  // Individual delete.
  CHECK(store.remove(c1.id));
  CHECK(store.list().size() == 1);
  CHECK(store.load(c1.id).id.isEmpty());
  // Delete all.
  CHECK(store.save(c1));
  CHECK(store.list().size() == 2);
  CHECK(store.removeAll() == 2);
  CHECK(store.list().isEmpty());
  // Unknown id load returns empty.
  CHECK(store.load(QStringLiteral("missing")).id.isEmpty());

  return finishTest("sol_store_tests");
}
