#pragma once

#include "SampleBodies.h"
#include "SampleEml.h"

namespace sample {

inline QByteArray emlImportant(qint64 sentAtMs) {
  QVector<Part> parts;
  parts.append(Part{QStringLiteral("timing_wave.png"),
                    pngBytes(340, 110, QColor(QStringLiteral("#2B4C7E")),
                             QStringLiteral("Waveform capture")),
                    QStringLiteral("image/png"), QStringLiteral("fig1"),
                    true});
  parts.append(Part{QStringLiteral("wave_zoom.png"),
                    pngBytes(240, 120, QColor(QStringLiteral("#7C3AED")),
                             QStringLiteral("Zoom 20ns/div")),
                    QStringLiteral("image/png"), QString(), false});
  parts.append(Part{QStringLiteral("timing_log.txt"),
                    QByteArray("setup violation: 3 paths\nslack -0.42ns\n"
                               "hold slack +0.11ns\nclock 100MHz\n"),
                    QStringLiteral("text/plain"), QString(), false});
  parts.append(Part{QStringLiteral("notes.v"),
                    QByteArray("module fpga_top(input clk, output reg done);\n"
                               "  always @(posedge clk) done <= ~done;\n"
                               "endmodule\n"),
                    QStringLiteral("text/plain"), QString(), false});
  parts.append(Part{QStringLiteral("report.pdf"),
                    QByteArray("%PDF-1.4\n% sample report\n%%EOF\n"),
                    QStringLiteral("application/pdf"), QString(), false});
  return buildEml(QStringLiteral("FPGA 타이밍 에러 분석 요청"),
                  QStringLiteral("김과장"),
                  QStringLiteral("kim.chang@lgdisplay.com"),
                  {QStringLiteral("서형솔 <ssabba1803@naver.com>")}, sentAtMs,
                  richHtml(), richText(), parts);
}

inline QByteArray emlWaiting(qint64 sentAtMs) {
  return buildEml(QStringLiteral("월요 회의 자료 검토 부탁"),
                  QStringLiteral("박대리"),
                  QStringLiteral("park.dae@lgdisplay.com"),
                  {QStringLiteral("서형솔 <ssabba1803@naver.com>")}, sentAtMs,
                  waitingHtml(), waitingText(), {});
}

inline QByteArray emlNotice(qint64 sentAtMs) {
  return buildEml(QStringLiteral("[공지] 사내 메일 시스템 점검 안내"),
                  QString(), QStringLiteral("noreply@lgdisplay.com"),
                  {QStringLiteral("서형솔 <ssabba1803@naver.com>")}, sentAtMs,
                  noticeHtml(), noticeText(), {});
}

inline QByteArray emlSent(qint64 sentAtMs) {
  QVector<Part> parts;
  parts.append(Part{QStringLiteral("weekly_report.xlsx"),
                    QByteArray("PK\x03\x04 sample spreadsheet"),
                    QStringLiteral("application/vnd.openxmlformats-"
                                   "officedocument.spreadsheetml.sheet"),
                    QString(), false});
  return buildEml(QStringLiteral("RE: 주간 보고 자료 송부"),
                  QStringLiteral("서형솔"),
                  QStringLiteral("ssabba1803@naver.com"),
                  {QStringLiteral("박대리 <park.dae@lgdisplay.com>")},
                  sentAtMs, sentHtml(), sentText(), parts);
}

inline QByteArray emlFollowUp(qint64 sentAtMs) {
  return buildEml(QStringLiteral("FPGA 보드 전원 시퀀스 재확인"),
                  QStringLiteral("이선임"),
                  QStringLiteral("lee.sun@lgdisplay.com"),
                  {QStringLiteral("서형솔 <ssabba1803@naver.com>")}, sentAtMs,
                  followUpHtml(), followUpText(), {});
}

}  // namespace sample
