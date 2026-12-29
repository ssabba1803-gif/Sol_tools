#pragma once

#include <QString>

namespace sample {

inline QString richHtml() {
  return QStringLiteral(
      "<html><head><meta charset=\"utf-8\"></head>"
      "<body style=\"background-color:#ffffff; color:#000000;\">"
      "<p style=\"color:#000000; font-size:15px;\"><b>김과장님, 안녕하세요."
      "</b><br>FPGA 타이밍 에러 분석 결과를 공유드립니다. 아래 표와 파형을 "
      "확인 부탁드립니다.</p>"
      "<table border=\"1\" cellspacing=\"0\" cellpadding=\"6\" "
      "bgcolor=\"#ffffff\" style=\"border-color:#cccccc;\">"
      "<tr bgcolor=\"#f0f0f0\"><th style=\"color:#000000;\">항목</th>"
      "<th style=\"color:#000000;\">결과</th>"
      "<th style=\"color:#000000;\">담당</th></tr>"
      "<tr><td style=\"color:#000000;\">Setup 위반</td>"
      "<td style=\"color:#b91c1c;\">3건 · -0.42ns</td><td>FPGA팀</td></tr>"
      "<tr bgcolor=\"#f5f5f5\"><td style=\"color:#000000;\">Hold 여유</td>"
      "<td style=\"color:#000000;\">+0.11ns</td>"
      "<td style=\"color:#000000;\">검증팀</td></tr></table>"
      "<p style=\"color:#000000;\">파형 캡처:<br>"
      "<img src=\"cid:fig1\" width=\"340\" height=\"110\"></p>"
      "<p style=\"color:#000000;\">추적 픽셀: "
      "<img src=\"http://track.example.com/pixel.png\" width=\"1\" "
      "height=\"1\"></p>"
      "<p><a href=\"https://plm.lgdisplay.com/doc/123\">PLM 문서 보기</a>"
      "</p></body></html>");
}

inline QString richText() {
  return QStringLiteral(
      "김과장님, 안녕하세요.\nFPGA 타이밍 에러 분석 결과를 공유드립니다.\n"
      "Setup 위반 3건 (-0.42ns), Hold 여유 +0.11ns\n"
      "첨부: timing_wave.png, timing_log.txt, notes.v, report.pdf");
}

inline QString waitingHtml() {
  return QStringLiteral(
      "<html><body style=\"background-color:#ffffff; color:#000000;\">"
      "<p>월요일 회의 자료 검토 부탁드립니다. 금요일 오전까지 회신 주세요."
      "</p><ul><li>1분기 일정표</li><li>인력 계획</li></ul>"
      "</body></html>");
}

inline QString waitingText() {
  return QStringLiteral(
      "월요일 회의 자료 검토 부탁드립니다.\n1분기 일정표\n인력 계획");
}

inline QString noticeHtml() {
  return QStringLiteral(
      "<html><body style=\"background-color:#ffffff; color:#000000;\">"
      "<p>[공지] 사내 메일 시스템 정기 점검 안내</p>"
      "<p>12월 31일 22:00 ~ 24:00 동안 메일 서비스가 일시 중단됩니다.</p>"
      "</body></html>");
}

inline QString noticeText() {
  return QStringLiteral(
      "[공지] 사내 메일 시스템 정기 점검 안내\n점검 시간 22:00~24:00");
}

inline QString sentHtml() {
  return QStringLiteral(
      "<html><body style=\"background-color:#ffffff; color:#000000;\">"
      "<p>박대리님, 주간 보고 자료 송부드립니다. 첨부 확인 부탁드립니다.</p>"
      "<p>감사합니다. 서형솔 드림</p></body></html>");
}

inline QString sentText() {
  return QStringLiteral(
      "박대리님, 주간 보고 자료 송부드립니다. 첨부 확인 부탁드립니다.");
}

inline QString followUpHtml() {
  return QStringLiteral(
      "<html><body style=\"background-color:#ffffff; color:#000000;\">"
      "<p>지난주 FPGA 보드 전원 시퀀스 측정 결과 재확인 요청드립니다.</p>"
      "</body></html>");
}

inline QString followUpText() {
  return QStringLiteral("지난주 FPGA 보드 전원 시퀀스 측정 결과 재확인 요청");
}

}  // namespace sample
