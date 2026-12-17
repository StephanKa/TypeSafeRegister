How the Repository Works
========================

TypeSafeRegister separates device descriptions, code generation, reusable C++ implementation, and consumers. A CMSIS-SVD file describes a microcontroller's peripherals. CMake configures a Python generator for the tests and the standard examples, and their builds depend on generation. The resulting C++ types use the common headers in ``include/`` to enforce the SVD's access rules at compile time.

Repository Structure
--------------------

``include/`` is the reusable header-only implementation. It defines register, register-array, runtime-array-reference, bit-field, enumerated-field, backend, access-control, metadata, and output types.

``templates/generator/`` contains the Python generator template; ``templates/peripherals/`` contains the Jinja templates. Together they validate and transform SVD data into C++ namespaces, field descriptors, policy-aware register objects, metadata tables, and a conformance translation unit.

``examples/`` contains STMicro and Nordic programs. ``test/`` contains Catch2 tests that run against simulated generated registers. ``cmake/`` provides dependency setup, toolchains, warnings, formatting, static analysis, Doxygen, and Sphinx integration. ``docs/`` contains this Sphinx documentation source.

The diagram below shows the standard generation and consumer paths; the documentation flow is shown separately.

.. mermaid::

   flowchart TB
       CMake[CMake configuration and generation targets] --> Generator[Configured Python generator]
       GeneratorSource[templates/generator/ Python template] --> Generator
       SVD[Selected CMSIS-SVD] --> Generator
       Aliases[Optional atomic alias JSON] --> Generator
       Templates[templates/peripherals/ Jinja templates] --> Generator
       Generator --> Generated[Peripheral headers in build directory]
       Generator --> Conformance[Conformance translation unit in build directory]
       Generated --> Examples[Standard examples]
       Generated --> Tests[Catch2 tests]
       Include[include/ header-only runtime] --> Examples
       Include --> Tests
       Conformance --> Tests
       Examples --> Host[Host simulation or cross-compiled firmware]
       Tests --> Simulation[Host simulation]

Generation and Build Flow
-------------------------

During configuration, CMake sets default ``CHIP_MANUFACTURER`` and ``CHIP_FAMILY`` values, locates CMSIS-SVD data, and verifies the Python modules used by the generator. The tests use the configured device values; the STMicro and Nordic examples each set their own device values. Each configures a copy of the generator with its build paths and runs it before compiling the executable. The generator produces conformance checks for each, but only the test executable compiles the generated translation unit.

.. mermaid::

   sequenceDiagram
       participant Developer
       participant CMake
       participant Python as Python generator
       participant SVD as CMSIS-SVD data
       participant Jinja as Jinja templates
       participant CXX as C++ compiler
       Developer->>CMake: Configure preset and device variables
       CMake->>SVD: Check or fetch data checkout
       CMake->>Python: Configure generateDefinition.py
       Developer->>CMake: Build test or example target
       CMake->>Python: Run generation dependency
       Python->>SVD: Open selected file and parse device data
       Python->>Jinja: Render peripherals and conformance checks
       Jinja-->>Python: Rendered C++
       Python-->>CMake: Write generated headers and conformance source
       CMake->>CXX: Compile consumer with generated and include/ headers
       Note over CMake,CXX: Tests also compile the conformance source

The optional C++26 reflection example is a separate experimental path and does not use this Python generation target.

Runtime Model
-------------

Generated fields carry their bit range, access mode, write constraint, enumerated values, and SVD side-effect metadata as template arguments. Generated ``PolicyRegister`` instances also retain register-level side effects and optional atomic alias addresses. ``BasicRegister`` uses that information to remove unsafe reads and read-modify-write operations from overload resolution.

.. mermaid::

   flowchart LR
       Application[Application code] --> Register[Generated Register object]
       Field[Generated field descriptor] --> Register
       Register --> Constraint{Access, value, and side-effect constraints}
       Constraint --> Backend{Selected backend}
       Backend -->|Default without MMIO macro| Simulation[Address-keyed shared simulation]
       Backend -->|Default with MMIO macro| MMIO[Volatile memory-mapped I/O]
       Backend -->|Explicit backend| Custom[User-supplied backend]
       MMIO --> Hardware[Peripheral register address]

``Register`` and ``RegisterArray`` are compatibility aliases that select ``details::DefaultRegisterBackend``. The default is ``MmioBackend`` when ``TYPESAFE_REGISTER_MMIO`` is defined and ``SimulationBackend`` otherwise; the project's CMake defines that macro for cross builds. Advanced users can instantiate ``BasicRegister`` or ``BasicRegisterArray`` with another backend satisfying the backend concept.

Simulation storage is keyed by address and width, so overlapping SVD register views and runtime array references share state. It models reset values, write-once access, modified writes, and clear/set read actions. Device-specific ``readAction=modify`` behavior is supplied through a hook. MMIO operations remain direct volatile loads or stores; configured atomic aliases replace eligible read-modify-write sequences with one alias write.

Documentation Flow
------------------

When ``ENABLE_SPHINX=ON`` is configured, the ``sphinx-docs`` target first generates Doxygen XML from ``include/``. Sphinx combines those API comments with the hand-written pages in ``docs/source/``. Breathe renders the C++ API reference, and ``sphinxcontrib-mermaid`` renders the diagrams in this page.

.. mermaid::

   flowchart LR
       Headers[Public headers and Doxygen comments] --> Doxygen[Doxygen XML]
       Pages[docs/source reStructuredText] --> Sphinx[Sphinx]
       Doxygen --> Breathe[Breathe]
       Breathe --> Sphinx
       Mermaid[Mermaid directives] --> Sphinx
       Sphinx --> HTML[Build directory docs/html/index.html]