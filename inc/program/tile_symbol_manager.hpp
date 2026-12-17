#pragma once

#include "program/tile_symbol_gorup.hpp"
#include "program/sgc_tileset.hpp"
#include <sgce/data/document_info.hpp>
#include <map>
#include <string>

namespace program
{
    using sgce::SymbolGroupsInfo;

    struct TileSymbolEntry
    {
        std::wstring groupName;        
        TileSymbolGroup group;
    };

    class TileSymbolManager
    {
        private:
            std::vector<TileSymbolEntry> m_tileSymbolGroups;
            size_t m_currentGroupIndex;

        public:
            void CreateSymbolGroup(std::wstring groupName, const sgc::tile::TileSize2D &symbolSize, const std::vector<sgc::tile::TilePosition2D> &positions);
            void LoadSymbolGroups(const SymbolGroupsInfo &symbolGroupsInfo);
            std::vector<TileSymbolEntry> ClearSymbolGroups();

            std::vector<TileSymbolEntry> GetSymbolGroups() const;
            bool IsEmpty() const;
            TileSymbolGroup* PeekSymbolGroup();
            TileSymbolGroup* NextSymbolGroup();
    };
}