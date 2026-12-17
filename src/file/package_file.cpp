#include "file/package_file.hpp"
#include "file/package_document.hpp"
#include "program/except.hpp"
#include "sgc_extension/asset_builder.hpp"
#include "sgc_extension/runtime_builder.hpp"
#include <sgce/data/asset_deserializer.hpp>
#include <sgce/data/asset_serializer.hpp>
#include <sgc/graphics/tileset.hpp>
#include <sgc/graphics/image.hpp>
#include <sgc/asset/assets.hpp>
#include <sgc/data/package.hpp>
#include <sgc/data/packagebuilder.hpp>
#include <sgc/data/assetdispatch.hpp>
#include <fstream>

using   file::PackageFile,
        sgc::asset::AssetDeserializer,
        sgc::asset::AssetSerializer,
        sgce::MapDocumentInfo,
        sgce::TilesetDocumentInfo,
        sgce::SymbolGroupsInfo,
        sgce::MapEditorExternalType;

PackageFile::PackageFile(std::wstring name, AssetManager& assetManager) :
    m_name(std::move(name)),
    m_assetManager(assetManager)
{
    auto packageDocument = std::make_unique<PackageDocument>(*this);
    m_documents.push_back(std::move(packageDocument));
}

void PackageFile::AddMapDocument(std::unique_ptr<MapDocument> mapDocument)
{    
    m_mapDocuments.push_back(mapDocument.get());

    std::unique_ptr<IDocument> doc = std::move(mapDocument);    
    m_documents.push_back(std::move(doc));

    m_fileAdded = true;
}

void PackageFile::AddTilesetDocument(std::unique_ptr<TilesetDocument> tilesetDocument)
{
    m_tilesetDocuments.push_back(tilesetDocument.get());

    std::unique_ptr<IDocument> doc = std::move(tilesetDocument);
    m_documents.push_back(std::move(doc));
    
    m_fileAdded = true;
}

template<class AssetT>
void handleAsset(sgc::data::Package &package, file::AssetManager &assetManager, sgc::asset::AssetId id)
{
    auto asset = AssetDeserializer<AssetT>::Deserialize(
        package.ReadAssetData(id)
    );

    assetManager.AddAsset<AssetT>(
        id,
        std::make_shared<AssetT>(std::move(asset))
    );
};

