#pragma once
#include "Project.h"
namespace nativeui {
inline int guideNumber(String value){
    value=words(value).trim();
    const std::vector<StringArray> numbers{{"um","one","uno"},{"dois","two","dos"},{"tres","three","tres"},{"quatro","four","cuatro"},{"cinco","five","cinco"},{"seis","six","seis"},{"sete","seven","siete"},{"oito","eight","ocho"}};
    for(size_t i=0;i<numbers.size();++i)if(numbers[i].contains(value))return int(i)+1;
    return 0;
}
inline int guideOrder(const File& file){
    auto name=words(file.getFileNameWithoutExtension()).trim();
    if(int number=guideNumber(name))return number;
    auto suffix=name.fromLastOccurrenceOf(" ",false,false);int number=guideNumber(suffix);
    if(number>0)name=name.upToLastOccurrenceOf(" ",false,false).trim();
    static const std::map<String,int> families{
        {"intro",100},{"instrumental",120},{"interludio",140},{"interlude",140},{"turnaround",160},
        {"verso",200},{"verse",200},{"pre refrao",300},{"pre chorus",300},{"pre coro",300},
        {"rampa",350},{"vamp",350},{"refrao",400},{"chorus",400},{"coro",400},{"refrain",450},
        {"pos refrao",470},{"post chorus",470},{"post coro",470},{"ponte",500},{"bridge",500},{"puente",500},
        {"solo",600},{"rap",620},{"a capela",640},{"a cappella",640},{"exortacao",660},{"exhortation",660},{"exhortacion",660},
        {"ad lib",662},{"worship freely",664},{"grande pausa",680},{"breakdown",680},{"baja intensidad",680},{"tag",700},{"repete",720},{"repetir",720},
        {"final",740},{"ending",740},{"big ending",760},{"final grande",760},{"grande final",760},{"saida",780},{"salida",780},{"out",780},
        {"all in",800},{"toda la banda",800},{"toda banda",800},{"full band",800},{"banda completa",800},{"bateria",820},{"drums",820},{"entra bateria",825},{"drums in",825},
        {"baixo",840},{"bass",840},{"bajo",840},{"guitarra",860},{"guitar",860},{"teclas",880},{"keys",880},{"teclados",880},{"teclado",880},
        {"pad",900},{"click",920},{"build",940},{"sube intensidad",940},{"cresce",940},{"crescendo",945},{"slowly build",945},{"swell",950},{"softly",960},{"suave",960},{"hold",970},{"sostener",970},{"segura",970},{"break",980},{"pausa",980},
        {"key change up",1000},{"sube tono",1000},{"sobe o tom",1000},{"key change down",1020},{"baja tono",1020},{"desce o tom",1020},{"last time",1040},{"ultima vez",1040},{"hits",1060},{"pulsos",1060},{"ataques",1060},{"canal",1080}
    };
    auto found=families.find(name);return found==families.end()?10000:found->second+number;
}
inline Array<File> orderedGuides(const File& directory){
    auto files=directory.findChildFiles(File::findFiles,false,"*.mp3;*.wav");
    std::sort(files.begin(),files.end(),[](const File& a,const File& b){int first=guideOrder(a),second=guideOrder(b);return first==second?a.getFileName().compareNatural(b.getFileName())<0:first<second;});
    return files;
}
}
