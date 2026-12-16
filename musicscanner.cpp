#include "musicscanner.h"

#include <QDirIterator>
#include <QFileInfo>
#include <QMediaPlayer>
#include <QMediaMetaData>
#include <QEventLoop>
#include <QUrl>

void MusicScanner::sortSongModel(const QVector<Song> &songs){
    // fill in this by sorting by album then by track number then by song title
}

QVector<Song> MusicScanner::scanFolder(const QString &folderPath){
    QVector<Song> songs;

    QStringList filters;
    filters << "*.mp3" << "*.flac" << "*.wav" << "*.m4a" << "*.ogg";

    QDirIterator it(folderPath, filters, QDir::Files, QDirIterator::Subdirectories);

    while (it.hasNext()) {
        const QString filePath = it.next();

        // if scanning a large library gets slow, this is the first place
        // to revisit (e.g. move scanning to a background thread).
        QMediaPlayer player;
        QEventLoop loop;

        QObject::connect(&player, &QMediaPlayer::mediaStatusChanged, &loop,
            [&loop](QMediaPlayer::MediaStatus status) {
                if (status == QMediaPlayer::LoadedMedia ||
                    status == QMediaPlayer::InvalidMedia) {
                    loop.quit();
                }
            });

        player.setSource(QUrl::fromLocalFile(filePath));
        loop.exec();

        Song song;
        song.filePath = filePath;

        const QMediaMetaData meta = player.metaData();
        song.title  = meta.stringValue(QMediaMetaData::Title);
        song.artist = meta.stringValue(QMediaMetaData::ContributingArtist);
        song.album  = meta.stringValue(QMediaMetaData::AlbumTitle);
        song.trackNumber = meta.stringValue(QMediaMetaData::TrackNumber).toInt();
        song.coverArt = meta.value(QMediaMetaData::CoverArtImage).value<QImage>();
        if (song.coverArt.isNull()) {
            song.coverArt = meta.value(QMediaMetaData::ThumbnailImage).value<QImage>();
        }

        // Fall backs
        if (song.title.isEmpty())
            song.title = QFileInfo(filePath).completeBaseName();
        if (song.artist.isEmpty())
            song.artist = QStringLiteral("Unknown Artist");
        if (song.album.isEmpty())
            song.album = QStringLiteral("Unknown Album");

        songs.append(song);
    }
    // sort the songs based on album first then song
    sortSongModel(songs);

    return songs;
}