void PackageFile::Open()
{
    if(m_package == nullptr)
    {
        m_package = std::make_unique<sgc::data::Package>();
    }

    if(!m_package->Open(m_filePath))
    {
        throw program::AssetLoadException("PackageFile::Open(): failed to open package file: " + m_filePath.string());
    }

    std::vector<MapDocumentInfo> mapDocumentInfos{};
    std::vector<TilesetDocumentInfo> tilesetDocumentInfos{};
    std::vector<SymbolGroupsInfo> symbolGroupsInfos{};

    auto handleExternalAsset = [&](MapEditorExternalType editorDataType, std::vector<uint8_t> &entryData)
    {
        switch(editorDataType)
        {
            default:
                return false;

            case MapEditorExternalType::MapDocument:
            {
                mapDocumentInfos.push_back(
                    AssetDeserializer<MapDocumentInfo>::Deserialize(entryData)
                );
                break;
            }

            case MapEditorExternalType::TilesetDocument:
            {
                tilesetDocumentInfos.push_back(
                    AssetDeserializer<TilesetDocumentInfo>::Deserialize(entryData)
                );
                break;
            }

            case MapEditorExternalType::SymbolGroups:
            {
                symbolGroupsInfos.push_back(
                    AssetDeserializer<SymbolGroupsInfo>::Deserialize(entryData)
                );
                break;
            }
        }

        return true;
    };

    sgc::asset::PackageVersionDependent::packageVersion = m_package->GetVersion();    

    for(auto &[id, entry] : *m_package)
    {
        using sgc::data::AssetType;
        using namespace sgc::asset;

        switch(PackageVersionDependent::packageVersion)
        {
            case 1:
            {
                switch(entry.type)
                {
                    case static_cast<AssetType>(1U): // v1 map
                    {
                        handleAsset<sgc::asset::MapAsset>(*m_package, m_assetManager, id);
                        break;
                    }

                    case static_cast<AssetType>(2U): // v1 tileset
                    {
                        handleAsset<sgc::asset::TilesetAsset>(*m_package, m_assetManager, id);
                        break;
                    }

                    case static_cast<AssetType>(3U): // v1 texture
                    {
                        handleAsset<sgc::asset::ImageAsset>(*m_package, m_assetManager, id);
                        break;
                    }
                        
                    case static_cast<AssetType>(4U): // v1 external
                    {
                        auto entryData = m_package->ReadAssetData(id);
                        auto externalType = static_cast<MapEditorExternalType>(entryData[0] + 1); // editor data type used to start at 0 but I changed it to 1
                        if(!handleExternalAsset(externalType, entryData))
                        {
                            handleAsset<sgc::asset::ExternalAsset>(*m_package, m_assetManager, id);   
                        }
                        break;
                    }

                    default:
                    {
                        handleAsset<sgc::asset::UnknownAsset>(*m_package, m_assetManager, id);
                    }
                }
                break;
            }
            
            case 2:
            {
                switch(entry.type)
                {
                    case static_cast<AssetType>(1U): // v2 map value
                    {
                        handleAsset<MapAsset>(*m_package, m_assetManager, id);
                        break;
                    }

                    case static_cast<AssetType>(2U): // v2 tileset value
                    {
                        handleAsset<TilesetAsset>(*m_package, m_assetManager, id);
                        break;
                    }

                    case static_cast<AssetType>(3U): // v2 texture value
                    {
                        handleAsset<ImageAsset>(*m_package, m_assetManager, id);
                        break;
                    }

                    case static_cast<AssetType>(4U): // v2 metadata value
                    {
                        handleAsset<AssetMetadata>(*m_package, m_assetManager, id);
                        break;
                    }
                        
                    case static_cast<AssetType>(5U): // v2 external value
                    {
                        auto entryData = m_package->ReadAssetData(id);
                        auto externalType = static_cast<MapEditorExternalType>( (static_cast<uint16_t>(entryData[1]) << 8) | static_cast<uint16_t>(entryData[0]) );
                        handleExternalAsset(externalType, entryData);
                        break;
                    }

                    default:
                        continue;                
                }
            }

            default:
            {
                switch(entry.type)
                {
                    default:
                    {
                        sgc::data::AssetDispatch(entry.type, [&](auto tag)
                        {
                            using PtrT = typename decltype(tag)::type;
                            using T = typename PtrT::element_type;

                            handleAsset<T>(*m_package, m_assetManager, id);
                        });
                        break;
                    }
                        
                    case AssetType::External:
                    {
                        auto entryData = m_package->ReadAssetData(id);
                        auto editorMagic = entryData[0];
                        auto externalType = static_cast<MapEditorExternalType>(entryData[1]);

                        if(editorMagic == sgce::g_mapEditorMagic)
                        {
                            handleExternalAsset(externalType, entryData);
                        }                        
                        break;
                    }
                }
            }
        }
    }

    for(const auto& mapDocInfo : mapDocumentInfos) 
    {
        if(mapDocInfo.symbolGroupsAssetId != 0)
        {
            auto symbolGroupsBytes = m_package->ReadAssetData(mapDocInfo.symbolGroupsAssetId);
            auto symbolGroupsInfo = AssetDeserializer<SymbolGroupsInfo>::Deserialize(
                symbolGroupsBytes
            );

            AddMapDocument(
                sgc::asset::RuntimeBuilder<file::MapDocument>::Build(
                    mapDocInfo,
                    *m_assetManager.GetAsset<sgc::asset::MapAsset>(mapDocInfo.mapAssetId),
                    symbolGroupsInfo
            ));
        }
        else
        {
            AddMapDocument(
                sgc::asset::RuntimeBuilder<file::MapDocument>::Build(
                    mapDocInfo,
                    *m_assetManager.GetAsset<sgc::asset::MapAsset>(mapDocInfo.mapAssetId)
            ));
        }      
    }

    for(const auto& tilesetDocInfo : tilesetDocumentInfos) 
    {
        AddTilesetDocument(
            sgc::asset::RuntimeBuilder<file::TilesetDocument>::Build(
                tilesetDocInfo
        ));
    }

    m_fileAdded = false;
}

