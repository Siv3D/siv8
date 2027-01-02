# Audio

For effects, music and synchronized arrangements, start with the [playback guide](../../app-dev/guides/audio.md).
The [wave editor](../../Test/Manual/Wave.md) combines generation, mixing,
trimming, rate conversion, display and WAV export without an audio device.

## Checking playback changes

Trace a public request from the game thread to the first affected mix frame.
Acceptance, completion of [prefetch](#streaming-playback) and application by
the [mixer](#mixing-and-playback-time) can occur at different times.

| Question | Where to check |
|---|---|
| Did the right samples play? | Drive the [test output](../../Test/AudioTrackTest.hpp) in uneven blocks. Compare both channels and the cursor across the boundary. For [loops](#loop-boundaries), repeat the decoded source before resampling the reference. |
| Can a rejected operation be retried? | Limit voice, command or worker capacity separately. Check each affected [track](#single-tracks-and-effects) in a [group or handoff](#public-fades-and-synchronized-arrangements), then free the resource and play the retained PCM. |
| What happens during a delay or failure? | Use a [controlled reader](../../Test/AudioStreamTest.hpp) or [scripted device](../../Test/AudioDeviceBackend.hpp) to separate a pending request from a late failure. Exercise cancellation and reuse while work is outstanding. |
| Does the engine reach the device? | Run the [default output check](#checking-the-default-output) separately. Use the [Release probe](#first-playback-stream-load-and-recovery) for timing, underruns and recovery. Its callback timestamps stop at synthesis. Measuring acoustic latency requires a separate recording. |

For a cross-host comparison, use the [same encoded bytes](#cross-platform-codec-checks)
and [verify the executed cases and sections](../development/README.md#validation-evidence).
The [EchoDive replay](../../app-dev/samples/EchoDive/Main.cpp) demonstrates
control sequences. Fixed scene steps leave the audio clock running in real time.

## Frames, time and ownership

Count frames in [Wave](../../Siv3D/include/Siv3D/Wave.hpp), codecs and
device buffers. Keep decoded source frames, 48 kHz mix frames and native
device frames in their own time bases. A frame holds the simultaneous channel values.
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

[Offline resampling](../../Siv3D/src/Siv3D/WaveProcessing/SivWaveProcessing.cpp)
and the internal [streaming converter](../../Siv3D/src/Siv3D/WaveProcessing/AudioResampler.hpp)
share the stereo filters and output length calculation. Run conversion on the
decoding side. The first output may need several input blocks. Measure readiness
in available output frames and keep the decoder's read-ahead position separate
from the position delivered to the consumer.

For a [continuous loop](#loop-boundaries), rewind the reader and keep the
converter running. Report `End` only on the final pass so the filter tail
drains once and the length rounds once over the entire input. A reset discards
the filter history and pending output, so restarting at a source frame may
differ from trimming an already converted wave.
See the [streaming tests](../../Test/Test_AudioResampler.cpp),
[offline signal tests](../../Test/Test_WaveResample.cpp) and
[r8brain and PFFFT update notes](../development/third-party.md#r8brain-free-src-and-pffft).

The [miniaudio tests](../../Test/Test_Miniaudio.cpp) use the null backend
for device lifecycle checks. Check sample values in memory independently
of callback timing. Keep the owning wave alive and
its samples stable until the last playback reference is released. For capture,
write to a preallocated ring in the callback and drain it on the consumer
thread. Limit a read to available frames because the miniaudio data source
can fill a short read with silence. Account for dropped frames separately.
Keep allocation, file I/O and offline processing outside the callback.

## Mixing and playback time

The internal [mixer](../../Siv3D/src/Siv3D/Audio/AudioMixer.hpp) counts
48 kHz stereo frames independently of the output device. Schedule starts,
stops and gain changes on that clock. The next frame to mix can differ from
both the decoder position and the frame currently audible. Keeping the clock
fixed lets a device reopen without rebuilding prepared effects or retiming a
crossfade. A converter after mixing needs special care. Every frame it reads
ahead has already been mixed and cannot include a newly triggered effect.

Prepare resident effects at the mix rate and keep their samples stable from
reservation through completion. The mixer borrows each view and owns only
the per-play state. Repeating a prepared view repeats its exact frame count.
For a loop defined at another rate, use continuous conversion on the decoding
side to avoid accumulating the rounding error of a single pass.

Serialize commands and rendering on one thread. Reserve the voice limit
before rendering. Pending starts occupy slots too. No device or decoder
access is needed to produce the unclipped mix. Use half-open intervals for
each block and voice. A fade reaches its target at the end boundary, where
a synchronized stop already excludes the outgoing voice. Derive gains from
integer frame differences and preserve summation order when retiring voices
so callback boundaries do not affect the signal.
See the [mixer tests](../../Test/Test_AudioMixer.cpp).

### Voice controls and buses

Pass initial `controls` with a play or track. Change volume, pan, speed
or routing at the next submitted block. These settings survive pause,
seek, restart and device reconnect. A snapshot reports the applied values.

- Volume is a nonnegative linear multiplier independent of the scheduled
  gain. It can change during a crossfade without replacing either ramp.
  Stereo pan is a balance control. Zero preserves both channels, +1 silences
  the left and −1 silences the right, with linear attenuation in between.
- Route each voice to one of eight stereo buses (0 for low-level playback
  unless specified). Bus gain
  and mute act on the sum of the routed voices. The master acts on the
  sum of all buses. Mute preserves playback and automation. Use
  `queueBusGain(bus, target, begin, end)` for a sample-timed fade, or omit
  both times for a step. As with voice gain, a new ramp starting now can
  replace one in progress. A bus fade follows the mix clock even when the
  bus is empty. Mixing uses preallocated space in blocks of at most 512
  frames. Voices within a bus retain their order, buses sum in index order.
- Speed ranges from 0.25 to 4 and changes pitch with duration. The decoder
  still converts the source to 48 kHz. The mixer interpolates between those
  frames at the requested speed. Linear interpolation is inexpensive but
  can attenuate high frequencies or alias at higher speeds. Integer-aligned
  1× playback reads the original mix-rate PCM directly. There is no pitch
  correction or additional band-limiting filter for live speed changes.

The playback cursor keeps its fractional part across blocks and speed
changes, even on return to 1×. At a loop boundary interpolate toward the
first frame of the next pass, and at EOF hold the last sample for the
remaining fraction. Fades, stops and scheduled starts use output time.
Changing speed after scheduling a fade can move a finite source's end
inside the fade. Set the speed first when checking a transition's duration.

## Passing commands and retaining sources

[CAudio](../../Siv3D/src/Siv3D/Audio/CAudio.hpp) owns one internal
[AudioPlaybackSystem](../../Siv3D/src/Siv3D/Audio/AudioPlaybackSystem.hpp).
Use `SIV3D_ENGINE(Audio)->playback()` from the game thread. The system
creates the mixer and command storage on the first play reservation or
explicitly queued bus command. Submitting a batch of bus commands alone
also starts the output clock. [Worker registration](#single-tracks-and-effects)
is independent and covers both streamed tracks and resident tracks that need
rate conversion.

### Public mixer settings

Keep [AudioMixer](../../Siv3D/include/Siv3D/AudioMixer.hpp) settings with
the playback system so loading user preferences leaves the device idle.
The first callback after a successful start must honor those settings even
if all command slots are occupied by play requests. Publish each bus
independently of the command ring. Leave unrelated unsubmitted batches intact.

Start a fade at the actual mix boundary that accepts the request. Computing
an absolute end on the game thread would shorten the fade by the delivery
delay. When coalescing changes, retain the last immediate level as the
starting point for a subsequent ramp, including before the first play.
Changing mute alone must leave a running ramp intact. Report the accepted
target on the game thread and use the acknowledged end on the mix clock to
distinguish a pending fade from one that has finished. The clock holds
during device loss. See the [bus tests](../../Test/Test_AudioBus.cpp).

### Single tracks and effects

[AudioTrack](../../Siv3D/include/Siv3D/AudioTrack.hpp) owns one resident
wave or a dedicated stream. Only `Stream()` keeps an open file or encoded
bytes for decoding on demand. Reject unsupported formats there so a caller
can rely on the memory cost of streaming. Detect the format on the reader
that will supply the stream. Pass the original path as a hint for the same
extension fallback as whole-file decoding. Use the same playback-system
factory for the engine and the [public API tests](../../Test/Test_AudioTrack.cpp)
so tests can supply a controlled output without replacing the global device.

Copies share an [AudioTrackPlayer](../../Siv3D/src/Siv3D/Audio/AudioTrackPlayer.hpp),
including its cursor, loop policy and playback settings. The track retains a 48 kHz wave
for direct mixing. At other rates it keeps the original wave and feeds it
to the same continuous converter as a file stream. This avoids a second
full-length copy and keeps the exact source boundaries. Both file streams
and rate-converted waves allocate a 32,768-frame stereo ring (about 256 KiB)
at construction. Count all such tracks when budgeting memory, including
those still waiting for a worker slot. Direct mixing needs neither a ring
nor a worker.

The worker starts reading PCM on `play()` or an earlier `prepare()`.
Preparation alone leaves the track stopped and the device idle. A prepared
track can yield its worker slot under pressure and retain the buffered PCM.
Seeking a prepared track replaces its old prefetch. At the exact end, a
completed seek is ready even though there is no PCM left to play.

`play()` accepts a start before PCM is ready. On startup and after a live
seek, a track waits for 4,096 buffered frames by default, or fewer at EOF.
At 4× speed one 2,048-frame refill covers just over 10 ms. Starting on that
refill can produce a short burst followed by silence. Check readiness at
each block boundary and hold the cursor and fades for the entire wait,
even when a fade is shorter than a block. Waiting consumes no audio and
counts no underruns. The worker keeps filling the ring after `isReady()`
becomes true.
`isPlaying()` includes startup, seeking and starvation. Check `state()` for
late failures or natural completion. Calling `play()` again resumes a paused
track or reverses a pending pause or stop fade. Repeating a play request
during fade-in leaves its endpoint intact. A new play request immediately
after a stop can wait for the previous voice to retire. Report the pending
fade on the game thread and keep its volume changes separate from the
retiring voice.

For both single tracks and groups, reserve the requested position (zero
for `restart()`) while retaining any prepared PCM. Redirect the prefetch
only after output starts and before publishing the batch. On rejection,
restore existing preloads and retire only newly acquired registrations.
A caller can retry from the stopped seek position or still observe a
previous natural end. If an accepted replay later fails in `update()`,
report `Failed`. A decoder in `Error` requires a new stream.

Normally the last handle requests a stop or cancels preparation without
waiting for I/O. An accepted fade to stop survives the last handle. The
playback slot retains the source and the latest request until the mixer
finishes. Release the resources on the game thread, including on shutdown.
The mixer reads the latest track request even when the command queue
is full. A seek can replace the target of a pending restart while preserving
the restart's elapsed-time reset. Acknowledge it after publishing the new
position. Keep the control object alive until the old slot has saved its
final snapshot, then reuse it. `update()` services a replay requested while
the voice or worker registration is retiring.

Validate the entire set of [playback options](../../Siv3D/include/Siv3D/AudioPlaybackOptions.hpp)
before narrowing any values to floats. Keep the accepted doubles on the game
thread across stops and replays. Keep the route separate from these options
and include it in the same request as the current controls and transport.
Each synchronized layer retains its own route. For effects, put the initial
bus in the play request so even a one-frame sound reaches the intended bus.

For [tracks](../../Test/Test_AudioTrackPlayer.cpp), `seekFrame()` and
`sourcePositionFrames()` use the original sample rate. A stopped seek sets
the next start. A live seek preserves pause and elapsed output time.
Natural end retains both counters across slot reuse. Stop clears both,
and replay starts at zero unless another position was requested.

[SoundEffect](../../Siv3D/include/Siv3D/SoundEffect.hpp) prepares one
resident wave per construction. Copies share it. Each `playOneShot()`
submits independently and retains the wave even if the caller drops both
handles. A slot belongs to that effect only while it has accepted effect
settings. Keep these game-side values separate from the mixer's applied
controls so all copies of a Voice observe the original double values and
an accepted stop immediately. Physical slot reuse still waits for the
mixer to finish. Check the generation before acting on a saved Voice.

Send the latest volume, pan, speed and route together per voice. Repeated
changes during output loss must leave command space for stops. A voice
can end before its last change reaches the mixer, so discard unread
changes before reusing the slot.

Keep an outstanding explicit batch intact when handling immediate requests.
Publish the stops for an entire effect together, and invalidate its handles
only after the whole batch fits. The [effect tests](../../Test/Test_SoundEffect.cpp)
drive a custom output one frame at a time. Check the default engine binding
separately on a [working output device](#checking-the-default-output).

### Public fades and synchronized arrangements

Keep the user's volume target, the play/pause/stop envelope and the gain
of a synchronized layer independent. Playing tracks and buses use the same
[volume change rule](#public-mixer-settings). Apply an immediate level
once, then retarget any later ramp from the current gain on the first
available mix frame. Bind the end action to the transport envelope
so a reversal cannot leave a stop scheduled at the old endpoint. Round
the duration once at 48 kHz. Prebuffering, seek waits and pauses hold
the ramps. A speed change affects the source cursor only. Resolve EOF at
the actual frame, including a tie with the fade endpoint. A stop resets
the cursor even if the source runs out first. A pause needs a frame to resume.

For a change of song, preserve the destination's previous state, cursor and
prefetch until voice, command and stream capacity are available. On the
render thread, capture the outgoing mixer ID when applying the play command.
Remember the last ID to end naturally in each slot. A waiting destination
checks for that ID each block, even while paused, before another voice can
finish in the reused slot. A missing voice alone cannot distinguish natural
completion from a stop or a decoder failure.

Wait for PCM at the latest requested position before starting either ramp.
If the original ended naturally while waiting, fade in the destination alone
for the full duration. A failed destination cancels the handoff before the
switch. Reject repeated play requests on the outgoing track during the
wait and the transition. If the user pauses the original and resumes it,
the old handoff must never stop the resumed playback. Check the outgoing
transport revision as well as the voice ID, including at natural completion.
Once the mixer starts the outgoing stop, retain that track across
scene changes until its own fade or playback ends, even if the destination
is shorter. See the [handoff tests](../../Test/Test_AudioTrack.cpp).

[AudioTrackGroup](../../Siv3D/include/Siv3D/AudioTrackGroup.hpp) reserves
all layers in one batch. Count existing worker registrations for the whole
group before reclaiming slots. A track can have ready PCM without a
registration. Reclaim only idle preloads outside the group, skipping any
read in progress. A stopped group's explicit seek belongs to the group
until a successful start or an explicit stop. Keep the requested time
across independent use of a layer and convert it at each source rate.
Without a group seek, preserve the layers' individual start positions.
When cancelling a preparation, check which group last requested it.
An independent seek can reuse the very same frame.

When seeking a stopped group, reattach displaced preloads at their old
positions before moving any layer or changing who owns its start position.
Unprepared layers and preloads already at the target need no extra slots.
A retiring registration cannot service a new seek. A preparation waiting
for that registration to be released can still take a new target.

Read the shared selection, playback and seek request once per block. Wait
for every decoder before consuming the first frame after start or seek.
Publish the remaining fades even on blocks that hold all cursors and
produce no PCM. Preserve the common output clock even when the
original sample rates differ. Bound the common mix interval by the selected
layer's end before summing any layer. A shortage in another stream can
still postpone that end. Releasing the group stops live layers and preserves
the final cursors of layers that already ended. Retarget every layer from
its current gain when the player selects a third arrangement mid-transition. For equal
power, interpolate squared gains with the squared sine of the quarter-cycle
phase. This also preserves total power when reversing a partial switch
between uncorrelated sources. See the [group tests](../../Test/Test_AudioTrackGroup.cpp)
and [application examples](../../app-dev/guides/audio.md).

### Explicit batches

For scheduled starts and synchronization, keep the following operations
on the same game thread.

1. Pass a shared, prepared 48 kHz wave to `queuePlay()`. For a stream,
   call `prepareStream()` and check `readiness()` on later frames.
   Preparation reserves a worker slot independently of voice capacity.
   Other effects can start while a track is buffering.
2. When all required streams are `Ready`, use `queueStream()` for one or
   `queueSynchronized()` for a group. Queue any fades and submit the batch
   explicitly. Use `discard()` to cancel all unsubmitted commands. A failed
   reservation leaves its stream prepared. Call `cancelPreparation()` for
   unused, empty or failed streams.
3. Both platform frame loops call `CAudio::update()` to release finished
   voices and detach streams. A dropped preparation is reclaimed when the
   worker is its only owner. An in-flight read can leave a stream
   `Retiring` across frames. Wait for `Unregistered` before preparing again or
   releasing storage borrowed by the reader. A stop preserves unread PCM.

See the [playback system tests](../../Test/Test_AudioPlaybackSystem.cpp).

[AudioPlayback](../../Siv3D/src/Siv3D/Audio/AudioPlayback.hpp) has one game
thread and one render thread. Keep both sides non-reentrant. Queue related
commands together on the game thread, checking each result. Call `discard()`
if a group cannot fit, or `submit()` to make the group visible together.
The render thread takes one snapshot per nonempty block. It can process at
most the queue capacity even if the producer continues submitting work.

Publication preserves order and a common block boundary. Each command
still has to be valid when the mixer applies it. A voice may already have
ended, or a pending fade may prevent a second one. Check
`rejectedCommands()` for these cases. A clock sample taken on the game
thread may be stale by the next block. Late commands take effect at the
first frame still available, keeping any future fade endpoint. For a
synchronized transition, reserve enough lead time for the entire group.

Each accepted play retains its wave or stream in a game-owned slot.
The play command identifies the slot by index. The mixer borrows the
source without copying a shared owner and signals completion after its
last sample access, including cancellation before a scheduled start. The
game thread can then release that reference in `collect()` or reuse the
slot. Generation checks reject old handles. Commands already queued for a
retired slot precede its next play, so only the render thread may replace
the slot's mixer ID. Keep the playback object alive across device retries.
On final shutdown, tear down the device before destroying playback on the
game thread. This also releases pending sources if no callback runs again.
See the [handoff tests](../../Test/Test_AudioPlayback.cpp).

### Synchronized layers and crossfades

For alternate arrangements of the same music, prepare each stream at the
desired source position. Pass a nonempty span of `Track` values, a common
start frame and an equally sized span of IDs to `queueSynchronized()`.
Each track takes one voice and one play command. A wave can appear more
than once. Each streaming layer needs its own cursor. A failed reservation
leaves the IDs, prepared streams and earlier commands intact for retry.
All layers start at the same speed. Changing speed through any linked
voice changes every linked voice together, including across different
buses. If a ring is too small, the whole speed change is rejected.

Set a background layer's initial gain to zero to advance it silently.
`queueCrossfade(out, in, begin, end)` changes both gains linearly from
their current levels, taking the outgoing layer to zero and the incoming
layer to its target. The default keeps both running for later switches.
Use `FadeOutAction::Stop` to retire the outgoing voice at the end instead.
An empty interval makes a cut. The pair occupies one command. If a voice
has retired or a conflicting fade, pause, seek or known end prevents the
transition, neither gain nor stop changes. Earlier play commands remain
independent. Submit with enough lead time to avoid shortening the fade.

If a stream runs short, the group consumes only the common available
prefix. Its remaining output is silent and all waiting layers report
`Starved`. Only the streams missing PCM count underruns. The mixer clock,
gain ramps and scheduled stops keep advancing. The group resumes together
from the next unconsumed frame. Other groups and effects play independently.
A finished or stopped layer no longer holds up its peers. A voice leaves
the group when individually paused, restarted or repositioned. Use mute
or zero gain to retain synchronization.

### Pausing synchronized music

Use `queuePauseGroup(member, frame)` to freeze the music during a menu,
`queueResumeGroup(member, frame)` to continue, or `queueStopGroup(member, frame)`
to end it. Omit the frame for the next submitted block. Use a live ID
from `queueSynchronized()`, even if only one layer remains. Each operation
uses one command and targets the layers still linked when the mixer
applies it, across buses. A retired or detached member cannot address
its former group. A pending individual pause conflicts with a group
pause or resume, and vice versa. A conflict rejects the whole command.

During the pause, the group consumes no PCM and counts no underruns.
Active voice fades hold their progress. A future fade keeps its start
time and waits there if the group is still paused. Queue a crossfade
before scheduling an overlapping pause. Its `FadeOutAction::Stop` moves
with the fade end. Replacing the ramp or detaching the outgoing layer
fixes that stop at its then-current time. Explicit stops, instantaneous
cuts and bus or master fades follow the mixer clock throughout. Other
voices, including menu effects on the same bus, keep playing.

### Pausing and observing a voice

Use `queuePause()` and `queueResume()` to hold one voice over a half-open
interval on the mixer clock. Each voice can have one pending or active
interval. Omit the frame for the next available block. Pausing keeps the
voice reserved and stops PCM consumption. A fade keeps its scheduled start
and advances only outside the pause. Other voices, the mixer clock and
scheduled stops are unaffected. Use `queueMute()` at a block boundary to
silence a voice while letting playback and fades continue. Zero gain also
keeps time.

Read `snapshot(id)` on the game thread. The mixer publishes a consistent
set of fields per voice through three preallocated buffers. A slow reader
can miss intermediate states without delaying the callback.

- `Pending` includes unsubmitted reservations. `Scheduled` means the mixer
  has accepted the play and has yet to mix its first frame. Active voices
  report `Playing`, `Paused`, `Seeking` or `Starved`, with a separate mute flag.
- `elapsedFrames` counts the 48 kHz output frames mixed since play or restart,
  including repeats and excluding pauses, seek waits and buffer underruns.
  `sourceFrame` gives the next position at `sourceSampleRate`, or the
  requested position while seeking. Convert the cumulative PCM consumption
  including the fractional cursor since the last seek once and round down.
  At natural end report the actual source length, even when conversion
  rounded the duration.
- `Ended`, `Stopped` and `Failed` retain the last position after collection.
  A discarded play reports `Stopped`. Once the slot is reused the old ID
  returns `none`.

### Seeking, restarting and replaying

Use `queueSeek(id, sourceFrame)` for a scrubber. It preserves the pause
and elapsed time. Use `queueRestart(id)` to return to the beginning, clear
the pause interval and reset elapsed time. Both apply at the next mixer
block, keep the same ID, gain, mute and scheduled start and stop, and
restore the original repeat policy. Seeking into the outro skips the loop.
Seeking exactly to EOF ends the voice, even with an implicit loop end.

Directly mixed waves can play immediately from the new cursor. The low-level
`queueSeek()` can resume a stream on the first refill after resetting the
converter. [Public tracks](#single-tracks-and-effects) wait for the startup
buffer and reject a failed prefetch even if it contains partial PCM.
Hold fades during the wait. A newer target
supersedes unfinished work. Use `snapshot()` for the voice and `readiness()`
for preparation. Individual decoder counters can change during a reset.
Positions beyond the source length are rejected before queuing, leaving
buffered playback intact. An I/O or decode failure during an accepted
live seek discards the old PCM and ends the voice as `Failed`.

After stop or natural end, reserve a fresh ID. For a stream, wait for
`Unregistered`, call `prepareStream(stream, 0)` for a replay or supply
another source frame, then wait for `Ready` before `queueStream()`. Omitting
the position retains unread PCM and the fractional cursor or an outstanding
seek. Explicit positioning resets the fraction. For a synchronized start,
prepare all positions in advance.

## Streaming playback

Open one [AudioStream](../../Siv3D/src/Siv3D/Audio/AudioStream.hpp) per
playback cursor. Opening a WAV, AIFF, [FLAC](#flac), [Ogg Vorbis, Ogg Opus](#ogg-vorbis-and-opus)
or [MP3](#mp3-decoding) stream determines its length and validates loop bounds. Divide
`sourceFrameCount()` by `sourceSampleRate()` in floating point for the
original duration in seconds before rate conversion and repetition.
Both values are available without I/O as soon as the stream opens.

All streams use a fixed-capacity ring of 48 kHz stereo frames. Give each
stream one producer. For manual decoding keep a reference throughout
`prefetch()`. Its budget limits
output frames, and the decoder or filter can read further into its input.

For background decoding, attach streams to an [AudioStreamWorker](../../Siv3D/src/Siv3D/Audio/AudioStreamWorker.hpp)
on the game thread. Wait for `ready()` on all tracks before scheduling a
common start. A nonempty track buffered to EOF can start below the target.
Check `status()` for failure or an empty track. Size the buffer to cover
the callback, refill interval and variable I/O latency at the fastest
intended speed. Variable speed needs at least four frames of capacity.
The mixer waits for both the interpolation neighbor and any input skipped
by a fast step. Underruns count missing output frames, while the stream's
`positionFrames()` counts whole 48 kHz input frames consumed.

The worker starts one thread on demand. A second registration starts a
helper, which sleeps without polling once fewer than two streams remain.
Both take work from the same slots. Each round prioritizes the least
buffered streams and assigns at most one batch per available stream.
An in-flight slot keeps its sole producer until the refill returns, but
other slots can advance through multiple rounds during that read. The
next batch can run on either thread. Fixed assignments would stall all
streams assigned to the delayed reader's thread. Two simultaneous stalls
can still block all refills. If the helper cannot start, decoding stays
serial.

Long Vorbis, Opus and MP3 seeks yield between batches of skipped source frames.
A batch can end early at a packet boundary. Check the actual source
position before starting playback or servicing a replacement seek.
Keep worker operations off the audio callback, including readiness checks
and teardown.
See the [worker tests](../../Test/Test_AudioStreamWorker.cpp).

Opus and MP3 keep [separate decoder histories](../../Siv3D/src/Siv3D/AudioFormat/AudioSeekCheckpoints.hpp)
for looping and revisiting a seek target. For a target at least four seconds
into the track, save the state before the packet containing the point one
source second earlier, if the seek crosses that packet. This covers small
backward adjustments as well as an exact revisit. Use the final target
across all batches. Ordinary reads never populate this extra slot, and
later seeks reuse its storage.

On a backward seek, restore the nearest saved packet at or before the target.
Earlier targets can still require decoding from the beginning. Keep forward
seeks sequential so a newly configured loop can capture its start and
each worker batch respects its skip budget.

Publish the write position and terminal status together. The mixer reads
up to two spans from a snapshot and releases only the consumed prefix.
Finish a voice only after draining the published frames,
including when a later read fails. An independently started stream
resumes after starvation at its first unconsumed PCM frame, which can
shift it relative to other tracks. Use [synchronized layers](#synchronized-layers-and-crossfades)
when relative positions must stay aligned.

For manual worker management, `detach()` waits for an in-flight read
and `tryDetach()` retires the stream without waiting. Retry the latter
on the game thread until it succeeds. Detach and collect before calling
the synchronous `AudioStream::seekFrame()`. With manual decoding, keep
calling `prefetch()` to service a live seek even at EOF or with a full ring.
A failed seek that moved the decoder requires reopening the stream.

### Loop boundaries

Use [AudioLoop](../../Siv3D/src/Siv3D/Audio/AudioLoop.hpp) in integer frames of
the decoded source. A round trip through seconds can turn a loop start of
1,001 into 1,000 at 44.1 kHz. Play the intro once, then `[begin, end)` once
plus the requested number of extra passes, then the outro. Omit the end
to loop up to EOF or the count for unlimited repeats. Keep the original
tail intact. For other source rates, loop before continuous conversion.
For example, 147 passes of 1,000 frames at 44.1 kHz produce 160,000 frames
at 48 kHz. Rounding each pass to 1,088 would lose 64 frames. Compare both
channels against concatenated decoded PCM resampled in one pass.

Set the track's loop before starting playback or prefetch. Stop first to
change a prepared loop. Wait for the worker to release the old decoder
before applying the new range. Round time endpoints separately from the
source origin using the same rule as `Wave`.

For Vorbis, Opus and MP3, keep the saved decoder state when the loop start
stays the same. A new start can fall inside a packet already decoded, even
ahead of the reader's logical position. Rebuild the history during the
worker's bounded seek before playback reaches the first repeat. Deferring
that work to the wrap can stall a refill for the duration of the entire
intro decode, even with memory input. A seek into the outro needs no
repeat. See the [worker tests](../../Test/Test_AudioStreamWorker.cpp).

A live `exitLoop()` leaves the saved range intact for the next seek,
restart or replay. `queueExitLoop()` takes effect when the mixer receives
the command batch.
Directly mixed voices continue to the end from the next unplayed frame.
Streams keep every jump already taken by the decoder, including input
inside the filter. A larger ring can therefore delay a live exit by
additional iterations of a short loop. The next undecided boundary leads into the outro.
For an exact shared transition, configure the repeat count in advance.
See the [mixer](../../Test/Test_AudioMixer.cpp) and [stream tests](../../Test/Test_AudioStream.cpp).

## Device lifetime

[CAudio](../../Siv3D/src/Siv3D/Audio/CAudio.cpp) initializes a context at
startup so microphone enumeration works independently of playback. If
initialization fails or falls back to the null backend, startup continues
with devices unavailable. The null backend lists synthetic microphones.
Keep enumeration and the copy of each name, ID and default flag under the
same lock, since the next enumeration invalidates the returned pointers.

The internal [AudioDevice](../../Siv3D/src/Siv3D/Audio/AudioDevice.hpp)
opens the shared default output on [`AudioMixer::PrepareOutput()`](../../Siv3D/include/Siv3D/AudioMixer.hpp)
or the first nonempty submission. Opening early moves the synchronous
device setup out of the first play call. Keep the clock stopped until the
first submission so pending bus fades retain their full duration. An open
failure leaves the first play free to try again.

Before the first successful start, allow one immediate retry after a
`playOneShot()` start failure. Repeated failures can otherwise put device
setup on every effect trigger. After the second failure, allow one new
attempt per second, timed by frame updates. Expiry alone never opens the
device or replays a dropped sound. Explicit preparation and track starts
can still try immediately. Clear the startup deadline on success so a
later interruption gets its full recovery interval.

The callback receives interleaved stereo floats at 48 kHz
with a variable frame count. Leave clipping to miniaudio after summation.
A callback can run even when starting subsequently fails. Keep the output
silent until start succeeds, including during recovery. On initial failure
the batch remains private for retry or discard. Neither callback may
acquire the control lock or call device management functions.

Check the backend state as well as stop notifications. WASAPI can stop,
reroute and restart automatically. A failed Core Audio reroute can leave
the device stopped without a stop notification. Allow one second for
automatic recovery, then retry opening only the output at one-second
intervals during frame updates. The mix clock advances only on accepted
callbacks. Once playback has started, `PrepareOutput()` must respect this
retry interval, even when a failed reopen has closed the device.

Reject new `playOneShot()` requests before reserving a voice while output
is interrupted. Otherwise stale effects can pile up on the first resumed
frame. Check the current device state at the call, since a stop or an
automatic restart may precede the next game update. Preserve accepted
voices and track positions. Keep stop requests, bus changes and other
transport commands available during the interruption.

Use direct device uninitialization for final shutdown because
an explicit stop can wait for a missing device. Wait for callbacks to
finish before joining the decoder worker and releasing playback slots.
Create and release the context on the same thread to balance COM on Windows.
See the [scripted backend tests](../../Test/Test_AudioDevice.cpp) and
[miniaudio update notes](../development/third-party.md#miniaudio).

### Checking the default output

Run [the opt-in playback test](../../Test/Test_AudioPlaybackSystem.cpp) alone
in a fresh process on a machine with a working default output. It opens the
engine's device, so running it alongside the startup tests would affect
their initial state. Use the command for the host.

```sh
./macOS/run-tests.sh '--test-case=Playback.default_output_and_silent_voice'
```

```powershell
./WindowsDesktop/run-tests.ps1 -TestArguments '--test-case=Playback.default_output_and_silent_voice'
```

The test plays silence. If the device cannot be opened, keep the failure
report and mark live playback unverified. Once preparation succeeds, investigate
a timeout or failed assertion as a playback failure. The default suite uses
a scripted backend to cover preparation failure and retry.

### Measuring real output

Use the [standalone probe](../../tools/benchmarks/audio-playback/Main.cpp)
on a machine with a working default output. It drives the internal playback
system and instruments the device callbacks in the executable only. Run
from the repository root with the [engine prerequisites](../development/README.md#build-and-test)
and Boost headers installed. Use a separate output directory for each checkout.

On Apple Silicon, build the Release archive and probe with Xcode and Python 3
outside the sandbox in a regular checkout. The helper redirects build
products only. [Temporary checkouts](../development/README.md#temporary-macos-builds)
also need a separate Xcode DerivedData directory.

```sh
work=$(mktemp -d)
python3 -B tools/benchmarks/audio-playback/build.py "$work"
"$work/audio-playback" 600 32
```

On Windows x64, use PowerShell 7 and the current Release library from the
full test run. The build script uses Visual Studio's x64 tools. When adapting
the probe for a separate console check, keep the global `void Main() {}`
alongside `int main(...)`. The [Windows startup helper](../../Siv3D/src/Siv3D-Platform/WindowsDesktop/Siv3D/Siv3DMainHelper.cpp)
can still reference `Main` when linking the static library.

```powershell
$work = Join-Path $env:TEMP ("siv8-audio-" + [guid]::NewGuid())
./tools/benchmarks/audio-playback/build.ps1 -OutDir $work
& "$work/audio-playback.exe" 600 32
```

The arguments are mix duration in seconds and extra looping resident
voices. Both streams run throughout, including the silent side of each
crossfade. A 48 kHz WAV and 44.1 kHz Vorbis file each have a one-second
intro and a five-second loop. Both use the engine's default ring size. The probe
also starts four short effects roughly every quarter second. Temporary
inputs under the system temp directory are removed on normal exit.
Save stdout and stderr with the exit code. Remove the build directory
when done.

- For comparable loads, run `60 0`, `60 32` and `60 120` separately on
  the same output. Use `600 32` or longer for a sustained run. Keep other
  CPU load and device settings stable.
- Compare with `60 120 --controls` on the same output. Both streams run at
  1.25× through a fading music bus. Resident loops use different speeds
  and pan positions across six buses, short effects use bus 0, and the
  master attenuates the sum. The expected PCM count `target` scales by
  1.25 while the output duration stays fixed.
- For a route change, run `60 32 --switch`. After playback starts, select
  a different default output, leave it active for several seconds and
  restore the original well before the end. The probe checks the endpoint
  IDs observed during callbacks and requires at least one second of frames
  on the other and restored endpoints. Duplicated notifications cannot
  substitute for the round trip. Identify logical switches and physical
  unplug tests separately. The probe never changes the system settings.
- The signal is very quiet by default. For a short listening check, use
  a comfortable device volume and append `--listen`. Record audible gaps
  separately from callback timing.

Expect exit code zero, `PASS`, both stream positions equal to `target`,
zero missing frames, zero rejected commands and a finite nonzero peak.
Record any reconnect errors. Compare callback duration with the block
duration at 48 kHz. `p99_us_lt` gives the upper edge of a one-microsecond
bin. `over_budget` counts renders longer than their block. Timing excludes
the PCM scan and endpoint observation. Process CPU includes the probe and
decoder, with one full core equal to 100%. Compare `max_interval_ms` with
`route_interval_ms` on each endpoint line. The latter measures the gap
from the previous callback start to the first on the new route, including
the normal callback period. The initial route reports zero. An interruption
can pause the mix clock with zero missing frames. Neither counter measures
the time at the speakers.

On WASAPI compare `backend_hz` and `ma_resampler` with `shared_mix_hz`
from [GetMixFormat](https://learn.microsoft.com/en-us/windows/win32/api/audioclient/nf-audioclient-iaudioclient-getmixformat)
for the observed endpoint. A zero shared rate means the query failed.
The bundled [miniaudio](../../Siv3D/src/ThirdParty/miniaudio/miniaudio.h)
can request [Windows sample rate conversion](https://learn.microsoft.com/en-us/windows/win32/coreaudio/audclnt-streamflags-xxx-constants)
when opening a shared stream at 48 kHz. A matching shared mix avoids that
conversion. A 48 kHz client rate alone leaves it undetermined. The shared
mix can change when switching devices. Keep the source conversion on the
decoder side independent of this final output path.

### First playback, stream load and recovery

Use the same Release probe and output directory as [above](#measuring-real-output).
The following modes measure PCM before clipping and zero the callback buffer
before it reaches the device. Run one probe at a time on a stable output.
Keep hardware timings out of pass criteria in the engine tests.

```sh
python3 -B tools/benchmarks/audio-playback/startup.py "$work/audio-playback" "$work/startup.csv"
"$work/audio-playback" --load 6 8 4 0
"$work/audio-playback" --load 6 8 4 250 --serial
"$work/audio-playback" --load 6 8 4 250
"$work/audio-playback" --load 6 8 4 150 16384
"$work/audio-playback" --load 6 8 4 150
"$work/audio-playback" --load 6 8 1 450
"$work/audio-playback" --load 60 8 4 0 --serial
"$work/audio-playback" --load 60 8 4 0
"$work/audio-playback" --recover 6
```

In PowerShell use `python` and `"$work/audio-playback.exe"`. Prefix direct
executable invocations with `&`. The CSV path must be new.

**First playback.** The [driver](../../tools/benchmarks/audio-playback/startup.py)
rotates six conditions, starting a fresh process per observation. For a
single trial use `--startup se idle` or `--startup track prepared`. Both
sources are resident. Context initialization, asset construction and saved
bus settings precede timing. The driver stops if the reported output
settings change. Keep the same endpoint selected, since different devices
can report identical settings. Each new process shares the host's OS and
hardware state.

| Mode | Work before the first play call | Mix clock |
|---|---|---|
| `idle` | None | Stopped |
| `prepared` | Open the default output using the same path as `AudioMixer::PrepareOutput()` | Stopped |
| `running` | Submit an empty bus mix and wait for a callback | Advancing, including bus fades |

`prep_ms` measures the synchronous preparation call. The wait for the
running clock and the varied delay before play are outside both timings.
`call_ms` measures the first `playOneShot()` or `play()`. From that same
start, `pcm_ms` runs until the callback finishes mixing the first nonzero
block. It includes callback scheduling and excludes downstream device
latency. Opening the device moves part of the cost to preparation.
Starting the mix also allocates playback slots and consumes CPU while idle.
Track prefetch alone prepares decoder input independently of device startup.

**Worker contention.** [Load](../../tools/benchmarks/audio-playback/Load.hpp)
takes seconds, stream count (2–8), speed (1 or 4), a single injected
read delay in milliseconds (0–2000) and optionally the capacity of each
ring in frames. Append `--serial` to disable the second decoder thread.
Compare each delay with zero at the same speed. The probe
fills all rings before playback to isolate sustained refill performance.
Repeat the highest load for at least a minute. Short runs can miss sporadic
underruns. Independent looping WAV and Vorbis tracks distinguish a shared
decoder stall from a synchronized group waiting for one layer. The probe
also requests bursts of 32 short effects. It counts game-side reservation
failures separately from commands rejected during mixing.

Only the first WAV reader sleeps. Compare the actual `waited_ms` with
the buffered time at playback speed. A full default ring covers about
683 ms at 1× or 171 ms at 4×. At 4×, one 10 ms callback followed by
a 150 ms read stall consumes 30,720 frames. The 16,384-frame comparison
holds only 85 ms at that speed and saves 128 KiB per stream. Allow for
partial fills, scheduling delays and the time needed to refill other
streams. At 4× a 250 ms stall exhausts even a full default ring. Compare
the delayed WAV with the other seven streams, then compare CPU use in
the minute-long runs without a stall. In a synchronized group, a starved
layer still holds the others to preserve alignment.

Per-stream `max_read_ms` measures file reads during playback, excluding
the injected sleep. `max_gap_ms` spans the previous read's return to the
next read's start. WAV reads give a useful view of refill activity.
Compressed input can serve many refills from one read. Neither gap alone
identifies a scheduling delay or a slow decode. `missing` counts
output frames per stream, whereas `consumed` counts frames taken from its
48 kHz ring. Avoid seeks during measurement because they reset both counters.
With delay injection, a run can pass with missing frames. Check how many
streams were affected and whether each progressed in the final second.

**Startup, live seeks and underruns.** Use the [wait probe](../../tools/benchmarks/audio-playback/Wait.hpp)
to separate initial buffering from gaps after consumption starts. Each run
plays eight independent 48 kHz stereo WAV streams and then seeks each one
to 12 seconds during playback. A resident effect keeps the output running.
The [driver](../../tools/benchmarks/audio-playback/wait.py) saves 30 logs
and a per-stream `streams.csv` in a new directory. Keep the output fixed.

```sh
python3 -B tools/benchmarks/audio-playback/wait.py "$work/audio-playback" "$work/wait"
"$work/audio-playback" --wait 4 4095 2 250
"$work/audio-playback" --wait 4 4096 2 250
```

Arguments are speed (1 or 4), initial prefill (0, 2048, 4095, 4096 or
32768 frames), delayed readers (0–2) and delay in ms (0 without a delay,
1–2000 otherwise). The driver uses 250 ms by default. Pass `--stall-ms 30`
to the driver for a shorter interruption. Each selected reader holds the
read containing the specified zero-based frame once from the start and
once relative to the seek target. The initial prefill is exact. Seeking
discards the old ring and refills in batches of up to 2048 frames. Thus
4095 holds the second batch after a seek, with 2048 frames published.
At 32768, consumption can already have reduced the available frames.
Check `depth` at each injected stall and `overlap_ms` for two readers.

| Per-stream measurement | Interpretation |
|---|---|
| `prefill_ms` | Synchronous prefill before play, excluded from the times below. Zero for a live seek. |
| `batch_ms`, `ready_ms` | Time from the play or seek request to the first worker batch start and to completion of the batch reaching the startup threshold. Already prepared streams report zero for readiness. A full ring needs no refill until playback consumes frames. |
| `first_ms` | Time from that request to the end of the first callback that mixed frames from the requested position, including silent PCM and callback scheduling. Device latency is excluded. |
| `wait_frames` | Output frames held by the mixer in Pending or Seeking before that phase starts. |
| `mixed`, `missing` | Output frames mixed and lost to refill shortages in that phase. A block may contribute to both. |
| `max_gap_frames`, `partial_blocks`, `tail_frames` | Longest consecutive shortage, number of partially supplied mixer blocks and uninterrupted output frames since the last shortage. |

The mixer probe follows the applied seek number and the change in mixed
frames. It checks consumption and underruns before a seek can reset the
stream counters. The two WAV segments start with 1024 silent frames and have distinct
left-channel levels. The probe checks their combined sample sum and the
continuous right-channel effect. It also checks that both stalls actually
overlap when requested and every stream advances after release. Compare
`other_starved` with `starved_streams` to see how many streams lost output
without a delay in their own reader. `recovered` counts only streams that
lost frames and resumed.
Only undelayed runs require zero missing frames. Keep the observed times
and the number of affected streams as measurements.

**Long seeks under load.** Pass the absolute path to a local, seekable input
at least 30 seconds long. The engine can change the working directory at
startup. Use the same file across runs. Choose `wav`, `aiff`, `flac`, `vorbis`,
`opus` or `mp3` to match its format. The optional speed (1 or 4, default 1)
applies only to that input. These commands assume a three-minute Opus file.

```sh
"$work/audio-playback" --seek opus "$work/long.opus"
"$work/audio-playback" --seek opus "$work/long.opus" 4
```

The probe keeps a separate 48 kHz WAV playing and requests bursts of 32
effects about every 50 ms. It prepares the stopped track, plays it for
about 400 ms and waits for detachment before reusing the same decoder.
The first and repeat seeks land two seconds past five sixths of the file
(152 s for a three-minute input). Compare their `seek_batches` to isolate
the work saved by reusing Opus or MP3 history from polling and I/O delays.
The `loop` phase adds a five-second loop
at that five-sixths point and starts 125 ms before its end. `loop_repeat`
reapplies that loop and seeks to the same frame with the decoder's loop
history available. Check the reported source position against the consumed
48 kHz frames, including
the wrap. Both tracks must advance without missing frames, and the mixer
must accept the effects. The [offline comparison](../../Test/Test_AudioStream.cpp)
also checks the mixed samples of all six formats after synchronized starts
and reuse. Independent playback here isolates the impact on the other track.

- `ready_ms` runs from the seek request through preparation until the game
  thread observes readiness, including polling and any worker startup.
  It excludes file open. `play_to_consumed_ms` ends at the first callback
  that mixes that track, even when its samples are silent. Neither includes
  downstream device latency.
- `seek_batches` counts bounded worker calls for the seek. `max_seek_ms`
  includes the first fill if it occurs in the same call. In both load
  modes, `max_fill_ms` measures the longest ordinary refill including reads,
  injected stalls and conversion. `max_batch_gap_ms` measures the longest gap
  between batches of the same stream, including time with a full ring.
  Both include prefetch. Only the probe instruments the worker.
- Process CPU covers the four phases after warmup. Peak resident bytes
  cover the entire process lifetime. The effect counts, background
  underrun total and callback statistics include warmup. Compare multiple
  runs, checking `over_budget` and output settings alongside per-track counts.

**Recovery.** `--recover` stops just the probe's miniaudio device, then
uses the regular update and retry path to reopen the default output. Use
0, 6, 12 and 160 requests to cover silence through bursts exceeding the
voice pool. All requests during the outage should be rejected. The first
resumed frame should carry only the looping track (left 0.125, right 0).
A fresh UI sound after recovery should bring the peak to 0.25. Times start
when the forced stop returns. Use `--switch` separately for real route changes and
the [scripted tests](../../Test/Test_AudioPlaybackSystem.cpp) for failed
reopens and cancellation during the outage.

## MIDI scores and SoundFont rendering

The [MIDI guide](../../app-dev/guides/audio.md#midi-の演奏と表示) covers playing and drawing a score.
Keep the choice of SF2 bank explicit for scores. A Standard MIDI File supplies events,
so loading a score never starts the audio device or invokes an audio decoder.

- The optional [GMGSx bank](../../macOS/App/engine/soundfont/GMGSx.sf2.txt)
  lives in `engine/soundfont/` on both platforms. Keep the two copies of
  `GMGSx.sf2.zstdcmp` identical. macOS bundles the engine directory and
  [Windows](../../WindowsDesktop/App/Resource.rc) embeds the optional resources.
  [LoadDefault()](../../Siv3D/src/Siv3D/SoundFont/SoundFontLoader.cpp) expands
  the bank in memory and passes it to the same SF2 reader as external banks.
  Keep it out of startup extraction so that omitting the resource works even
  after a previous run with the bank present.
- [`Wave::Note()`](../../app-dev/guides/audio.md#楽器の単音を効果音に使う) loads GMGSx for one sound effect.
  It fades the release from `keyUpFrame` only when the synthesizer reports
  `tailLimited`, then removes exact silence at both ends. Keep this processing
  in the wrapper so that `SoundFont::renderNote()` preserves frame positions
  for sequencing and mixing.
- [SMF input](../../Siv3D/src/Siv3D/MIDISequence/SMFReader.cpp) and the
  [builder](../../Siv3D/src/Siv3D/MIDISequenceBuilder/SivMIDISequenceBuilder.cpp)
  feed the same [finalizer](../../Siv3D/src/Siv3D/MIDISequence/MIDISequenceFinalize.cpp).
  Persist physical track order, end ticks and original payloads. Unknown chunks
  and text bytes survive editing. Running status and variable-length encodings
  can change on [output](../../Siv3D/src/Siv3D/MIDISequence/SMFWriter.cpp).
  Track 0 owns the tempo and meter in Format 1. Merge by tick, track and event
  index, preserving the relative order of controllers and keys at the same tick.
- Pair note events FIFO per port, channel and key. Keep forced releases in the
  pairing queue while there are enough note-offs for later attacks. When a
  forced key is played again, count available releases backwards through the
  remaining events once. Reserve releases for the keys still down if some
  are missing. A late release and an omitted release can be ambiguous.
  `UnpairedAfterReset` reports reconciled forced releases. `ClosedAtEnd`
  counts notes still pressed or held by a pedal at the end.
  Generated note pairs must survive that same matching rule. Order simultaneous
  generated releases of one key by attack order within each track. An explicit
  event is a barrier. Keep the builder's input operation number separate from
  both the source event ID and the event index after sorting.
  Sustain and sostenuto affect hold time. Sample decay and voice limits belong
  to the [synthesizer](../development/third-party.md#tinysoundfont).
- The [timeline](../../Siv3D/src/Siv3D/MIDISequence/SivMIDITimeline.cpp)
  and [synthesizer dispatch](../../Siv3D/src/Siv3D/SoundFont/SoundFontMIDI.cpp)
  share one absolute tick-to-frame conversion. Accumulate ticks weighted by
  microseconds per quarter in 128 bits. Round at the target rate once.
  An event can share a frame with a later tick. Converting a rounded frame back
  to ticks can lose that event at the cursor. Keep zero-frame notes for
  `attacksIn()` and skip them in interval searches. The final score frame
  can carry a note-on at the start of the release tail.
- A playback loop returns source-frame bounds. Expansion repeats the completed
  PCM in the same half-open range and keeps a single release tail. Queries map
  an output window back into contiguous source segments, splitting notes at
  the splices. The timeline retains one set of scheduled notes across all passes.
  For a live playback loop, `withLoop()` reuses these data to preview an
  application-selected number of repeats independently of the audio track.
  Tick and frame searches both use 128-note blocks and prefix maxima so a note
  that starts before the visible window remains discoverable.

Run `--test-case=MIDI*,SoundFont*,Wave.Note.*` for the bundled bank and synthetic fixtures, including
[single-note effects](../../Test/Test_WaveNote.cpp),
[timing and search comparisons](../../Test/Test_MIDITimeline.cpp) and
[playback versus expansion](../../Test/Test_MIDILoop.cpp). The latter drives
the mixer in uneven blocks and compares both PCM channels and the playhead.
For visual and device checks, use the [piano roll](../../Test/Manual/MIDIPianoRoll.md).

## Codec I/O

The [reader cursor](../../Siv3D/src/Siv3D/AudioFormat/AudioReaderCursor.hpp)
treats the caller's current position as byte zero. Metadata inspection uses
lookahead. Decoding owns the reader and can advance it. Both paths use the
same WAV chunk parser, with bounds relative to the declared RIFF end.
An odd data chunk excludes its pad byte from the audio length.

WAV and AIFF share an internal [PCM reader](../../Siv3D/src/Siv3D/AudioFormat/PCMReader.hpp).
Each session owns its input and records the absolute start of the validated
sample range. Keep the backing storage of a borrowed memory view alive as
well. Frame seeks are relative to this start even in embedded files.
The declared frame count bounds each read. Reuse the conversion buffer
across reads and read native stereo Float32 directly into the destination.

The streaming readers share a [read result](../../Siv3D/src/Siv3D/AudioFormat/AudioReadResult.hpp).
Consume the returned frames even when the status is `End`. A physical seek
or decode failure can leave the byte cursor ahead of the last valid PCM
position. Discard that call's output and reopen the session on `Error`.
PCM allows seeking back from the end and rejects out-of-range requests
without changing position. See the [partition and seek tests](../../Test/Test_PCMReader.cpp).

### Embedded loop intervals

[`AudioDecoder::GetLoopInfo()`](../../Siv3D/include/Siv3D/AudioDecoder.hpp)
inspects metadata on demand. A reader must support lookahead and stays at
its original position. The result is a single half-open interval in decoded
source frames. Playback ignores these hints until the caller applies
[`setLoopFrames()`](#loop-boundaries) before preparing or starting a track.
See the [loading example](../../app-dev/guides/audio.md#素材のループ情報を使う).

- [WAV](../../Test/Test_AudioLoopInfo.cpp) accepts one forward `smpl` loop
  with integral endpoints. Add one to the inclusive end in 64 bits.
  The caller chooses the repeat count. The explicit query skips PCM to
  find chunks after `data`. Normal metadata and playback stop parsing
  at the start of the samples.
- [Vorbis, Opus and FLAC](../../Test/Test_AudioLoopTags.cpp) share a
  [comment parser](../../Siv3D/src/Siv3D/AudioFormat/AudioLoopTags.hpp).
  Keys are ASCII case-insensitive. Require `LOOPSTART` and either
  `LOOPLENGTH` or an exclusive `LOOPEND`. If both are present they must
  agree. Accept decimal digits only. Reject duplicate fields, overflow
  and empty or reversed intervals. Opus positions count 48 kHz frames
  after pre-skip, with no further offset.
- The Ogg query reads through the comment packet (up to 120 MiB) without
  scanning for the final granule. FLAC skips non-comment blocks, including
  pictures. Check the upper bound for WAV and for FLAC with a known total.
  For all formats, check the return value when applying the interval to
  the track. Header inspection alone cannot establish that it fits or that
  the audio can be decoded.

### Cross-platform codec checks

When a change affects timing or container metadata, save a short sample on
each host and decode the same bytes on both. Record the source rate, channel
count and length in PCM frames. Compare header inspection and actual decoding
separately. A missing `frameCount` means the length is unknown.

Use [opposite-signed impulses in different channels](../../Test/Test_M4AEncoder.cpp)
at the first and last frames to expose lost audio that silence would hide.
At the same sample rate, compare peak positions and their separation. A
common shift with the expected separation suggests leading padding. A
missing peak warrants checking the same file with another decoder. Try
lengths just below, at and above a packet boundary to isolate finalization.

Use the [shared quantizer](../../Siv3D/src/Siv3D/AudioFormat/ClampSample.hpp)
for signed 24- and 32-bit PCM. Scale each sign to its full range in double
precision and round ties away from zero before packing the bytes. This keeps
24-bit samples intact across WAV, AIFF and FLAC. Compare 32-bit integers
directly because decoding to float can hide a one-unit difference.

### AIFF and AIFF-C

The [AIFF decoder](../../Siv3D/include/Siv3D/AudioFormat/AIFFDecoder.hpp) shares
the [PCM reader](../../Siv3D/src/Siv3D/AudioFormat/PCMReader.hpp) with WAV.
AIFF integers are big-endian and signed even at 8 bits. AIFF-C `sowt`
switches the samples to little-endian. Chunk headers stay big-endian.
Convert the extended 80-bit sample rate directly to integer Hz so rounding
does not lose the distinction between a half Hz and the value just below it.

Use the frame count in `COMM` and check that the samples fit in `SSND` after
its offset. The chunks can occur in either order. An empty file can omit
`SSND`. Count the pad between chunks when locating the next header. Core Audio
can omit the final pad from the declared `FORM` size. See the
[format tests](../../Test/Test_AIFFDecoder.cpp) and Apple's
[AIFF](https://mmsp.ece.mcgill.ca/Documents/AudioFormats/AIFF/Docs/AIFF-1.3.pdf)
and [AIFF-C](https://nagasm.org/ASL/sound05/aifc.pdf) specifications.

The [AIFF encoder](../../Siv3D/include/Siv3D/AudioFormat/AIFFEncoder.hpp)
writes uncompressed integer PCM to `.aif` and `.aiff`. Keep `.aifc` for import.
For odd-sized 8-bit mono data the final pad byte counts toward the outer
`FORM` size only. Calculate both sizes before writing, so a forward-only
writer needs no header rewrite.

### AAC-LC import

[AACDecoder](../../Siv3D/include/Siv3D/AudioFormat/AACDecoder.hpp) accepts
ADTS and AAC-LC in M4A. An ID3v2 tag can precede either MP3 or ADTS. Inspect
the first frame after the tag even when the tag exceeds the header buffer.
ADTS inspection leaves the frame count unknown. During decoding, validate
frame boundaries because native decoders may silently discard an incomplete
final frame. ADTS carries no original PCM length, so retain all decoded frames.

On Windows, a valid ADTS header can yield audio information even when the
stream is too short for Media Foundation to decode. The source resolver can
reject a stream with only a few packets, or the Source Reader can reach the
end without producing PCM. Check the decoded Wave separately from the header
and the encoder's supported sample rates.

AAC files can use different major brands, and an M4A brand can also describe
Apple Lossless. Use `ftyp` to select candidates and ask the native backend
to identify the audio track before reporting AAC. Use a valid PCM frame
count when available, and avoid trimming the decoder's output twice.
Core Audio can already account for encoder priming and trailing padding.
Media Foundation can read the stream on a worker thread, so detach the
borrowed reader before returning even when the Source Reader is synchronous.

The [AAC tests](../../Test/Test_AACDecoder.cpp) use
[silent fixtures](../../Test/data/audio/) converted with macOS `afconvert`
from 8,193 frames of signed 16-bit PCM. The mono file uses 44,100 Hz and
`-f adts -d aac`. The stereo files use 48,000 Hz and `-f m4af` with
`-d aac` or `-d alac`.

### M4A export

The [M4A encoder](../../Siv3D/include/Siv3D/AudioFormat/M4AEncoder.hpp)
stores AAC-LC in a single track. Extension-based saving selects it for
`.m4a`. Preserve the ADTS contract of `AudioFormat::AAC` and `saveAAC()`
even with a different filename. Use `encodeM4A()` for a Blob or the
encoder name `U"M4A"` for a seekable writer.

Each native write supplies one raw access unit without ADTS framing.
The file places the audio before the sample table. Patch the media size
relative to the writer's initial position and use file-relative chunk
offsets even when embedding the result. The table needs four bytes per
packet. A forward-only writer cannot patch the media size.

Use the sample rate as both timescales. Keep all packets in the media
timeline. Use an [edit list and roll group](https://developer.apple.com/documentation/quicktime-file-format/using_track_structures_to_represent_encode_delay_explictly)
to select the original frame count after a known prefix. Core Audio reports
its priming. On Windows the first packet can lose the start of the signal,
so feed one silent AAC-LC block before the input for M4A only. Record only
the silence actually added. Media Foundation can return the full packet
timeline, including this prefix and the final padding. Compare the
[decoded signal](#cross-platform-codec-checks) before trimming either end.

[Media Foundation AAC](https://learn.microsoft.com/en-us/windows/win32/medfound/aac-encoder)
can offer HE-AAC and AAC-LC with the same raw payload type. Filter by profile
when enumerating and selecting M4A output types to keep the 1,024-frame
packet duration valid. Request the native sample rate explicitly when
decoding AAC-LC to float PCM. Otherwise the Source Reader can choose twice
the rate for low-rate input. See the [M4A tests](../../Test/Test_M4AEncoder.cpp).

### MP3 decoding

[`GetAudioInfo()`](../../Siv3D/include/Siv3D/AudioFormat/MP3Decoder.hpp)
reads at most 128 KiB. Leave the length unknown if Xing/Info has no count.
Once the total is known, the combined delay and padding must leave at least
one PCM frame. The dr_mp3 length query can ignore a trim that exceeds the
remaining length or scan the whole stream when the count is missing.

When upgrading dr_mp3, preserve the 64-bit multiplication of the Xing/Info
packet count and the audio end before trailing APEv2 and ID3v1 tags. The APEv2 size
includes the footer and excludes the optional header. Both whole-file
and streaming decoders rely on this boundary to recognize the last audio
packet. See the [codec tests](../../Test/Test_AudioCodecIO.cpp).

Allow up to 8 KiB of zeros after a complete packet and before the recognized
end tags. A packet's payload can itself end in zeros. Check the boundary
by walking packet lengths. For whole-file decoding, dr_mp3 uses the next
header to validate a packet unless it ends exactly at EOF. Exclude verified
padding from the final refill, including bytes carried over from the
previous buffer. A short file can reach this point during initialization.
Keep the physical cursor at the tag boundary. Recheck the refill threshold
and buffer layout on dr_mp3 upgrades.

Keep reader exceptions inside the dr_mp3 callbacks so initialization can
release its own buffers on failure. Record the error even on optional tag
seeks. A successful initialization still requires cleanup if the reader
failed during one of those probes.

The [MP3 reader](../../Siv3D/src/Siv3D/AudioFormat/MP3/MP3Reader.hpp) uses
the same tag parser. Without a count, it walks the compressed frames once
at open. Use the bit rate and padding bit of each frame for VBR. The
sample rate and channel count must stay constant. Frames must be contiguous
up to the optional zero padding. Check that padding after the last declared
packet or at the end of the length scan. For tagged files,
a short or long packet count can surface as an error during playback.

Track positions count PCM after removing the delay and padding reported
by dr_mp3. Without gapless metadata the decoder cannot distinguish encoder
padding from intentional silence. For whole-file decoding with LAME
padding and no packet count, trim the tail after decoding. With a known
count dr_mp3 already applies both trims.

A frame can reference audio data in earlier frames through the MP3 bit
reservoir. Save both the reservoir and synthesis history at packet boundaries.
Compare playback positions with raw packet offsets only after accounting
for the encoder and decoder delay.
See the [MP3 reader tests](../../Test/Test_MP3Reader.cpp).

### AAC and MP3 export

[AAC](../../Siv3D/include/Siv3D/AudioFormat/AACEncoder.hpp) writes ADTS
packets to `.aac` files. [MP3](../../Siv3D/include/Siv3D/AudioFormat/MP3Encoder.hpp)
encoding is available on Windows. Query `availableSampleRates()` for stereo
input on the current host. The platform encoders do not resample the input.

Keep initial capability discovery inside the platform error handler. On
Windows it must also run in an MTA. A failed first query must allow a retry.
On macOS, the [cached capabilities](../../Siv3D/src/Siv3D-Platform/macOS/Siv3D/MediaTranscoder/Transcoder/CACommon.mm)
only need to confirm that the requested sample rate and channel count have
at least one nonzero bit rate. For both ADTS and M4A, choose the
[AAC bit rate](../../Siv3D/src/Siv3D-Platform/macOS/Siv3D/MediaTranscoder/Transcoder/AACEncoder_CA.mm)
from the ranges applicable to the actual converter.

Publish a [staged file](../../Siv3D/src/Siv3D/FileSystem/AtomicFileWriter.hpp)
only after the encoder has drained and the output has closed successfully.
A caller-supplied writer can retain a partial stream on failure.

### FLAC

[Native FLAC](../../Siv3D/include/Siv3D/AudioFormat/FLACDecoder.hpp) begins with
`fLaC`. The mandatory STREAMINFO block supplies a 36-bit PCM frame count,
where zero means unknown. Keep header inspection independent of subsequent
blocks, including potentially large cover art. Treat decoder errors as
failures even if libFLAC recovers and delivers more frames.

For [streaming](#streaming-playback), the [FLAC reader](../../Siv3D/src/Siv3D/AudioFormat/FLAC/FLACReader.hpp)
requires a seekable input and a nonzero length in STREAMINFO. It reads the
42-byte prefix at open and leaves metadata traversal and audio decoding
to the worker. The reader reuses one block of stereo PCM. An absolute
seek can deliver a partial block starting at the target inside the seek
call itself. Retain that block for the next read. A seek to the frame
count is a logical end, so it needs no physical seek past the last sample.

Whole-file decoding still accepts unknown lengths and requests MD5
verification from libFLAC. Streaming can skip or repeat frames, so it
checks the blocks it reads and the declared length at natural EOF.
See the [reader tests](../../Test/Test_FLACReader.cpp) and
[loop comparisons](../../Test/Test_AudioStream.cpp).

Match the signed WAV scales when converting integer samples to float. Round
back to the nearest integer on FLAC export to preserve 16- and 24-bit PCM
through an unedited round trip at the same depth. On a seekable writer,
libFLAC rewrites STREAMINFO at finish. Its offsets are relative to the start
of this stream. Restore the end of the encoded data before returning so the
caller can append more data.

See the [Xiph library build notes](../development/third-party.md#libflac-libogg-and-libvorbis).

### Ogg Vorbis and Opus

Select the decoder by the first packet in the Ogg container. An `.ogg` file
can carry either codec. Extension-based saving uses `.ogg` for Vorbis and
`.opus` for Opus. The identification page has no duration, so
`GetAudioInfo()` leaves the frame count unknown and never seeks to the last page.

The [shared Ogg reader](../../Siv3D/src/Siv3D/AudioFormat/OggReader.hpp)
requires a single complete logical stream. Keep CRC, continuity and end-of-stream
checks for both codecs. A recovering decoder such as libopusfile can return a
shortened waveform as a successful decode when the final page is truncated.

The [Vorbis reader](../../Siv3D/src/Siv3D/AudioFormat/OggVorbis/OggVorbisReader.hpp)
keeps the Ogg cursor and synthesis state at stable addresses. Consume only
the frames written to the caller with `vorbis_synthesis_read()`. Drain the
rest before submitting another block or reporting the end of the stream.
libvorbis applies the final granule trim during synthesis. Position counts
decoded source frames independently of page read-ahead.

Use `OpenForStreaming()` to determine the Vorbis length before playback.
The final granule can include a positive starting offset. Derive that
offset from the first known audio granule and the overlap of the initial
packets. Preserve any trim already reflected in the granules. The tail
probe checks the stream serial number and CRC within one maximum Ogg page
of EOF. Reuse the length on rewind. Ordinary sequential decoding via
`Open()` needs no tail probe.

Opening does not validate the entire file. A damaged middle page or a
second stream with the same serial number can remain undetected until a
read or seek reaches it. Treat a mismatch between the decoded frame count
and the declared length as a decode failure.

Seeking through new data still reads and validates the intervening Ogg
pages. After the first known granule, `vorbis_synthesis_trackonly()` skips
PCM synthesis for whole packets that fit within the seek budget. Leave
initial and final trimming to libvorbis. Decode the last skipped packet
again to restore overlap before returning PCM. Its data belongs to libogg
and must be used before advancing the stream.

Keep separate packet positions for the loop start and the most recent
skip so that a seek past the loop preserves its fast return path. Each
position needs both a source frame count and the synthesis granule.
Their origins can differ, and substituting the frame count can change the
final trim. On a backward seek, revalidate the closest usable packet or
restart at the original reader offset. This keeps storage independent of
track length. Short loops can also reuse cached source PCM. See the
[Vorbis tests](../../Test/Test_OggVorbisReader.cpp).

[Ogg Opus](../../Siv3D/include/Siv3D/AudioFormat/OpusDecoder.hpp) uses a 48 kHz
clock. The input rate in `OpusHead` describes the source before encoding.
Apply pre-skip once across packet boundaries. A cropped stream can start at
a positive granule offset, so derive the amount to retain on the last page
from the preceding granule position. Handle a single audio page separately
as specified in [RFC 7845 sections 4.4–4.5](https://www.rfc-editor.org/rfc/rfc7845.html#section-4.4).

The [Opus reader](../../Siv3D/src/Siv3D/AudioFormat/Opus/OpusReader.hpp)
counts the samples in the first completed packets without decoding them.
Subtract the positive starting offset and pre-skip from the final granule
to get the playable length. Bound output by that length and still decode
through EOS to verify it. A trim can span multiple packets on the final
page. Whole-file decoding instead trims the accumulated waveform at EOS
and needs no tail probe.

For sample-exact Opus seeks, decode intervening packets to preserve the
prediction history. The first seek into a long track costs time proportional
to the distance. Each checkpoint needs the libopus decoder state, packet
position and granule accounting immediately before decoding that packet.
Returning there requires rereading the page and decoding from that packet.
Keep this state local to the current decoder.
See the [Opus reader tests](../../Test/Test_OpusReader.cpp) and
[loop tests](../../Test/Test_AudioStream.cpp).

Pass the original rate to [libopusenc](../development/third-party.md#libopus-and-libopusenc)
and feed successive blocks to one encoder. This preserves filter state and
avoids a second full-sized waveform. The encoder rounds the duration up to
whole 48 kHz frames, which can differ by one frame from `WaveProcessing::Resample()`.
