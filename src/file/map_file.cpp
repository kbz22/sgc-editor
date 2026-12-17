#include "file/map_file.hpp"
#include "defaults.hpp"
#include "program/except.hpp"
#include "sgc_extension/asset_builder.hpp"
#include "sgc_extension/runtime_builder.hpp"
#include <sgce/data/asset_deserializer.hpp>
#include <sgce/data/asset_serializer.hpp>
#include <sgc/asset/mapasset.hpp>
#include <sgc/asset/tilestorageasset.hpp>
#include <sgc/asset/chunkedtilestorageasset.hpp>
#include <sgc/data/packagebuilder.hpp>
#include <sgc/data/package.hpp>
#include <fstream>
#include <variant>

using file::MapFile, sgce::MapDocumentInfo, sgce::SymbolGroupsInfo, sgce::MapEditorExternalType;

void MapFile::Open(){

    if(m_filePath.empty()) {
        return;
    }

    std::ifstream file(m_filePath, std::ios::binary);

    if(!file.is_open()) {
        throw program::FileLoadException("Failed to open map file: " + m_filePath.string());
    }

    std::vector<uint8_t> bytes;

    file.seekg(0, std::ios::end);
    bytes.resize(static_cast<size_t>(file.tellg()));
    file.seekg(0, std::ios::beg);
    file.read(reinterpret_cast<char*>(bytes.data()), bytes.size());

    file.close();

    std::vector<uint8_t> mapFileMagic = { 'S', 'G', 'C', 'M' };

    for(int i = 0; i < mapFileMagic.size(); ++i) {
        if(bytes[i] != mapFileMagic[i]) {
            throw program::AssetLoadException("Invalid map file format.");
        }
    }

    sgc::data::Package package;
    if(!package.Open(std::span<uint8_t>(bytes.begin()+mapFileMagic.size(), bytes.end()))) {
        throw program::AssetLoadException("Failed to open map package.");
    }

    sgc::data::AssetId mapAssetId = 0;
    sgc::data::AssetId mapDocId = 0;
    sgc::data::AssetId symbolGroupsId = 0;

    for(auto &[id, entry] : package) {
        switch(entry.type)
        {
            case sgc::data::AssetType::Map:
                mapAssetId = id;
                break;

            case sgc::data::AssetType::External:
            {                
                // mapDocId = id;

                auto entryData = package.ReadAssetData(id);
                auto externalType = static_cast<sgce::MapEditorExternalType>(entryData[0]);

                switch(externalType)
                {
                    case sgce::MapEditorExternalType::MapDocument:
                        mapDocId = id;
                        break;

                    case sgce::MapEditorExternalType::SymbolGroups:
                        symbolGroupsId = id;
                        break;

                    default:
                        break;
                }
                break;
            }

            default:
                break;
        }
    }

    if(mapAssetId == 0) {
        throw program::AssetLoadException("Map asset not found in package.");
    }

    auto mapAssetBytes = package.ReadAssetData(mapAssetId);
    auto mapAsset = sgc::asset::AssetDeserializer<sgc::asset::MapAsset>::Deserialize(
        mapAssetBytes
    );

    if(mapDocId == 0) {
        throw program::AssetLoadException("Map document asset not found in package.");
    }

    auto docInfoBytes = package.ReadAssetData(mapDocId);
    auto docInfo = sgc::asset::AssetDeserializer<MapDocumentInfo>::Deserialize(
        docInfoBytes
    );

    if(symbolGroupsId == 0) 
    {
        // no symbol group were found in the package 
        // use old method of building the document without symbol groups
        m_document = sgc::asset::RuntimeBuilder<file::MapDocument>::Build(
            docInfo,
            mapAsset
        );
    }
    else
    {
        // build with symbol groups
        auto symbolGroupsBytes = package.ReadAssetData(symbolGroupsId);
        auto symbolGroupsInfo = sgc::asset::AssetDeserializer<SymbolGroupsInfo>::Deserialize(
            symbolGroupsBytes
        );

        m_document = sgc::asset::RuntimeBuilder<file::MapDocument>::Build(
            docInfo,
            mapAsset,
            symbolGroupsInfo
        );
    }

    return;
}

