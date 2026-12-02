#pragma once
#include <core/source_asset.h>
#include <QTemporaryDir>
#include <QString>

namespace ltc {
// Readers consume exactly the accepted immutable byte snapshot. Temporary files
// are private runtime transport for existing path-based geometry adapters.
class AcceptedSourceFile {
public:
  AcceptedSourceFile(const QString &path,const QString &suffix);
  QString path() const {return path_;}
  const SourceAsset &asset() const {return asset_;}
private:
  QTemporaryDir directory_;
  QString path_;
  SourceAsset asset_;
};
}
