# streaming

One program renders a 3D scene and streams it as video to another program over WebRTC; the other one shows the
video and sends the mouse back, so the scene can be turned from the far end. A test of how fast the whole way from
rendering to the screen can be. Desktop only: the browser build skips this directory.

| Target | What it is |
| --- | --- |
| `streaming_signaling_server` | A WebSocket server that introduces the streamer and the receiver to each other: it passes on their WebRTC offers and answers. After that the two talk directly |
| `streaming_streamer` | Renders a coloured cube, reads every frame back from the GPU, encodes it with FFmpeg (H.264 by default) and sends the packets over a WebRTC data channel. Applies the input that comes back. When the receiver falls behind, it sends only every second or fourth frame |
| `streaming_receiver` | Decodes the packets with FFmpeg and shows them as a texture. Sends its mouse and keyboard back as JSON, and acknowledges every frame so the streamer knows how far behind it is |
| `streaming_encode_decode` | The same encoding and decoding with no network: renders a few seconds into memory, then plays them back. For trying codecs and settings |
| [`streaming_common`](streaming_common) | The encoder and the decoder, the header of a packet, the stream settings, and timing of each stage of the pipeline |

The way a frame goes:

```text
render ─► read back (two PBOs in turn) ─► RGB to YUV ─► encode ─► data channel ─► decode ─► YUV to RGB ─► texture
                                                                       ▲                                     │
                                                                       └──────────── input, acks ◄───────────┘
```

## Running

Build the three programs with the `ninja` preset, then start them in this order, each in its own terminal, with
[`run_streaming.sh`](../run_streaming.sh) from the top of the repository:

```bash
./run_streaming.sh server
./run_streaming.sh receiver
./run_streaming.sh streamer
```

Drag in the receiver's window to turn the cube, the wheel zooms, the right button starts and stops it turning by itself.

The script gives both ends a session folder in `benchmark_logs/` for their timing logs; the receiver closes itself
after 20 reports (`--stats-reports 0` keeps it open). Options of the programs (`--help` lists them all):

| Program | Options |
| --- | --- |
| server | `--port` (11100) |
| streamer | `--ip`, `--port`, `--width` `--height` (1024 x 768), `--fps` (30), `--codec` (`h264`, `mpeg4`, ...), `--no-stun` for a local network |
| receiver | `--ip`, `--port`, `--stats-log`, `--stats-reports` |
| encode_decode | `--width` `--height` (512 x 512), `--fps`, `--codec`, `--length_s` (3) |

The timing of the stages is measured when the CMake option `STREAMING_PIPELINE_STATS` is on (the default); off, it
costs nothing.
