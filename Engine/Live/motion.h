#pragma once
// Periodic, phase-addressable joint tracks. Use distance for locomotion and time for gestures.
template<size_t Frames,size_t Channels>
V poseSample(const V (&track)[Frames][Channels],float cycle,int channel){
 float t=(cycle-floorf(cycle))*Frames;
 int i=int(t)%Frames;
 return mixv(track[i][channel],track[(i+1)%Frames][channel],t-floorf(t));
}
