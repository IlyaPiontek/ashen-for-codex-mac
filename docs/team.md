# ASHEN two-Mac rendering

The Air coordinates a single native master. The Pro connects for one job. Both users must be signed in to a graphics session on the same trusted private network. Use Ethernet when available. No Remote Login or permanent background services are required.

## ASTRA example

1. On the coordinator run the first command below. If macOS prompts, allow local network access for the render. The listener accepts one connection on TCP 49172 for up to five minutes.
2. On the worker run the second command below. Type the ten-digit code from the Air in the Pro Terminal. It is hidden while typing. The Pro verifies the Air certificate before sending the code. A failed connection may require restarting both commands.

Air, from the workspace root

    ./ashen render "ASTRA" --team

Pro, from ~/ASHEN

    ./ashen worker "ASTRA" --connect render-host.local

If Bonjour cannot find the Air, substitute the Air's private IPv4 address. Use matching --port values if necessary. Do not expose this port to the internet. Leave both Macs awake. Stop with Control-C. A new job generates a fresh code.

## Your own films

Copy the same trusted film inputs to Films/<title> on both Macs. Include film.json, Scene, Look, required Assets and Production/native.json where applicable. Include the audio referenced by the config so local validation succeeds. Leave Renders, .build, History and private credentials out. Transfer only files you are authorized to use. The worker compiles the chosen local C++ project, so inspect its source first. Never run untrusted films. The network protocol does not accept uploads of scene code or commands.

Run the commands above with your film title on both machines. For alternate modes use matching --mode values. Set --start and --end (exclusive) on the Air only. Quality defaults to the film master and may be lowered on the Air. Both machines need matching engine sources, shaders, scene inputs, configured textures and settings. Proof selection and work range come from the Air. The worker does not need the same folder name.

Only use independent-frame native C++/GLSL scenes. Simulations depending on previous frame state must be baked first or rendered locally. Mark such projects with "stateful": true in film.json to block team runs. Blender Studio jobs use their existing pipeline. Both GPUs draw the initial frame and must agree on triangle counts and pixel RMS within 1 level per RGB channel. This single control cannot prove every frame matches. Keep inputs unchanged during rendering and review the result.

The Pro sends losslessly compressed RGB in small batches. The Air restores frame order, saves proofs and runs the normal encoder and audio pipeline once. A lost connection after the control triggers local completion of outstanding frames on independent scenes. Look for team.disconnect in report.json. Team jobs bypass finished-movie cache reads and writes. Existing local rendering is unchanged. For testing on the Air alone use --team-test instead of --team.

Read Films/<title>/Renders/<job>/report.json and Breakdown.md on the Air. Compare render_and_encode_seconds, which includes the control and transfers. total_seconds also counts waiting for the Pro. Count team.worker_frames to verify contribution. The Pro may be faster alone for light scenes or slow Wi-Fi.

The Air retains .ashen-private/distributed/key.pem. Never copy it. The Pro receives only air.pem. Before first use generate a fresh private key and self-signed certificate on the Air, and replace only the public certificate on the Pro through a trusted transfer.
