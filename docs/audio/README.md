# Audio

The [wave editor](../../Test/Manual/Wave.md) combines generation, mixing,
trimming, rate conversion, display and WAV export without an audio device.

## Frames, time and ownership

Use one frame counter across [Wave](../../Siv3D/include/Siv3D/Wave.hpp),
codecs and device buffers. A frame holds the simultaneous channel values.
The engine stores left and right floats together, including for mono input.
Keep the original channel count in [AudioInfo](../../Siv3D/include/Siv3D/AudioInfo.hpp).

Convert both ends of a time interval from the same origin. At 44.1 kHz, two
successive 5 ms slices contain 221 and 220 frames. Rounding the width once
and repeatedly advancing by 221 would drift. Use the shared
[time conversion](../../Siv3D/include/Siv3D/detail/WaveTime.hpp) for absolute
boundaries and keep frame indices for exact edits.

[WaveView](../../Siv3D/include/Siv3D/WaveView.hpp) borrows the samples and
copies the rate. Take a fresh view after changing the rate or the storage.
When an output can overlap its input, finish reading each affected frame
before overwriting it. An in-place trim can move the range before shrinking.
A mix can walk backwards. A rate conversion needs separate output storage.
See the [overlap tests](../../Test/Test_WaveView.cpp).

## Offline processing and device buffers

Cache waveform peaks until the source or display width changes. Cache a
separate envelope for a meter whose time resolution stays fixed across zoom
levels. Both analyses can reuse their destination arrays.

[Resampling](../../Siv3D/src/Siv3D/WaveProcessing/SivWaveProcessing.cpp)
uses one filter per channel for the whole selection. Feed zeros past the end
to recover the delayed output and stop at the calculated frame count. A live
stream must keep filter state across callbacks. Calling the offline function
for each block would repeatedly introduce edges and round each block separately.
See the [length and signal tests](../../Test/Test_WaveResample.cpp).

The [miniaudio tests](../../Test/Test_Miniaudio.cpp) exercise the buffer
boundary without opening physical devices. Keep the owning wave alive and
its samples stable until the last playback reference is released. For capture,
write to a preallocated ring in the callback and drain it on the consumer
thread. Limit a read to available frames because the miniaudio data source
can fill a short read with silence. Account for dropped frames separately.
Keep allocation, file I/O and offline processing outside the callback.

## Codec I/O

The [reader cursor](../../Siv3D/src/Siv3D/AudioFormat/AudioReaderCursor.hpp)
treats the caller's current position as byte zero. Metadata inspection uses
lookahead. Decoding owns the reader and can advance it. Both paths use the
same WAV chunk parser, with bounds relative to the declared RIFF end.
An odd data chunk excludes its pad byte from the audio length.

MP3 inspection limits bytes read during decoder initialization. Only ask
dr_mp3 for a length when it already knows the frame count, since its fallback
scans the entire stream. The bundled header widens the Xing/Info packet
count before multiplication. Check this when upgrading dr_mp3 with the
[codec tests](../../Test/Test_AudioCodecIO.cpp).

### FLAC and Ogg Vorbis

[Native FLAC](../../Siv3D/include/Siv3D/AudioFormat/FLACDecoder.hpp) begins with
`fLaC`. The mandatory STREAMINFO block supplies a 36-bit PCM frame count,
where zero means unknown. Keep header inspection independent of subsequent
blocks, including potentially large cover art. Treat decoder errors as
failures even if libFLAC recovers and delivers more frames.

Match the signed WAV scales when converting integer samples to float. Round
back to the nearest integer on FLAC export to preserve 16- and 24-bit PCM
through an unedited round trip at the same depth. On a seekable writer,
libFLAC rewrites STREAMINFO at finish. Its offsets are relative to the start
of this stream. Restore the end of the encoded data before returning so the
caller can append more data.

An Ogg page marker alone does not identify the codec. Check the Vorbis
identification packet before selecting [Ogg Vorbis](../../Siv3D/include/Siv3D/AudioFormat/OggVorbisDecoder.hpp).
The identification page has no duration, so inspecting it never requires
seeking to the last page. For decoding, keep the logical stream intact across
page boundaries and use the final granule position to trim codec padding.
See the [Xiph library build notes](../development/third-party.md#libflac-libogg-and-libvorbis).
