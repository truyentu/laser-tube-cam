#include "AcceptedSourceFile.h"
#include <core/project_layers.h>
#include <io/LtcpTypes.h>
#include <QFile>
#include <QFileInfo>

namespace ltc {
AcceptedSourceFile::AcceptedSourceFile(const QString &path,const QString &suffix) {
  QFile file(path);
  if(!file.open(QIODevice::ReadOnly))throw LayerError("Cannot read source bytes");
  const auto cap=static_cast<qint64>(io::LtcpLimits{}.maxDecodedAssetBytes);
  if(file.size()<0||file.size()>cap)throw LayerError("Source exceeds portable asset limit");
  const auto bytes=file.read(cap+1);
  if(file.error()!=QFileDevice::NoError||!file.atEnd()||bytes.size()>cap||bytes.isEmpty())
    throw LayerError("Cannot capture complete bounded source bytes");
  asset_.bytes.assign(bytes.begin(),bytes.end());
  asset_.originalName=QFileInfo(path).fileName().toStdString();
  if(!directory_.isValid())throw LayerError("Cannot prepare private source snapshot");
  path_=directory_.filePath("accepted"+suffix);QFile snapshot(path_);
  if(!snapshot.open(QIODevice::WriteOnly)||snapshot.write(bytes)!=bytes.size()||!snapshot.flush())
    throw LayerError("Cannot materialize accepted source bytes");
}
}
