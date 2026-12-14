#pragma once

#include <sgc/math/vector.hpp>
#include <sgc/graphics/line.hpp>
#include <sgc/graphics/idrawable.hpp>
#include <sgc/graphics/color.hpp>

namespace sgc::graphics 
{
    using sgc::graphics::Color, sgc::math::fvec2;

    class MarchingAntsRectangle : public IDrawable 
    {
        private:
            fvec2 m_position;
            fvec2 m_size;
            float m_segmentLength = 4.0f;
            float m_offset = 0.0f;            
            Color m_color1{ 133, 196, 255, 255 };
            Color m_color2{ 101, 162, 220, 255 };

        public:
            MarchingAntsRectangle(fvec2 position, fvec2 size);

            void SetPosition(fvec2 position);
            void SetSize(fvec2 size);
            void SetColor(Color color1, Color color2);
            void SetOffset(float offset);

            fvec2 GetPosition() const;
            fvec2 GetSize() const;
            float GetSegmentLength() const;

            void Draw(const RenderContext& context) override;

    };

}
