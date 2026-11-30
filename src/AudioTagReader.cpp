#include "AudioTagReader.h"

#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QRegularExpression>
#include <QStringDecoder>
#include <QtMath>

#include <cmath>

namespace
{
constexpr quint32 MaximumTagBlockSize = 8 * 1024 * 1024;
constexpr quint32 MaximumId3TagSize = 16 * 1024 * 1024;

quint32 readBigEndian24(const char* data)
{
    return (static_cast<quint32>(static_cast<quint8>(data[0])) << 16)
        | (static_cast<quint32>(static_cast<quint8>(data[1])) << 8)
        | static_cast<quint32>(static_cast<quint8>(data[2]));
}

quint32 readBigEndian32(const char* data)
{
    return (static_cast<quint32>(static_cast<quint8>(data[0])) << 24)
        | (static_cast<quint32>(static_cast<quint8>(data[1])) << 16)
        | (static_cast<quint32>(static_cast<quint8>(data[2])) << 8)
        | static_cast<quint32>(static_cast<quint8>(data[3]));
}

quint32 readSynchsafe32(const char* data)
{
    return (static_cast<quint32>(static_cast<quint8>(data[0]) & 0x7f) << 21)
        | (static_cast<quint32>(static_cast<quint8>(data[1]) & 0x7f) << 14)
        | (static_cast<quint32>(static_cast<quint8>(data[2]) & 0x7f) << 7)
        | static_cast<quint32>(static_cast<quint8>(data[3]) & 0x7f);
}

quint32 readLittleEndian32(const QByteArray& data, qsizetype offset)
{
    return static_cast<quint32>(static_cast<quint8>(data.at(offset)))
        | (static_cast<quint32>(static_cast<quint8>(data.at(offset + 1))) << 8)
        | (static_cast<quint32>(static_cast<quint8>(data.at(offset + 2))) << 16)
        | (static_cast<quint32>(static_cast<quint8>(data.at(offset + 3))) << 24);
}

QString decodeId3Text(const QByteArray& encoded)
{
    if (encoded.isEmpty()) {
        return {};
    }

    const quint8 encoding = static_cast<quint8>(encoded.at(0));
    const QByteArray text = encoded.mid(1);
    switch (encoding) {
    case 0:
        return QString::fromLatin1(text).trimmed();
    case 1: {
        const auto codec = text.startsWith("\xff\xfe")
            ? QStringConverter::Utf16LE : QStringConverter::Utf16;
        return QString(QStringDecoder(codec)(text)).trimmed();
    }
    case 2:
        return QString(QStringDecoder(QStringConverter::Utf16BE)(text)).trimmed();
    case 3:
        return QString(QStringDecoder(QStringConverter::Utf8)(text)).trimmed();
    default:
        return {};
    }
}

int normalizeBpm(const QString& raw)
{
    bool valid = false;
    const double value = raw.trimmed().toDouble(&valid);
    if (!valid || !std::isfinite(value) || value < 1.0 || value > 300.0) {
        return 0;
    }
    return qRound(value);
}

QString normalizeKey(const QString& raw)
{
    static const QRegularExpression expression(
        R"(^\s*([A-Ga-g])\s*([#b]?)\s*(m|min|minor|maj|major)?\s*$)",
        QRegularExpression::CaseInsensitiveOption);
    const auto match = expression.match(raw);
    if (!match.hasMatch()) {
        return {};
    }

    QString tonic = match.captured(1).toUpper() + match.captured(2);
    static const QHash<QString, QString> enharmonic = {
        {"Db", "C#"}, {"Eb", "D#"}, {"Gb", "F#"}, {"Ab", "G#"}, {"Bb", "A#"}
    };
    if (enharmonic.contains(tonic)) {
        tonic = enharmonic.value(tonic);
    }
    const QString mode = match.captured(3).toLower();
    return tonic + ((mode == "m" || mode == "min" || mode == "minor") ? "m" : "");
}

AudioTagValues valuesFromFields(const QHash<QString, QString>& fields)
{
    AudioTagValues result;
    for (const QString& name : {QStringLiteral("BPM"), QStringLiteral("TBPM"), QStringLiteral("TEMPO")}) {
        if (result.bpm == 0) {
            result.bpm = normalizeBpm(fields.value(name));
        }
    }
    for (const QString& name : {QStringLiteral("KEY"), QStringLiteral("TKEY"),
                                QStringLiteral("INITIALKEY"), QStringLiteral("MUSICAL_KEY")}) {
        if (result.key.isEmpty()) {
            result.key = normalizeKey(fields.value(name));
        }
    }
    return result;
}

AudioTagValues parseVorbisComments(const QByteArray& packet, qsizetype offset)
{
    AudioTagValues empty;
    if (offset < 0 || packet.size() - offset < 8) {
        return empty;
    }

    qsizetype position = offset;
    const quint32 vendorLength = readLittleEndian32(packet, position);
    position += 4;
    if (vendorLength > MaximumTagBlockSize || vendorLength > packet.size() - position) {
        return empty;
    }
    position += vendorLength;
    if (packet.size() - position < 4) {
        return empty;
    }
    const quint32 commentCount = readLittleEndian32(packet, position);
    position += 4;
    if (commentCount > 10000) {
        return empty;
    }

    QHash<QString, QString> fields;
    for (quint32 index = 0; index < commentCount; ++index) {
        if (packet.size() - position < 4) {
            return empty;
        }
        const quint32 length = readLittleEndian32(packet, position);
        position += 4;
        if (length > MaximumTagBlockSize || length > packet.size() - position) {
            return empty;
        }
        const QByteArray comment = packet.mid(position, length);
        position += length;
        const qsizetype separator = comment.indexOf('=');
        if (separator <= 0) {
            continue;
        }
        const QString name = QString::fromLatin1(comment.left(separator)).toUpper();
        const QString value = QString::fromUtf8(comment.mid(separator + 1)).trimmed();
        fields.insert(name, value);
    }
    return valuesFromFields(fields);
}

AudioTagValues readId3v2(QFile& file)
{
    AudioTagValues empty;
    QByteArray header = file.read(10);
    if (header.size() != 10 || header.left(3) != "ID3") {
        return empty;
    }
    const int majorVersion = static_cast<quint8>(header.at(3));
    if (majorVersion < 3 || majorVersion > 4) {
        return empty;
    }
    const quint32 tagSize = readSynchsafe32(header.constData() + 6);
    if (tagSize > MaximumId3TagSize) {
        return empty;
    }
    QByteArray body = file.read(tagSize);
    if (static_cast<quint32>(body.size()) != tagSize) {
        return empty;
    }
    if (static_cast<quint8>(header.at(5)) & 0x80) {
        QByteArray deUnsynchronized;
        deUnsynchronized.reserve(body.size());
        for (qsizetype index = 0; index < body.size(); ++index) {
            deUnsynchronized.append(body.at(index));
            if (static_cast<quint8>(body.at(index)) == 0xff && index + 1 < body.size()
                && body.at(index + 1) == '\0') {
                ++index;
            }
        }
        body = std::move(deUnsynchronized);
    }

    qsizetype position = 0;
    if (static_cast<quint8>(header.at(5)) & 0x40) {
        if (body.size() < 4) {
            return empty;
        }
        const quint32 extendedSize = majorVersion == 4
            ? readSynchsafe32(body.constData()) : readBigEndian32(body.constData());
        const quint64 extendedEnd = majorVersion == 4
            ? extendedSize : static_cast<quint64>(extendedSize) + 4;
        if (extendedEnd > static_cast<quint64>(body.size())) {
            return empty;
        }
        position = static_cast<qsizetype>(extendedEnd);
    }

    QHash<QString, QString> fields;
    while (body.size() - position >= 10) {
        const QByteArray frameId = body.mid(position, 4);
        if (frameId.trimmed().isEmpty()) {
            break;
        }
        const quint32 frameSize = majorVersion == 4
            ? readSynchsafe32(body.constData() + position + 4)
            : readBigEndian32(body.constData() + position + 4);
        const quint8 frameFlags = static_cast<quint8>(body.at(position + 9));
        position += 10;
        if (frameSize > static_cast<quint32>(body.size() - position)) {
            break;
        }
        const QByteArray frameData = body.mid(position, frameSize);
        position += frameSize;
        if (frameFlags != 0 || frameData.isEmpty()) {
            continue;
        }

        const QString id = QString::fromLatin1(frameId);
        if (id == "TBPM" || id == "TKEY") {
            fields.insert(id, decodeId3Text(frameData));
        }
    }
    return valuesFromFields(fields);
}

AudioTagValues readFlac(QFile& file)
{
    AudioTagValues empty;
    if (file.read(4) != "fLaC") {
        return empty;
    }

    bool lastBlock = false;
    while (!lastBlock) {
        const QByteArray header = file.read(4);
        if (header.size() != 4) {
            return empty;
        }
        const quint8 typeAndLast = static_cast<quint8>(header.at(0));
        lastBlock = (typeAndLast & 0x80) != 0;
        const quint8 type = typeAndLast & 0x7f;
        const quint32 length = readBigEndian24(header.constData() + 1);
        if (length > MaximumTagBlockSize) {
            return empty;
        }
        if (type == 4) {
            const QByteArray comments = file.read(length);
            return static_cast<quint32>(comments.size()) == length
                ? parseVorbisComments(comments, 0) : empty;
        }
        if (!file.seek(file.pos() + length)) {
            return empty;
        }
    }
    return empty;
}

AudioTagValues readOgg(QFile& file)
{
    QByteArray packet;
    int packetIndex = 0;
    while (packetIndex < 2) {
        const QByteArray pageHeader = file.read(27);
        if (pageHeader.size() != 27 || pageHeader.left(4) != "OggS") {
            return {};
        }
        const quint8 segmentCount = static_cast<quint8>(pageHeader.at(26));
        const QByteArray lacing = file.read(segmentCount);
        if (lacing.size() != segmentCount) {
            return {};
        }
        for (quint8 segment = 0; segment < segmentCount; ++segment) {
            const quint8 length = static_cast<quint8>(lacing.at(segment));
            const QByteArray payload = file.read(length);
            if (payload.size() != length || packet.size() + length > MaximumTagBlockSize) {
                return {};
            }
            packet.append(payload);
            if (length < 255) {
                if (packetIndex == 1) {
                    if (packet.startsWith(QByteArray("\x03vorbis", 7))) {
                        return parseVorbisComments(packet, 7);
                    }
                    if (packet.startsWith("OpusTags")) {
                        return parseVorbisComments(packet, 8);
                    }
                    return {};
                }
                ++packetIndex;
                packet.clear();
            }
        }
    }
    return {};
}
}

AudioTagValues AudioTagReader::readMusicalTags(const QString& path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }

    const QString extension = QFileInfo(path).suffix().toCaseFolded();
    if (extension == "flac") {
        return readFlac(file);
    }
    if (extension == "ogg" || extension == "opus") {
        return readOgg(file);
    }
    if (extension == "mp3") {
        return readId3v2(file);
    }
    return {};
}
