#ifndef CLIP_H
#define CLIP_H

#include <vector>
#include <string>

#include "transformTrack.hxx"

namespace deimos
{
    class Clip
    {
    public:
        Clip();
        ~Clip() {}

        uint getIdAtIndex(uint index);
        void setIdAtIndex(uint idx, uint id);
        uint size();
        float sample(class Pose &outPose, float inTime);
        void ReCalculateDuartion();

        std::string &GetName();
        void SetName(const std::string &inNewName);
        float GetDuration();
        float GetStartTime();
        float GetEndTime();
        bool GetLooping();
        void SetLooping(bool inLooping);

        void resize(size_t newSize);

        TransformTrack &getTrack(size_t index);
        std::vector<TransformTrack> &getTracks();

    private:
        std::string name;
        float startTime;
        float endTime;
        bool looping;
        std::vector<TransformTrack> tracks;

        float adjustTimeToFitRange(float time);
    };
}
#endif
