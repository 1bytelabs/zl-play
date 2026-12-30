#pragma once
#include <juce_core/juce_core.h>
#include <map>
namespace nativeui {
inline juce::String language = juce::SystemStats::getUserLanguage();
inline juce::String text(const juce::String& source) {
    using juce::String;
    static const std::map<String, std::pair<String, String>> translations {
        {"Dispositivo", {"Device", "Dispositivo"}}, {"Taxa de amostragem", {"Sample rate", "Frecuencia de muestreo"}},
        {"Abrir projeto", {"Open project", "Abrir proyecto"}}, {"Abrir pasta", {"Open folder", "Abrir carpeta"}},
        {juce::String::fromUTF8("Áudio"), {"Audio", "Audio"}}, {juce::String::fromUTF8("Início"), {"Start", "Inicio"}}, {"Pausar", {"Pause", "Pausar"}},
        {"Click nativo", {"Native click", "Click nativo"}}, {"Preparando waveform em segundo plano...", {"Preparing waveform in the background...", "Preparando forma de onda en segundo plano..."}},
        {juce::String::fromUTF8("Dispositivo de áudio"), {"Audio device", "Dispositivo de audio"}}, {"Aplicar dispositivo", {"Apply device", "Aplicar dispositivo"}},
        {"Painel do driver", {"Driver panel", "Panel del controlador"}}, {juce::String::fromUTF8("Dispositivo aplicado · "), {juce::String::fromUTF8("Device applied · "), juce::String::fromUTF8("Dispositivo aplicado · ")}},
        {"Driver                  Dispositivo\n\n\nTaxa de amostragem                         Buffer", {"Driver                  Device\n\n\nSample rate                                        Buffer", juce::String::fromUTF8("Controlador            Dispositivo\n\n\nFrecuencia de muestreo                         Búfer")}},
        {juce::String::fromUTF8("Abra uma pasta de áudios ou um projeto .zlplay"), {"Open an audio folder or a .zlplay project", "Abre una carpeta de audio o un proyecto .zlplay"}},
        {juce::String::fromUTF8("Protótipo independente · nenhum projeto será gravado"), {juce::String::fromUTF8("Independent prototype · projects are read-only"), juce::String::fromUTF8("Prototipo independiente · proyectos de solo lectura")}},
        {juce::String::fromUTF8("Dispositivo aplicado · sessão pausada"), {juce::String::fromUTF8("Device applied · playback paused"), juce::String::fromUTF8("Dispositivo aplicado · reproducción pausada")}},
        {juce::String::fromUTF8("Pasta com os áudios da música"), {"Folder with song audio files", juce::String::fromUTF8("Carpeta con los audios de la canción")}},
        {"Projeto ZLPlay", {"ZLPlay project", "Proyecto ZLPlay"}}, {juce::String::fromUTF8("Abrindo áudios..."), {"Opening audio...", "Abriendo audio..."}},
        {juce::String::fromUTF8("Sua música, em uma interface nativa."), {"Your music, in a native interface.", juce::String::fromUTF8("Tu música, en una interfaz nativa.")}},
        {"faixas", {"tracks", "pistas"}}, {"Teste", {"Test", "Prueba"}}, {"NATIVO  /  TESTE", {"NATIVE  /  TEST", "NATIVO  /  PRUEBA"}},
        {juce::String::fromUTF8("Áudio não encontrado: "), {"Audio not found: ", "Audio no encontrado: "}},
        {juce::String::fromUTF8("Formato não suportado: "), {"Unsupported format: ", "Formato no compatible: "}},
        {juce::String::fromUTF8("Posição ou velocidade inválida."), {"Invalid position or playback rate.", juce::String::fromUTF8("Posición o velocidad no válida.")}},
        {juce::String::fromUTF8("Trecho sem duração válida."), {"Clip has no valid duration.", juce::String::fromUTF8("El fragmento no tiene una duración válida.")}},
        {juce::String::fromUTF8("Selecione um projeto .zlplay ou uma pasta de áudios."), {"Select a .zlplay project or an audio folder.", "Selecciona un proyecto .zlplay o una carpeta de audio."}},
        {juce::String::fromUTF8("Nenhum áudio compatível foi encontrado."), {"No supported audio files were found.", "No se encontraron audios compatibles."}},
        {juce::String::fromUTF8("Projeto acima do limite deste protótipo."), {"Project exceeds this prototype's limits.", juce::String::fromUTF8("El proyecto supera los límites de este prototipo.")}},
        {juce::String::fromUTF8("Pasta de áudios · posições originais · ajustes apenas nesta sessão"), {juce::String::fromUTF8("Audio folder · original positions · session-only adjustments"), juce::String::fromUTF8("Carpeta de audio · posiciones originales · ajustes solo en esta sesión")}},
        {juce::String::fromUTF8("Projeto em leitura · protótipo de reprodução · automações, roteamento salvo e edição ainda não migrados"), {juce::String::fromUTF8("Read-only project · playback prototype · automation, saved routing and editing are not migrated yet"), juce::String::fromUTF8("Proyecto de solo lectura · prototipo de reproducción · automatizaciones, rutas guardadas y edición aún no migradas")}}
    };
    if (language.startsWithIgnoreCase("pt")) return source;
    const auto found = translations.find(source);
    return found == translations.end() ? source : language.startsWithIgnoreCase("es") ? found->second.second : found->second.first;
}
inline juce::String text(const char* source) { return text(juce::String::fromUTF8(source)); }
inline juce::String tr(const char* pt, const char* en, const char* es) { return juce::String::fromUTF8(language.startsWithIgnoreCase("pt") ? pt : language.startsWithIgnoreCase("es") ? es : en); }
}