void PackageFile::Save()
{
    std::vector<uint8_t> bytes{};

    sgc::data::PackageBuilder packageBuilder = (m_package == nullptr) ?
        sgc::data::PackageBuilder{} :
        sgc::data::PackageBuilder{*m_package};
    
    for(const auto& mapDoc : m_mapDocuments) 
    {
        packageBuilder.AddAsset(
            mapDoc->GetMapAssetId(),
            sgc::data::AssetType::Map,
            AssetSerializer<sgc::asset::MapAsset>::Serialize(
                sgc::asset::AssetBuilder<sgc::asset::MapAsset, file::MapDocument>::Build(*mapDoc)
        ));

        packageBuilder.AddAsset(
            mapDoc->GetMapDocumentAssetId(),
            sgc::data::AssetType::External,
            AssetSerializer<MapDocumentInfo>::Serialize(
                sgc::asset::AssetBuilder<MapDocumentInfo, file::MapDocument>::Build(*mapDoc)
        ));
    
        auto symbolGroupsId = mapDoc->GetSymbolGroupsAssetId();
        if(symbolGroupsId != 0)
        {
            packageBuilder.AddAsset(
                symbolGroupsId,
                sgc::data::AssetType::External,
                AssetSerializer<SymbolGroupsInfo>::Serialize(
                    sgc::asset::AssetBuilder<SymbolGroupsInfo, file::MapDocument>::Build(*mapDoc)
            ));
        }        

        //! When I tried to serialize the asset directly like above this would crash
        // with the BinaryWriter being corrupted(?) - it contained data before being intiialized
        // Doing it like this seems to work, so I leave it to investigate later
        auto metaAsset = mapDoc->GenerateMetadataAsset();
        auto serializedAsset = AssetSerializer<sgc::asset::AssetMetadata>::Serialize(
                metaAsset
        );
        packageBuilder.AddAsset(
            mapDoc->GetMetadataAssetId(),
            sgc::data::AssetType::Metadata,
            serializedAsset
        );
    }

    for(const auto& tilesetDoc : m_tilesetDocuments) 
    {
        // PackageBuilder uses a std::unordered_map internally, so adding the same asset multiple times will overwrite the previous
        //! if need be there might be a check here to only dump an image to the package once, since they contain the most data
        auto imageId = tilesetDoc->GetImageAssetId();
        packageBuilder.AddAsset(
            imageId,
            sgc::data::AssetType::Texture,
            AssetSerializer<sgc::asset::ImageAsset>::Serialize(
                *m_assetManager.GetAsset<sgc::asset::ImageAsset>(imageId)
            )
        );

        auto tilesetId = tilesetDoc->GetTilesetAssetId();
        packageBuilder.AddAsset(
            tilesetId,
            sgc::data::AssetType::Tileset,
            AssetSerializer<sgc::asset::TilesetAsset>::Serialize(
                *m_assetManager.GetAsset<sgc::asset::TilesetAsset>(tilesetId)
            )
        );
        
        packageBuilder.AddAsset(
            tilesetDoc->GetTilesetDocumentAssetId(),
            sgc::data::AssetType::External,
            AssetSerializer<TilesetDocumentInfo>::Serialize(
                sgc::asset::AssetBuilder<TilesetDocumentInfo, file::TilesetDocument>::Build(*tilesetDoc)
        ));

        auto metaAsset = tilesetDoc->GenerateMetadataAsset();
        auto serializedAsset = AssetSerializer<sgc::asset::AssetMetadata>::Serialize(
                metaAsset
        );
        packageBuilder.AddAsset(
            tilesetDoc->GetMetadataAssetId(),
            sgc::data::AssetType::Metadata,
            serializedAsset
        );
    }

    auto packageData = packageBuilder.Build();

    std::ofstream outFile(m_filePath, std::ios::binary);
    if(outFile.is_open()) {
        outFile.write(reinterpret_cast<char*>(packageData.data()), packageData.size());
        outFile.close();
    }

    for(auto &mapDoc : m_mapDocuments) {
        mapDoc->SetDirty(false);
    }
    m_fileAdded = false;

    return;
}

