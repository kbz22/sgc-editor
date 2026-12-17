#include "file/map_file.hpp"
#include "defaults.hpp"
#include "program/except.hpp"
#include "sgc_extension/asset_builder.hpp"
#include "sgc_extension/runtime_builder.hpp"
#include <sgce/data/asset_deserializer.hpp>
#include <sgce/data/asset_serializer.hpp>
#include <sgce/data/package_loader.hpp>
#include <sgc/asset/mapasset.hpp>
#include <sgc/asset/tilestorageasset.hpp>
#include <sgc/asset/chunkedtilestorageasset.hpp>
#include <sgc/data/packagebuilder.hpp>
#include <sgc/data/package.hpp>
#include <fstream>
#include <variant>

using file::MapFile, sgce::MapDocumentInfo, sgce::SymbolGroupsInfo, sgce::MapEditorExternalType;

void MapFile::Open()
{
    using sgce::PackageLoader, sgce::AssetInfo;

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
        if(bytes[i] != mapFileMagic[i]) 
        {
            throw program::AssetLoadException("Invalid map file format.");
        }
    }

    sgc::data::Package package;
    if(!package.Open(std::span<uint8_t>(bytes.begin()+mapFileMagic.size(), bytes.end()))) 
    {
        throw program::AssetLoadException("Failed to open map package.");
    }

    sgc::data::AssetId mapAssetId = 0;
    sgc::data::AssetId mapDocId = 0;
    sgc::data::AssetId symbolGroupsId = 0;
    sgc::asset::MapAsset mapAsset;
    std::shared_ptr<sgce::MapDocumentInfo> mapDocInfo;
    std::shared_ptr<sgce::SymbolGroupsInfo> symbolGroupsInfo;

    PackageLoader::Load(package, [&]<class AssetT>(const AssetInfo &info, AssetT asset)
    {
        using namespace sgce;
        using namespace sgc::asset;

        if(info.id == 0)
        {
            return;
        }

        if constexpr (std::same_as<AssetT, ExternalAsset>)
        {
            auto mapEditorAsset = sgce::MapEditorAssetDeserializer::Get(asset);

            std::visit([&](auto &infoAsset)
                {
                    using ArgT = std::decay_t<decltype(infoAsset)>;

                    if constexpr (std::same_as<ArgT, MapDocumentInfo>)
                    {
                        mapDocId = info.id;
                        mapDocInfo = std::make_shared<MapDocumentInfo>(infoAsset);
                    }
                    else if constexpr (std::same_as<ArgT, SymbolGroupsInfo>)
                    {
                        symbolGroupsId = info.id;
                        symbolGroupsInfo = std::make_shared<SymbolGroupsInfo>(infoAsset);
                    }
                },
                mapEditorAsset
            );
        }
        else if constexpr (std::same_as<AssetT, sgc::asset::MapAsset>)
        {
            mapAsset = asset;
            mapAssetId = info.id;
        }
    });

    if(mapAssetId == 0) {
        throw program::AssetLoadException("Map asset not found in package.");
    }

    if(mapDocId == 0) {
        throw program::AssetLoadException("Map document asset not found in package.");
    }

    if(symbolGroupsId == 0) 
    {
        // no symbol group were found in the package 
        // use old method of building the document without symbol groups
        m_document = sgc::asset::RuntimeBuilder<file::MapDocument>::Build(
            *mapDocInfo,
            mapAsset
        );
    }
    else
    {
        m_document = sgc::asset::RuntimeBuilder<file::MapDocument>::Build(
            *mapDocInfo,
            mapAsset,
            *symbolGroupsInfo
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

    auto symbolGroupsId = m_document->GetSymbolGroupsAssetId();
    if(symbolGroupsId != 0)
    {
        packageBuilder.AddAsset(
            symbolGroupsId,
            sgc::data::AssetType::External,
            sgc::asset::AssetSerializer<SymbolGroupsInfo>::Serialize(
                sgc::asset::AssetBuilder<SymbolGroupsInfo, file::MapDocument>::Build(*m_document)
            )
        );
    }   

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

void MapFile::Close()
{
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