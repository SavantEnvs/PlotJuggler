// Fuzz PlotJuggler's layout-file reader (pj_app/src/LayoutXml.cpp): users open layout XML they did not write
// (shared on the web, downloaded through the marketplace), and MainWindow hands the parsed QDomDocument to
// these readers to find the data sources, streaming sources, series and datasets the layout references.
// Input: the layout XML. Read-only calls on a per-input QDomDocument; relative paths resolve against a fixed,
// nonexistent directory, so nothing on disk is written and nothing persists between inputs.
#include <QByteArray>
#include <QDir>
#include <QDomDocument>
#include <QSet>
#include <QString>
#include <cstddef>
#include <cstdint>
#include <optional>

#include "LayoutXml.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  QDomDocument doc;
  const QByteArray bytes(reinterpret_cast<const char*>(data), static_cast<qsizetype>(size));
  if (!doc.setContent(bytes)) {
    return 0;
  }
  using namespace PJ::layout_xml;
  volatile qsizetype n = 0;
  n += extractDataSource(doc, std::optional<QDir>(QDir(QStringLiteral("/nonexistent/pj-layout")))).size();
  n += extractDataSource(doc, std::nullopt).size();
  QString error;
  n += extractStreamingSources(doc, &error).size();
  n += isSourceBoundLayout(doc) ? 1 : 0;
  n += extractSeriesPaths(doc).size();
  n += datasetIdentities(doc).size();
  n += referencedTopics(doc, QSet<QString>{QStringLiteral("/topic")}).size();
  n += duplicationBlockers(doc).size();
  (void)n;
  return 0;
}
