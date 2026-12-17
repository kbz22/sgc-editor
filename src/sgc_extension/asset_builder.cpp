#include "sgc_extension/asset_builder.hpp"
#include <sgc/asset/tilestorageasset.hpp>
#include <sgc/asset/chunkedtilestorageasset.hpp>

using   sgc::asset::MapAsset,
        file::MapDocument,
        sgc::asset::AssetBuilder,
        sgce::MapDocumentInfo,
        sgce::TilesetDocumentInfo,
        sgce::SymbolGroupInfo,
        sgce::SymbolGroupsInfo,
        sgc::data::ITileStorage,
        sgce::MapEditorExternalType;

MapAsset sgc::asset::AssetBuilder<MapAsset, MapDocument>::Build(const MapDocument& document) 
{
    using sgc::asset::MapLayerAsset, sgc::asset::TileStorageAsset, sgc::data::ITileStorage;

    auto layers = document.GetLayerManager()->GetLayers();

    std::vector<MapLayerAsset> layerAssets;
    layerAssets.reserve(layers.size());

    for(auto &layer : layers) {
        MapLayerAsset layerAsset = {
            layer.name,
            {},
            AssetBuilder<TileStorageAsset, ITileStorage>::Build(*layer.storage)
        };

        layerAssets.push_back(layerAsset);
    }

    MapAsset mapAsset = {
        document.GetTilesetAssetId(),
        layerAssets
    };

    return mapAsset;
}

MapDocumentInfo sgc::asset::AssetBuilder<MapDocumentInfo, MapDocument>::Build(const MapDocument& document)
{
    MapDocumentInfo documentInfo = {
        MapEditorExternalType::MapDocument,
        document.GetName(),
        document.GetMapAssetId(),
        document.GetSymbolGroupsAssetId()
    };

    return documentInfo;
}

TilesetDocumentInfo sgc::asset::AssetBuilder<TilesetDocumentInfo, file::TilesetDocument>::Build(const file::TilesetDocument& document)
{
    TilesetDocumentInfo documentInfo = {
        MapEditorExternalType::TilesetDocument,
        document.GetName(),
        document.GetImageAssetId(),
        document.GetTilesetAssetId()
    };

    return documentInfo;
}

SymbolGroupsInfo sgc::asset::AssetBuilder<SymbolGroupsInfo, MapDocument>::Build(const MapDocument& document)
{
    SymbolGroupsInfo documentInfo = {
        MapEditorExternalType::SymbolGroups,
        {}
    };

    SymbolGroupInfo groupInfo;
    auto symbolGroups = document.GetSymbolManager()->GetSymbolGroups();

    for(auto &group : symbolGroups) 
    {
        groupInfo.groupName = group.groupName;
        groupInfo.symbolSize = group.group.GetSize();
        groupInfo.positions = group.group.GetPositions();

        documentInfo.groups.push_back(groupInfo);
    }

    return documentInfo;
}