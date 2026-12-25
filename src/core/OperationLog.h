#pragma once
#include <QString>
namespace OperationLog {
QString directory();
void start();
void write(const char *event,int site=-1,qint64 elapsed=-1,int count=-1,int remaining=-1);
}
