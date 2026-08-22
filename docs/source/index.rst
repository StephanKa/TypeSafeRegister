TypeSafeRegister
================

TypeSafeRegister generates C++ types from CMSIS-SVD files so peripheral register access is checked at compile time. Generated register and field types preserve access permissions, bit ranges, enumerations, constraints, arrays, aliases, clusters, and SVD-defined side effects. The project targets C++23 and provides policy-aware host simulation, volatile memory-mapped I/O, generated conformance checks, and installable CMake and Conan packages.

.. toctree::
   :maxdepth: 2
   :caption: Contents

   getting-started
   architecture
   concepts
   generation
   configuration
   examples
   development
   api