void PackageFile::Close()
{
    //! I don't think PackageFile needs to do anything on close. I'm not even sure if this method is necessary for any file?
}

std::wstring PackageFile::GetExtension() const
{
    auto extension = m_filePath.extension().wstring();

    return (
        extension.empty() ?
        PackageFileExtension.data() :
        extension
    );
}

std::wstring PackageFile::GetFileName() const
{
    return m_filePath.filename().wstring();
}

std::filesystem::path PackageFile::GetFilePath() const
{
    return m_filePath;
}

bool PackageFile::IsDirty() const
{
    if(m_fileAdded) {
        return true;
    }

    for(const auto& mapDoc : m_mapDocuments) {
        if(mapDoc->IsDirty()) {
            return true;
        }
    }

    return false;
}

bool PackageFile::IsContainer() const
{
    return true;
}

bool PackageFile::IsActivable() const
{
    return false;
}

file::FileType PackageFile::GetFileType() const
{
    return FileType::Package;
}

file::ListableType PackageFile::GetListableType() const
{
    return ListableType::PackageFile;
}

void PackageFile::SetFilePath(const std::filesystem::path& path)
{
    m_filePath = path;
}

std::vector<file::MapDocument*> PackageFile::GetMapDocuments()
{
    return m_mapDocuments;
}

std::optional<file::MapDocument*> PackageFile::GetMapDocument(size_t index)
{
    if(index < m_mapDocuments.size() && index >= 0) {
        return m_mapDocuments[index];
    }
    return std::nullopt;
}

std::vector<file::TilesetDocument*> PackageFile::GetTilesetDocuments()
{
    return m_tilesetDocuments;
}

std::optional<file::TilesetDocument*> PackageFile::GetTilesetDocument(size_t index)
{
    // I'm refactoring this out and using generic interface for global indexes now, which makes sense not sure why I decided not to do that from the get-go
    if(index < m_tilesetDocuments.size() && index >= 0) {
        return m_tilesetDocuments[index];
    }
    return std::nullopt;
}

std::vector<file::IDocument*> PackageFile::GetDocuments()
{
    std::vector<IDocument*> documents{};
    for(auto &doc : m_documents) {
        documents.push_back(doc.get());
    }
    return documents;
}

std::optional<file::IDocument*> PackageFile::GetDocument(size_t index)
{
    if(index < m_documents.size() && index >= 0) {
        return m_documents[index].get();
    }    
    return std::nullopt;
}

const std::wstring& PackageFile::GetName() const
{
    return m_name;
}

void PackageFile::RegisterOnSetDirtyCallback(std::function<void(MapDocument*, bool)> callback)
{
    for(auto &mapDoc : m_mapDocuments) {
        mapDoc->RegisterOnSetDirtyCallback(callback);
    }
}

std::optional<size_t> PackageFile::GetDocumentIndex(IDocument *document)
{    
    auto documentCount = m_documents.size();
    for(int i = 0; i < documentCount; i++)
    {
        if(m_documents[i].get() == document)
        {
            return {i};
        }
    }

    return std::nullopt;
}