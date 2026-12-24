#include "clip.hxx"
#include "../math/headers/transform.hxx"
#include "pose.hxx"
#include "transformTrack.hxx"
#include <cmath>

namespace deimos
{
    Clip::Clip() : name("none"), startTime(0.0), endTime(0.0), looping(true) {}

    float Clip::sample(Pose &outPose, float inTime)
    {
        if (this->GetDuration() == 0.0)
        {
            return 0.0;
        }

        float time = inTime;
        time = this->adjustTimeToFitRange(time);

        uint size = this->tracks.size();
        for (uint i = 0; i < size; ++i)
        {
            uint j = (uint)this->tracks[i].getId();
            Transform local    = outPose.getLocalTransform((size_t)j);
            Transform animated = this->tracks[i].sample(local, time, this->looping);
            outPose.setLocalTransform((size_t)j, animated);
        }
        return time;
    }

    float Clip::adjustTimeToFitRange(float time)
    {
        if (this->looping)
        {
            const float duration = this->GetDuration();
            if (duration <= 0.0f)
                return 0.0f;

            time = std::fmod(time - this->startTime, duration);
            if (time < 0.0f)
                time += duration;

            return time + this->startTime;
        }

        if (time < this->startTime) return this->startTime;
        if (time > this->endTime)   return this->endTime;
        return time;
    }

    void Clip::ReCalculateDuartion()
    {
        this->startTime = 0.0f;
        this->endTime   = 0.0f;
        bool isSet      = false;

        for (auto &track : this->tracks)
        {
            if (!track.isValid())
                continue;

            const float start = track.getStartTime();
            const float end   = track.getEndTime();

            if (!isSet || start < this->startTime) this->startTime = start;
            if (!isSet || end   > this->endTime)   this->endTime   = end;
            isSet = true;
        }
    }

    TransformTrack &Clip::getTrack(size_t index)
    {
        return this->tracks[index];
    }

    std::vector<TransformTrack> &Clip::getTracks()
    {
        return this->tracks;
    }

    uint Clip::getIdAtIndex(uint index)
    {
        return (uint)this->tracks[index].getId();
    }

    void Clip::resize(size_t newSize)
    {
        this->tracks.resize(newSize, TransformTrack());
    }

    uint  Clip::size()         { return (uint)this->tracks.size(); }
    float Clip::GetDuration()  { return this->endTime - this->startTime; }
    float Clip::GetStartTime() { return this->startTime; }
    float Clip::GetEndTime()   { return this->endTime; }
    bool  Clip::GetLooping()   { return this->looping; }

    std::string &Clip::GetName() { return this->name; }
    void Clip::SetName(const std::string &inNewName) { this->name = inNewName; }

    void Clip::setIdAtIndex(uint index, uint id)
    {
        return this->tracks[index].setId((size_t)id);
    }
    void Clip::SetLooping(bool inLooping) { this->looping = inLooping; }
}