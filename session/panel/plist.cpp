#include "plist.h"

#include <QFile>
#include <QStringList>

namespace plist {
namespace {

class Parser {
public:
    explicit Parser(const QString &text) : m_text(text) {}

    QVariant document()
    {
        QVariant v = value(0);
        skip();
        return m_ok && m_pos == m_text.size() ? v : QVariant();
    }

private:
    void skip()
    {
        while (m_pos < m_text.size()) {
            const QChar c = m_text.at(m_pos);
            if (c.isSpace()) {
                ++m_pos;
            } else if (m_text.mid(m_pos, 2) == "//") {
                const int end = m_text.indexOf('\n', m_pos);
                m_pos = end < 0 ? m_text.size() : end + 1;
            } else if (m_text.mid(m_pos, 2) == "/*") {
                const int end = m_text.indexOf("*/", m_pos + 2);
                m_pos = end < 0 ? m_text.size() : end + 2;
            } else {
                return;
            }
        }
    }

    bool expect(QChar c)
    {
        skip();
        if (m_pos < m_text.size() && m_text.at(m_pos) == c) {
            ++m_pos;
            return true;
        }
        m_ok = false;
        return false;
    }

    QVariant value(int depth)
    {
        skip();
        if (depth > 64 || m_pos >= m_text.size()) {
            m_ok = false;
            return {};
        }
        const QChar c = m_text.at(m_pos);
        if (c == '{') {
            ++m_pos;
            QVariantMap map;
            for (skip(); m_ok && m_pos < m_text.size() && m_text.at(m_pos) != '}'; skip()) {
                const QString key = value(depth + 1).toString();
                if (!expect('=')) break;
                map.insert(key, value(depth + 1));
                if (!expect(';')) break;
            }
            expect('}');
            return map;
        }
        if (c == '(') {
            ++m_pos;
            QVariantList list;
            for (skip(); m_ok && m_pos < m_text.size() && m_text.at(m_pos) != ')'; skip()) {
                list.append(value(depth + 1));
                skip();
                if (m_pos < m_text.size() && m_text.at(m_pos) == ',') ++m_pos;
            }
            expect(')');
            return list;
        }
        if (c == '"') {
            ++m_pos;
            QString s;
            while (m_pos < m_text.size() && m_text.at(m_pos) != '"') {
                if (m_text.at(m_pos) == '\\' && m_pos + 1 < m_text.size()) ++m_pos;
                s.append(m_text.at(m_pos++));
            }
            expect('"');
            return s;
        }
        const int start = m_pos;
        while (m_pos < m_text.size()) {
            const QChar d = m_text.at(m_pos);
            if (!(d.isLetterOrNumber() || QStringLiteral("_.$+-/:#").contains(d))) break;
            ++m_pos;
        }
        if (m_pos == start) {
            m_ok = false;
            return {};
        }
        return m_text.mid(start, m_pos - start);
    }

    const QString m_text;
    int m_pos = 0;
    bool m_ok = true;
};

}  // namespace

QVariant parse(const QString &text)
{
    return Parser(text).document();
}

QVariant load(const QString &path)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly) || f.size() > (4 << 20)) return {};
    return parse(QString::fromUtf8(f.readAll()));
}

QVariant value(const QVariant &root, const QString &path)
{
    QVariant v = root;
    for (const QString &key : path.split('/', Qt::SkipEmptyParts)) {
        if (v.typeId() != QMetaType::QVariantMap) return {};
        v = v.toMap().value(key);
    }
    return v;
}

QColor color(const QVariant &v, const QColor &fallback)
{
    const QString s = v.toString();
    if (!s.startsWith("argb32:")) return fallback;
    bool ok = false;
    const uint argb = s.mid(7).toUInt(&ok, 16);
    return ok ? QColor::fromRgba(argb) : fallback;
}

}  // namespace plist
