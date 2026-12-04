#pragma once

#include <QColor>
#include <QDialog>
#include <QIcon>
#include <QObject>
#include <QString>
#include <QSyntaxHighlighter>
#include <QTextDocument>

namespace ltc {

enum class UiLanguage {
    English = 0,
    Vietnamese = 1
};

QIcon makeLaserTubeAppIcon();

QString formatProductWindowTitle(const QString &projectFilePath,
                                 bool dirty,
                                 UiLanguage lang = UiLanguage::English);

QIcon makeIndustrialRibbonIcon(const QString &iconKey, bool isSmall = false);

QString globalIndustrialScrollbarAndTooltipQss();

void applyUnifiedDialogCardStyle(QDialog *dialog);

void installShopFloorSelectOnFocus(QObject *applicationObject);

QColor distinctPartBadgeColor(int index);

QString trHmi(UiLanguage lang, const char *key);

class GCodeSyntaxHighlighter final : public QSyntaxHighlighter {
    Q_OBJECT
public:
    explicit GCodeSyntaxHighlighter(QTextDocument *parent = nullptr);

protected:
    void highlightBlock(const QString &text) override;
};

} // namespace ltc
