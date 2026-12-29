#pragma once

#include <QString>
#include <QStringView>

bool verilogIsKeyword(const QStringView& w);
bool verilogIsType(const QStringView& w);
int scanVerilogNumber(const QString& text, int i);
