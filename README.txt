Aster Engine
============

Aster Engine is a small 2D graphics and animation engine written in C99.
It provides drawing, image processing, particles, noise, random numbers,
PPM and GIF output, and optional Scene and Fireworks add-ons.

Requirements
------------

- A C99 compiler (GCC or Clang)
- make and a POSIX shell
- The C math library

Build the Core library
----------------------

    make

Run the tests
-------------

    make test

Build optional image output
---------------------------

    make output

Build one unified library (recommended for team integration)
------------------------------------------------------------

    make bundle

This creates build/libaster_engine.a containing Core, image Output, Scene,
and Fireworks. Application code can include the public headers and link this
single archive:

    cc -std=c99 -Iinclude -Iaddons/shared/include \
       -Iaddons/scene/include -Iaddons/fireworks/include \
       main.c build/libaster_engine.a -lm -o app

Run the unified-library integration tests with:

    make test-bundle

Build the add-ons
-----------------

    make -C addons/scene
    make -C addons/fireworks

Clean generated files
---------------------

    make clean

The default build uses C99 and does not require a third-party graphics
library. GNU make is supported. A BSD make entry point is also provided:

    bmake -f Makefile.bsd

Licence
-------

See LICENSE.txt. Non-commercial use for personal, educational and research
purposes is permitted under its terms. Commercial use requires the author's
prior written permission. Use of this source code to train or fine-tune AI
models is not permitted. AI-assisted code reading, questions, debugging and
development assistance are permitted.
