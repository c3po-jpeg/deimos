#ifndef MATRIX2x2_HXX
#define MATRIX2x2_HXX

#include "vec2.hxx"

namespace deimos
{
    struct Mat2x2
    {
        union
        {
            struct
            {
                float xx; float xy;
                float yx; float yy;
            };

            float rc[2][2];

            Vec2f rows[2];
        };

        Mat2x2()
            : xx(0.0), xy(0.0),
              yx(0.0), yy(0.0) {}

        Mat2x2(float _00, float _01,
               float _10, float _11)
            : xx(_00), xy(_01),
              yx(_10), yy(_11) {}

        Mat2x2(Vec2f row1,
               Vec2f row2)
            : rows{row1, row2} {}

        float determinant() const;
    };
}

#endif