#pragma once

#include "file/map_document.hpp"
#include "file/tileset_document.hpp"
#include <sgce/data/document_info.hpp>
#include <sgc/asset/mapasset.hpp>
#include <sgc/asset/assetbuilder.hpp>
#include <vector>

namespace sgc::asset 
{
    using sgce::MapDocumentInfo, sgce::TilesetDocumentInfo, sgce::SymbolGroupsInfo;

    template<>
    struct AssetBuilder<MapAsset, file::MapDocument> 
    {
        static MapAsset Build(const file::MapDocument& document);
    };

    template<>
    struct AssetBuilder<MapDocumentInfo, file::MapDocument>
    {
        static MapDocumentInfo Build(const file::MapDocument& document);        
    };

    template<>
    struct AssetBuilder<TilesetDocumentInfo, file::TilesetDocument>
    {
        static TilesetDocumentInfo Build(const file::TilesetDocument& document);        
    };

    template<>
    struct AssetBuilder<SymbolGroupsInfo, file::MapDocument>
    {
        static SymbolGroupsInfo Build(const file::MapDocument& document);        
    };
}