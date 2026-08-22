How the Repository Works
========================

TypeSafeRegister separates device descriptions, code generation, reusable C++ implementation, and consumers. A CMSIS-SVD file is the source of truth for a microcontroller's peripherals. CMake selects the SVD, configures a Python generator, and makes each consumer build depend on the generated headers. The resulting C++ types use the common headers in ``include/`` to enforce the SVD's access rules at compile time.

Repository Structure
--------------------

``include/`` is the reusable header-only implementation. It defines register, register-array, runtime-array-reference, bit-field, enumerated-field, backend, access-control, metadata, and output types.

``templates/`` contains the Python generator template and Jinja templates. These validate SVD data and transform it into C++ namespaces, field descriptors, policy-aware register objects, metadata tables, and a conformance translation unit.

``examples/`` contains STMicro and Nordic programs. ``test/`` contains Catch2 tests that run against simulated generated registers. ``cmake/`` provides dependency setup, toolchains, warnings, formatting, static analysis, Doxygen, and Sphinx integration. ``docs/`` contains this Sphinx documentation source.

.. mermaid::

   flowchart TB
       SVD[CMSIS-SVD data] --> CMake[CMake configuration]
       CMake --> Generator[Configured Python generator]
       Generator --> Template[Jinja peripheral template]
       Template --> Generated[Generated peripheral headers]
       Template --> Conformance[Generated conformance checks]
       Include[include/ runtime headers] --> Consumers
       Generated --> Consumers[Examples and Catch2 tests]
       Conformance --> Consumers
       Consumers --> Host[Host simulation]
       Consumers --> Target[Cross-compiled firmware]

Generation and Build Flow
-------------------------

During configuration, CMake chooses ``CHIP_MANUFACTURER`` and ``CHIP_FAMILY``, locates CMSIS-SVD data, and verifies the Python modules used by the generator. Each example and the tests configure their own copy of the generator with the corresponding build paths. The generated headers are created before the relevant executable compiles.

.. mermaid::

   sequenceDiagram
       participant Developer
       participant CMake
       participant Python as Python generator
       participant SVD as CMSIS-SVD data
       participant Jinja as Jinja template
       participant CXX as C++ compiler
       Developer->>CMake: Configure preset and device variables
       CMake->>SVD: Locate selected manufacturer and SVD file
       CMake->>Python: Configure generateDefinition.py
       Developer->>CMake: Build test or example target
       CMake->>Python: Run generation dependency
       Python->>SVD: Parse and validate peripherals, clusters, registers, fields
       Python->>Jinja: Render each peripheral
       Jinja-->>CMake: generated/<PERIPHERAL>.hpp
       Jinja-->>CMake: generated/TypeSafeRegisterConformance.cpp
       CMake->>CXX: Compile consumer with generated and include/ headers

Runtime Model
-------------

Generated fields carry their bit range, access mode, write constraint, enumerated values, and SVD side-effect metadata as template arguments. Generated ``PolicyRegister`` instances also retain register-level side effects and optional atomic alias addresses. ``BasicRegister`` uses that information to remove unsafe reads and read-modify-write operations from overload resolution.

.. mermaid::

   flowchart LR
       Application[Application code] --> Register[Generated Register object]
       Field[Generated field descriptor] --> Register
       Register --> Constraint{Access, value, and side-effect constraints}
       Constraint --> Backend{Selected backend}
       Backend -->|Host build| Simulation[Address-keyed shared simulation]
       Backend -->|Cross build| MMIO[Volatile memory-mapped I/O]
       Simulation --> Tests[Catch2 tests]
       MMIO --> Hardware[Peripheral register address]

``Register`` and ``RegisterArray`` are compatibility aliases that select ``details::DefaultRegisterBackend``. Host builds select ``SimulationBackend`` and cross builds select ``MmioBackend``. Advanced users can instantiate ``BasicRegister`` or ``BasicRegisterArray`` with another backend satisfying the backend concept.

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
       Sphinx --> HTML[docs/html/index.html]