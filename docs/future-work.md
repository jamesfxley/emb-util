# Future work

Each deferral has one entry in the form `EN-03.7` defines.

## FW-1 — Per-allocation tracing

### What is absent

`HeapWatermark` reports net growth since a baseline. It cannot see an
allocation and free that net to zero inside one observation window. A test that
asserts "this path allocates nothing" therefore asserts only that the path ends
no larger than it started. A trace of every allocation would distinguish the
two.

### Why it is not built

The Pico SDK wraps `malloc` and `free` and overrides `operator new` and
`delete`. A second per-allocation hook would be a link conflict and not an
observation. The specification records this under "Constraints and assumptions",
because it drives the design and does more than explain it.

A consumer that is willing to give up `pico_malloc` could hook the allocator
itself. That decision belongs to an application and not to a utility library
that every image in the family links.

### What would have to be true to build it

Either the SDK would have to gain a documented interposition point that does not
conflict with its own wrappers, or the library would have to gain a mode that is
explicitly incompatible with `pico_malloc` and reports that at link time and not
at runtime.

### Version cost

The change would not be breaking under `EN-06.1`. The observation surface would
be additive, and `HeapWatermark` and its guarantee are unaffected (MR-1).

### Affected repositories

pico-util. pico-http and pico-bno085 consume the zero-heap guarantee and would
not change (MR-1).

## FW-2 — On-device evidence for the publication and SPSC contracts

### What is absent

No test runs on a target. The host suite exercises `Published` and the SPSC
`RingBuffer` between two threads, and the cross trees compile and link them for
Cortex-M33 and Cortex-M0+. Nothing exercises a publication or an SPSC handoff
between an interrupt and mainline code on a microcontroller. CR-2 (a seqlock
reader is whole when an interrupt is the writer), CR-3 (a slot-ring interrupt
reader returns a whole value) and CR-9 (an SPSC handoff from an interrupt keeps
order and loses nothing) therefore have no on-device evidence. Their rows in
the specification say so.

### Why it is not built

A device test needs a board, a flashing and capture rig and a firmware SDK. The
repository builds with `arm-none-eabi-gcc` alone and has no such rig. It has no
device suite and no SDK dependency.

### What would have to be true to build it

A rig that runs a firmware image and returns its output to the gate, and an
image that drives many interrupts across the mainline bracket of each case. The
output must be machine-readable so that a missing run fails the gate and is not
read as a pass.

### Version cost

None. The change adds evidence and no API (`EN-06.1`).

### Affected repositories

pico-util. pico-http and pico-bno085 consume the publication and ring types and
would gain the evidence without changing.

## FW-3 — A neutral toolchain image

### What is absent

The continuous-integration jobs and the development container use the image
published for pico-tooling, selected by digest, because it holds
`arm-none-eabi-gcc`. This repository names no image of its own.

### Why it is not built

The image is already pinned and tested, and a second image is a repository to
build, publish and keep current.

### What would have to be true to build it

A published image that holds the toolchain `house.toml` and the gates need,
`arm-none-eabi-gcc` among them, with no dependency on pico-tooling. The
`ci.container` digest and the `image` of the development container would then
change together.

### Version cost

None. The image is not part of the shipped package.

### Affected repositories

pico-util, and any repository that takes the pico-tooling image for its
cross compiler.