void MapFile::Save(){

    if(m_filePath.empty()) {
        return;
    }

    if(m_document == nullptr) {
        return;
    }
    
    sgc::data::PackageBuilder packageBuilder;

    packageBuilder.AddAsset(
        m_document->GetMapAssetId(),
        sgc::data::AssetType::Map,
        sgc::asset::AssetSerializer<sgc::asset::MapAsset>::Serialize(
            sgc::asset::AssetBuilder<sgc::asset::MapAsset, file::MapDocument>::Build(*m_document)
    ));

    packageBuilder.AddAsset(
        m_document->GetMapDocumentAssetId(),
        sgc::data::AssetType::External,
        sgc::asset::AssetSerializer<MapDocumentInfo>::Serialize(
            sgc::asset::AssetBuilder<MapDocumentInfo, file::MapDocument>::Build(*m_document)
    ));

    packageBuilder.AddAsset(
        m_document->GetSymbolGroupsAssetId(),
        sgc::data::AssetType::External,
        sgc::asset::AssetSerializer<SymbolGroupsInfo>::Serialize(
            sgc::asset::AssetBuilder<SymbolGroupsInfo, file::MapDocument>::Build(*m_document)
        )
    );

    auto packageData = packageBuilder.Build();

    // insert extra magic bytes at the beginning to identify the file as a map file
    const uint8_t mapFileMagic[4] = { 'S', 'G', 'C', 'M' };
    packageData.insert(packageData.begin(), mapFileMagic, mapFileMagic + 4);

    std::ofstream file(m_filePath, std::ios::binary);
    file.write(reinterpret_cast<const char*>(packageData.data()), packageData.size());
    file.close();

    m_document->SetDirty(false);

    return;
}

void MapFile::Close(){
    return;
}

std::wstring MapFile::GetExtension() const
{
    auto extension = m_filePath.extension().wstring();

    return (
        extension.empty() ?
        defaults::MapFileExtension.data() :
        extension
    );
}

std::wstring MapFile::GetFileName() const
{
    auto fileName = m_filePath.filename().wstring();
    return fileName;
}

std::filesystem::path MapFile::GetFilePath() const
{
    return m_filePath;
}

file::FileType MapFile::GetFileType() const
{
    return FileType::Map;
}

void MapFile::SetFilePath(const std::filesystem::path& path)
{
    m_filePath = path;
}

bool MapFile::IsDirty() const
{
    if (m_document) {
        return m_document->IsDirty();
    }
    return false;
}

bool MapFile::IsContainer() const
{
    return false;
}

bool MapFile::IsActivable() const
{
    return true;
}

std::vector<file::MapDocument*> MapFile::GetMapDocuments()
{    
    if (m_document) {
        return std::vector<MapDocument*>{ m_document.get() };
    } else {
        return std::vector<MapDocument*>{};
    }
}

std::optional<file::MapDocument*> MapFile::GetMapDocument(size_t index)
{
    if (m_document && index == 0) 
    {
        return m_document.get();
    }
    else
    {
        return std::nullopt;
    }
}

std::vector<file::TilesetDocument*> MapFile::GetTilesetDocuments()
{
    return std::vector<TilesetDocument*>{};
}

std::optional<file::TilesetDocument*> MapFile::GetTilesetDocument([[maybe_unused]] size_t index)
{
    return std::nullopt;
}

std::vector<file::IDocument*> MapFile::GetDocuments()
{
    if (m_document) {
        return std::vector<IDocument*>{
            reinterpret_cast<IDocument*>(m_document.get())
        };
    } else {
        return std::vector<IDocument*>{};
    }
}

std::optional<file::IDocument*> MapFile::GetDocument(size_t index)
{
    if (m_document && index == 0) 
    {
        return reinterpret_cast<IDocument*>(m_document.get());
    }
    else
    {
        return std::nullopt;
    }
}

void MapFile::RegisterOnSetDirtyCallback(std::function<void(MapDocument*, bool)> callback)
{
    if (m_document) {
        m_document->RegisterOnSetDirtyCallback(callback);
    }
}

std::optional<size_t> MapFile::GetDocumentIndex(IDocument *document)
{
    if(document == m_document.get())
        return {0};

    return std::nullopt;
}