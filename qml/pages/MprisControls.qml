// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick 2.0
import QtMultimedia 5.0
import Amber.Mpris 1.0

// Medienanzeige auf dem Sperrbildschirm und in der Statusleiste (MPRIS).
// Wird von PlayerPage per Loader geladen: Fehlt Amber.Mpris, spielt der Player trotzdem.
// Sailjail: Die Berechtigung Audio erlaubt den Namen org.mpris.MediaPlayer2.*.
MprisPlayer {
    id: mpris

    property var player       // MediaPlayer
    property string title
    property string artist
    property string album
    property string art
    property bool live: true
    // position (ms) bindet PlayerPage, damit der Sperrbildschirm den Fortschritt zeigt

    serviceName: "harbour-chaosfish"
    identity: "Chaosfish"
    desktopEntry: "harbour-chaosfish"

    canControl: true
    canPlay: player !== null && player !== undefined && player.playbackState !== MediaPlayer.PlayingState
    canPause: player !== null && player !== undefined && player.playbackState === MediaPlayer.PlayingState
    canSeek: !live && player !== null && player !== undefined && player.seekable
    // Der Sperrbildschirm kennt nur „Vorheriger“ und „Nächster“: bei Aufzeichnungen
    // 45 s zurück und 30 s vor (Wunsch Nano, 28.12.2026). Live gibt es nichts zu spulen.
    canGoNext: canSeek
    canGoPrevious: canSeek

    playbackStatus: {
        if (!player)
            return Mpris.Stopped
        if (player.playbackState === MediaPlayer.PlayingState)
            return Mpris.Playing
        if (player.playbackState === MediaPlayer.PausedState)
            return Mpris.Paused
        return Mpris.Stopped
    }

    metaData.title: title
    metaData.contributingArtist: artist
    metaData.albumTitle: album
    metaData.artUrl: art
    metaData.duration: live || !player ? 0 : player.duration

    function resume() {
        if (live) {
            // Live: wieder an der aktuellen Stelle einsteigen
            player.stop()
        }
        player.play()
    }

    onPlayRequested: resume()
    onPauseRequested: player.pause()
    // Aufzeichnung: anhalten statt stoppen, damit die Stelle erhalten bleibt
    onStopRequested: live ? player.stop() : player.pause()
    onPlayPauseRequested: {
        if (player.playbackState === MediaPlayer.PlayingState)
            player.pause()
        else
            resume()
    }
    onPreviousRequested: if (!live) player.seek(Math.max(0, player.position - 45000))
    onNextRequested: if (!live) player.seek(Math.min(player.duration, player.position + 30000))
    onSeekRequested: if (!live) player.seek(player.position + offset)  // Amber rechnet schon in ms
    onSetPositionRequested: if (!live) player.seek(position)
}
