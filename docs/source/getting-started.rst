Getting Started
===============

Prerequisites
-------------

Install CMake 3.23 or newer, Conan 2, Git, a compiler supported by the chosen preset, and
the Python dependencies used by the generator. Install ``uv`` to build the Sphinx
documentation:

.. code-block:: powershell

   python -m pip install cmsis-svd jinja2 conan

The generator also needs a CMSIS SVD data checkout. Set ``CMSIS_SVD_DATA_DIR`` to a checkout that contains ``data/``, or use ``-DFETCH_CMSIS_SVD_DATA=ON`` when configuring to let CMake fetch it.

Build and Test
--------------

On Windows with MSYS2 MinGW, configure, build, and test with:

.. code-block:: powershell

   cmake --preset win32-gcc-x64-mingw-debug
   cmake --build --preset win32-gcc-x64-mingw-debug
   ctest --preset win32-gcc-x64-mingw-debug --output-on-failure

For Visual Studio 2022, replace the preset with ``windows-2022-debug``. Linux CI supports GCC 14 through 16 and Clang 20 through 22; for example, use ``clang-22-debug``.

Consume the Installed Library
-----------------------------

Install the runtime headers and CMake package from an existing build tree:

.. code-block:: powershell

   cmake --install build/debug/win32-gcc-x64-mingw-debug --prefix C:/TypeSafeRegister

Consumers can then use the exported interface target:

.. code-block:: cmake

   find_package(TypeSafeRegister CONFIG REQUIRED)
   target_link_libraries(firmware PRIVATE TypeSafeRegister::TypeSafeRegister)

The Conan package reference is ``typesafe-register/1.0.0`` and exports the same CMake target name. Device-specific generated headers are produced by the consuming firmware's selected SVD rather than bundled into the runtime package.

.. mermaid::

   flowchart LR
      Runtime[Installed runtime package] --> Target[TypeSafeRegister::TypeSafeRegister]
      SVD[Application-selected SVD] --> Generator[Application generation step]
      Generator --> DeviceHeaders[Generated device headers]
      Target --> Firmware[Firmware target]
      DeviceHeaders --> Firmware

Build This Documentation
------------------------

The documentation build uses Doxygen to generate XML from the public headers, then uses Sphinx and Breathe to render the hand-written pages and API reference as HTML.

Create a Python environment, install the documentation packages, and point CMake at that same interpreter:

.. code-block:: powershell

   uv venv .venv
   uv pip install --python .venv\Scripts\python.exe -r docs/requirements.txt

Configure with Sphinx enabled and then build the documentation target:

.. code-block:: powershell

   cmake --preset win32-gcc-x64-mingw-debug -DPython_EXECUTABLE="$PWD\.venv\Scripts\python.exe" -DENABLE_SPHINX=ON
   cmake --build build/debug/win32-gcc-x64-mingw-debug --target sphinx-docs

The HTML site is written to ``build/debug/win32-gcc-x64-mingw-debug/docs/html/index.html``. Doxygen XML is retained under ``build/debug/win32-gcc-x64-mingw-debug/docs/doxygen/xml/``.

Enabling Sphinx requires Doxygen and the Python packages in ``docs/requirements.txt``; it is opt-in so ordinary builds do not need them. ``-DENABLE_DOXYGEN=ON`` enables the separate legacy ``doxygen-docs`` target instead and does not build the Sphinx/Breathe site.