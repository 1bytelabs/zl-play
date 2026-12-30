#pragma once
#include "Project.h"
#include <set>
namespace nativeui {
inline Array<File> audioDirectories(const File& root){
    Array<File> result;
    for(auto& file:root.findChildFiles(File::findFiles,true,"*.wav;*.mp3;*.flac;*.ogg;*.aif;*.aiff"))
        result.addIfNotAlreadyThere(file.getParentDirectory());
    result.sort();
    return result;
}
inline File importAudioArchive(const File& archive,const File& parent,std::atomic<bool>& cancelled,std::function<void(double)> progress={}){
    ZipFile zip(archive);if(zip.getNumEntries()<1||zip.getNumEntries()>10000)throw std::runtime_error(tr("ZIP vazio ou com arquivos demais.","The ZIP is empty or contains too many files.","El ZIP está vacío o contiene demasiados archivos.").toStdString());
    std::set<String> names;int64 bytes=0;for(int i=0;i<zip.getNumEntries();++i){auto* entry=zip.getEntry(i);auto name=entry->filename.replace("\\","/");auto parts=StringArray::fromTokens(name,"/","");if(entry->isSymbolicLink||name.isEmpty()||name.length()>2000||name.startsWithChar('/')||name.containsChar(':')||parts.contains("..")||entry->uncompressedSize<0||!names.insert(name.toLowerCase()).second)throw std::runtime_error(tr("O ZIP contém um caminho inválido.","The ZIP contains an invalid path.","El ZIP contiene una ruta no válida.").toStdString());bytes+=entry->uncompressedSize;if(bytes>int64(64)*1024*1024*1024)throw std::runtime_error("ARCHIVE_TOO_LARGE");}
    if(parent.getBytesFreeOnVolume()>0&&bytes>parent.getBytesFreeOnVolume())throw std::runtime_error(tr("Espaço insuficiente para importar o ZIP.","Not enough space to import the ZIP.","No hay espacio suficiente para importar el ZIP.").toStdString());auto root=parent.getNonexistentChildFile(File::createLegalFileName(archive.getFileNameWithoutExtension()),"",false);if(root.createDirectory().failed())throw std::runtime_error("ARCHIVE_DIRECTORY_FAILED");
    try{char buffer[65536];int64 done=0;for(int i=0;i<zip.getNumEntries();++i){if(cancelled)throw std::runtime_error("IMPORT_CANCELLED");auto* entry=zip.getEntry(i);auto name=entry->filename.replace("\\","/");auto target=root.getChildFile(name);if(!target.isAChildOf(root))throw std::runtime_error("ARCHIVE_INVALID_PATH");if(name.endsWithChar('/')){if(target.createDirectory().failed())throw std::runtime_error("ARCHIVE_DIRECTORY_FAILED");continue;}if(target.getParentDirectory().createDirectory().failed())throw std::runtime_error("ARCHIVE_DIRECTORY_FAILED");std::unique_ptr<InputStream> input(zip.createStreamForEntry(i));auto output=target.createOutputStream();if(!input||!output||output->failedToOpen())throw std::runtime_error("ARCHIVE_IO_FAILED");int64 written=0;while(written<entry->uncompressedSize){if(cancelled)throw std::runtime_error("IMPORT_CANCELLED");int count=input->read(buffer,int(std::min<int64>(sizeof(buffer),entry->uncompressedSize-written)));if(count<=0||!output->write(buffer,size_t(count)))throw std::runtime_error("ARCHIVE_IO_FAILED");written+=count;done+=count;if(progress)progress(bytes>0?double(done)/bytes:1.);}output->flush();if(output->getStatus().failed())throw std::runtime_error("ARCHIVE_IO_FAILED");}if(progress)progress(1);return root;}
    catch(...){if(root.isAChildOf(parent)&&root.getParentDirectory()==parent)root.deleteRecursively();throw;}
}
}
