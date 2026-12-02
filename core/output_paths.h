#pragma once

#include <string>

namespace inference {

// Output folder name derived from an audio path: the file stem is folded to
// ASCII, split on punctuation/whitespace, joined in lowerCamelCase, and the
// original extension is appended uppercased without the dot.
//   "jfk.wav"                      -> "jfkWAV"
//   "Grabación de prueba final.wav" -> "grabacionDePruebaFinalWAV"
//   "My Recording 2024-01-01.MP3"  -> "myRecording20240101MP3"
// If the stem has no usable characters, "audio" is used as the base.
std::string output_folder_name(const std::string & audio_path);

// Path of the output folder beside the audio. The input's directory prefix and
// separator style are preserved:
//   "song.wav"          -> "songWAV"
//   "/music/song.wav"   -> "/music/songWAV"
//   "C:\Music\song.wav" -> "C:\Music\songWAV"
std::string output_folder_path(const std::string & audio_path);

// Path of one format file inside that folder:
//   output_file_path("/music/song.wav", "srt") -> "/music/songWAV/songWAV.srt"
std::string output_file_path(const std::string & audio_path, const std::string & fmt);

} // namespace inference
