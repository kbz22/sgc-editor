#pragma once

#include "file/map_document.hpp"
#include "file/tileset_document.hpp"
#include <sgce/data/document_info.hpp>
#include <sgc/asset/mapasset.hpp>

namespace sgc::asset 
{
    using sgce::MapDocumentInfo, sgce::TilesetDocumentInfo, sgce::SymbolGroupsInfo;

    template<class RuntimeT>
    struct RuntimeBuilder;

    template<>
    struct RuntimeBuilder<file::MapDocument> 
    {
        static std::unique_ptr<file::MapDocument> Build(const MapDocumentInfo& info, const sgc::asset::MapAsset& asset);
        static std::unique_ptr<file::MapDocument> Build(const MapDocumentInfo& info, const sgc::asset::MapAsset& asset, const SymbolGroupsInfo& symbolGroups);
    };

    template<>
    struct RuntimeBuilder<file::TilesetDocument> 
    {
        static std::unique_ptr<file::TilesetDocument> Build(const TilesetDocumentInfo& info);
    };

}