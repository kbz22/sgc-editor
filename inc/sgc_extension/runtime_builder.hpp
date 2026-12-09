#pragma once

#include <sgc/asset/mapasset.hpp>
#include "file/map_document.hpp"
#include "file/tileset_document.hpp"
#include "file/document_info.hpp"

namespace sgc::asset {

    template<class RuntimeT>
    struct RuntimeBuilder;

    template<>
    struct RuntimeBuilder<file::MapDocument> 
    {
        static std::unique_ptr<file::MapDocument> Build(const file::MapDocumentInfo& info, const sgc::asset::MapAsset& asset);
        static std::unique_ptr<file::MapDocument> Build(const file::MapDocumentInfo& info, const sgc::asset::MapAsset& asset, const file::SymbolGroupsInfo& symbolGroups);
    };

    template<>
    struct RuntimeBuilder<file::TilesetDocument> 
    {
        static std::unique_ptr<file::TilesetDocument> Build(const file::TilesetDocumentInfo& info);
    };

}