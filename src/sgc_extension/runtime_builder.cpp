#include "sgc_extension/runtime_builder.hpp"
#include <sgc/asset/chunkedtilestorageasset.hpp>
#include <sgc/data/chunkedtilestorage.hpp>
#include <sgc/data/runtimebuilder.hpp>

std::unique_ptr<file::MapDocument> sgc::asset::RuntimeBuilder<file::MapDocument>::Build(const file::MapDocumentInfo& info, const sgc::asset::MapAsset& mapAsset, const file::SymbolGroupsInfo& symbolGroups)
{
    auto document = std::make_unique<file::MapDocument>(
        info.name,
        mapAsset.tilesetId,
        info.mapAssetId,
        info.symbolGroupsAssetId
    );

    sgc::data::RuntimeBuilderContext rbContext{};
    auto layerManager = document->GetLayerManager();
    auto layers = std::vector<sgc::asset::MapLayerAsset>(
        mapAsset.layers.rbegin(),
        mapAsset.layers.rend()
    );
    for(const auto &layerAsset : layers)
    {
        using sgc::data::RuntimeBuilder, sgc::asset::ChunkedTileStorageAsset, sgc::data::ChunkedTileStorage, sgc::data::ITileStorage;

        std::shared_ptr<ITileStorage> tileStorage;

        if(std::holds_alternative<ChunkedTileStorageAsset>(layerAsset.tileStorage)) 
        {
            auto &chunkedStorage = std::get<ChunkedTileStorageAsset>(layerAsset.tileStorage);
            tileStorage = std::static_pointer_cast<ITileStorage>(RuntimeBuilder<ChunkedTileStorageAsset>::Build(chunkedStorage, rbContext));
        }
        else 
        {
            throw std::runtime_error("Unknown tile storage type");
        }

        program::LayerItem layerItem = {
            tileStorage,
            layerAsset.name,
            true,
            255
        };

        layerManager->AddLayer(layerItem);
    }

    auto symbolManager = document->GetSymbolManager();
    symbolManager->LoadSymbolGroups(symbolGroups);

    return std::move(document);
}

std::unique_ptr<file::MapDocument> sgc::asset::RuntimeBuilder<file::MapDocument>::Build(const file::MapDocumentInfo& info, const sgc::asset::MapAsset& mapAsset)
{
    auto document = std::make_unique<file::MapDocument>(
        info.name,
        mapAsset.tilesetId,
        info.mapAssetId
    );

    sgc::data::RuntimeBuilderContext rbContext{};
    auto layerManager = document->GetLayerManager();
    for(const auto &layerAsset : mapAsset.layers) 
    {
        using sgc::data::RuntimeBuilder, sgc::asset::ChunkedTileStorageAsset, sgc::data::ChunkedTileStorage, sgc::data::ITileStorage;

        std::shared_ptr<ITileStorage> tileStorage;

        if(std::holds_alternative<ChunkedTileStorageAsset>(layerAsset.tileStorage)) 
        {
            auto &chunkedStorage = std::get<ChunkedTileStorageAsset>(layerAsset.tileStorage);
            tileStorage = std::static_pointer_cast<ITileStorage>(RuntimeBuilder<ChunkedTileStorageAsset>::Build(chunkedStorage, rbContext));
        }
        else 
        {
            throw std::runtime_error("Unknown tile storage type");
        }

        program::LayerItem layerItem = {
            tileStorage,
            layerAsset.name,
            true,
            255
        };

        layerManager->AddLayer(layerItem);
    }

    return std::move(document);
}

std::unique_ptr<file::TilesetDocument> sgc::asset::RuntimeBuilder<file::TilesetDocument>::Build(const file::TilesetDocumentInfo& info)
{
    return std::make_unique<file::TilesetDocument>(
        info.name,
        info.tilesetAssetId,
        info.imageAssetId
    );
}