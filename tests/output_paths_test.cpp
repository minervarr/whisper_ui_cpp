#include "harness.hpp"

#include "core/output_paths.h"

TEST(output_folder_name_lower_camel)
{
    CHECK_EQ(inference::output_folder_name("jfk.wav"), std::string("jfkWAV"));
    CHECK_EQ(inference::output_folder_name("My Recording 2024-01-01.MP3"),
             std::string("myRecording20240101MP3"));
    CHECK_EQ(inference::output_folder_name("track 2 final.flac"),
             std::string("track2FinalFLAC"));
    CHECK_EQ(inference::output_folder_name("song.tar.gz"),
             std::string("songTarGZ"));
    CHECK_EQ(inference::output_folder_name("don't stop.wav"),
             std::string("dontStopWAV"));
}

TEST(output_folder_name_folds_accents)
{
    CHECK_EQ(inference::output_folder_name("Grabación de prueba final.wav"),
             std::string("grabacionDePruebaFinalWAV"));
    CHECK_EQ(inference::output_folder_name("Árbol Ñandú.wav"),
             std::string("arbolNanduWAV"));
    CHECK_EQ(inference::output_folder_name("café au lait.wav"),
             std::string("cafeAuLaitWAV"));
}

TEST(output_folder_name_acronyms)
{
    CHECK_EQ(inference::output_folder_name("JFK Final.wav"),
             std::string("jfkFinalWAV"));
    CHECK_EQ(inference::output_folder_name("USA Today.wav"),
             std::string("usaTodayWAV"));
}

TEST(output_folder_name_fallback_and_digits)
{
    CHECK_EQ(inference::output_folder_name("  ---.wav"), std::string("audioWAV"));
    CHECK_EQ(inference::output_folder_name("2024-01-01.mp3"),
             std::string("20240101MP3"));
    // A leading dot is part of the name, not an extension separator.
    CHECK_EQ(inference::output_folder_name(".hidden.wav"),
             std::string("hiddenWAV"));
}

TEST(output_folder_name_keeps_directory)
{
    CHECK_EQ(inference::output_folder_path("/music/My Song.wav"),
             std::string("/music/mySongWAV"));
    CHECK_EQ(inference::output_folder_path("My Song.wav"),
             std::string("mySongWAV"));
    CHECK_EQ(inference::output_folder_path("C:\\Music\\My Song.mp3"),
             std::string("C:\\Music\\mySongMP3"));
}

TEST(output_file_path_uses_folder_name)
{
    CHECK_EQ(inference::output_file_path("/music/My Song.wav", "srt"),
             std::string("/music/mySongWAV/mySongWAV.srt"));
    CHECK_EQ(inference::output_file_path("jfk.wav", "json-full"),
             std::string("jfkWAV/jfkWAV.json-full"));
    CHECK_EQ(inference::output_file_path("C:\\Music\\My Song.mp3", "txt"),
             std::string("C:\\Music\\mySongMP3\\mySongMP3.txt"));
}
