#include "track.hxx"
#include <cstring>
#include <cmath>

namespace deimos
{

    namespace TrackHelpers
    {
        inline float interpolate(float a, float b, float c)
        {
            return (1.0 - c) * a + c * b;
        }
        inline Vec3f interpolate(const Vec3f &a, const Vec3f &b, float c)
        {
            return lerp(a, b, c);
        }
        inline Quat interpolate(Quat &a, Quat &b, float c)
        {
            Quat result = mix(a, b, c);

            if (dot(a, b) < 0.0)
            {
                result = mix(a, -1.0 * b, c);
            }

            return result.unit();
        }

        inline float AdjustHermiteResult(float f) { return f; }
        inline Vec3f AdjustHermiteResult(const Vec3f &v) { return v; }
        inline Quat AdjustHermiteResult(Quat &q) { return q.unit(); }

        inline void Neighborhood(const float &a, float &b) {}
        inline void Neighborhood(const Vec3f &a, Vec3f &b) {}
        inline void Neighborhood(const Quat &a, Quat &b)
        {
            if (dot(a, b) < 0)
            {
                b = -1.0 * b;
            }
        }
    }; // namespace TrackHelpers

    template <typename T, size_t N>
    unsigned int Track<T, N>::size()
    {
        return frames.size();
    }

    template <typename T, size_t N>
    float Track<T, N>::getStartTime()
    {
        return frames[0].time;
    }

    template <typename T, size_t N>
    float Track<T, N>::getEndTime()
    {
        return frames[frames.size() - 1].time;
    }

    template <typename T, size_t N>
    T Track<T, N>::sample(float time, bool looping)
    {
        if (interpolation == Interpolation::Constant)
        {
            return sampleConst(time, looping);
        }
        else if (interpolation == Interpolation::Linear)
        {
            return sampleLinear(time, looping);
        }
        else
        {
            return sampleCubic(time, looping);
        }
    }

    template <typename T, size_t N>
    T Track<T, N>::hermite(float t, const T &p1, const T &s1, const T &_p2, const T &s2)
    {
        float tt = t * t;

        float ttt = tt * t;
        T p2 = _p2;
        TrackHelpers::Neighborhood(p1, p2);
        float h1 = 2.0f * ttt - 3.0f * tt + 1.0f;
        float h2 = -2.0f * ttt + 3.0f * tt;
        float h3 = ttt - 2.0f * tt + t;
        float h4 = ttt - tt;
        T result = p1 * h1 + p2 * h2 + s1 * h3 + s2 * h4;
        return TrackHelpers::AdjustHermiteResult(result);
    }

    // Last key at or before `time`. Looping is handled by the Clip, so tracks only clamp.
    template <typename T, size_t N>
    size_t Track<T, N>::frameIndex(float time, bool)
    {
        for (size_t i = this->frames.size(); i-- > 0;)
            if (time >= this->frames[i].time)
                return i;

        return 0;
    }

    template <typename T, size_t N>
    float Track<T, N>::adjustToFitTrack(float time, bool looping)
    {

        size_t size = this->frames.size();

        if (size < 1)
        {
            return 0.0;
        }

        float startTime = this->getStartTime();
        float endTime = this->getEndTime();
        float difference = endTime - startTime;

        if (difference <= 0.0)
        {
            return 0.0;
        }

        if (looping)
        {
            time = fmodf(time - startTime, difference);
            if (time < 0.0)
            {
                time += difference;
            }
            time += startTime;
        }
        else
        {
            if (time <= startTime)
            {
                time = startTime;
            }
            if (time >= endTime)
            {
                return endTime;
            }
        }

        return time;
    }

    template <>
    float Track<float, 1>::cast(float *value) { return value[0]; }
    template <>
    Vec3f Track<Vec3f, 3>::cast(float *value)
    {
        return Vec3f(value[0], value[1], value[2]);
    }
    template <>
    Quat Track<Quat, 4>::cast(float *value)
    {
        Quat r = Quat(value[0], value[1], value[2], value[3]);
        return r.unit();
    }

    template <typename T, size_t N>
    T Track<T, N>::sampleConst(float time, bool looping)
    {
        if (this->frames.empty())
            return T();

        return this->cast(&this->frames[this->frameIndex(time, looping)].m_value[0]);
    }

    template <typename T, size_t N>
    T Track<T, N>::sampleLinear(float time, bool looping)
    {
        if (this->frames.empty())
            return T();

        const size_t index = this->frameIndex(time, looping);
        T start = cast(&this->frames[index].m_value[0]);

        // on the last key, or before the first: hold the value
        if (index + 1 >= this->frames.size() || time <= this->frames[index].time)
            return start;

        const float delta = this->frames[index + 1].time - this->frames[index].time;
        if (delta <= 0.0f)
            return start;

        T end = cast(&this->frames[index + 1].m_value[0]);
        return TrackHelpers::interpolate(start, end, (time - this->frames[index].time) / delta);
    }

    template <typename T, size_t N>
    T Track<T, N>::sampleCubic(float time, bool looping)
    {
        if (this->frames.empty())
            return T();

        const size_t index = this->frameIndex(time, looping);
        T point1 = cast(&this->frames[index].m_value[0]);

        if (index + 1 >= this->frames.size() || time <= this->frames[index].time)
            return point1;

        const float delta = this->frames[index + 1].time - this->frames[index].time;
        if (delta <= 0.0f)
            return point1;

        T slope1;
        T slope2;
        memcpy(&slope1, this->frames[index].m_out, N * sizeof(float));
        memcpy(&slope2, this->frames[index + 1].m_in, N * sizeof(float));
        slope1 = slope1 * delta;
        slope2 = slope2 * delta;
        T point2 = cast(&this->frames[index + 1].m_value[0]);

        return hermite((time - this->frames[index].time) / delta, point1, slope1, point2, slope2);
    }

    // instantiated last, once every member is defined
    template class Track<float, 1>;
    template class Track<Vec3f, 3>;
    template class Track<Quat, 4>;
}
