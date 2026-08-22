Code Generation
===============

Pipeline
--------

``templates/generator/generateDefinition.py.in`` is configured by CMake for each consumer: the test executable and both example projects. At build time, it uses ``cmsis_svd`` to parse the selected device SVD and Jinja2 to render ``templates/peripherals/single.jinja2`` once per peripheral.

The output is ``<build-directory>/generated/<PERIPHERAL>.hpp``. The test generator also emits ``TypeSafeRegisterConformance.cpp``, which includes every generated peripheral and verifies addresses, field masks, enum values, and array sizes at compile time. Generated files are build artifacts and should not be edited or committed. Change the Python generator or Jinja template when generated output needs to change.

.. mermaid::

   flowchart LR
     Input[CMSIS-SVD file] --> Parser[cmsis-svd parser]
     Input --> RangeFix[Numeric range extraction]
     Parser --> Model[Validated generator model]
     RangeFix --> Model
     AliasJson[Optional atomic alias JSON] --> Model
     Model --> Checks{Validation}
     Checks -->|Invalid| Error[Contextual generation error]
     Checks -->|Valid| Jinja[Jinja templates]
     Jinja --> Headers[Peripheral headers]
     Jinja --> Conformance[Conformance translation unit]
     Headers --> Compiler[C++23 compiler]
     Conformance --> Compiler

Configuration
-------------

``CHIP_MANUFACTURER`` selects the SVD vendor and defaults to ``STMicro`` at the top level. ``CHIP_FAMILY`` selects the SVD filename and defaults to ``STM32F20x.svd``. The Nordic example supplies ``Nordic`` and ``nrf9160.svd`` when those variables are not already set.

For a different device, provide the variables at configure time:

.. code-block:: bash

   cmake --preset clang-22-debug \
     -DCHIP_MANUFACTURER=STMicro \
     -DCHIP_FAMILY=STM32F20x.svd

The selected file must exist below ``${CMSIS_SVD_DATA_DIR}/data/<manufacturer>/``. During configuration, the project verifies that the active Python interpreter can import both ``cmsis_svd`` and ``jinja2``.

Atomic Alias Overrides
----------------------

CMSIS-SVD ``alternateRegister`` describes another view of the same address; it does not imply atomic bit behavior. Devices with dedicated SET, CLEAR, or TOGGLE addresses can provide an explicit JSON override through ``TYPESAFE_REGISTER_ATOMIC_ALIASES_FILE``. Keys use ``<peripheral>.<register>`` and values are absolute addresses:

.. code-block:: json

   {
     "GPIOA.ODR": {
       "set": 1073872944,
       "clear": 1073872948,
       "toggle": 1073872952
     }
   }

Unspecified operations remain zero and use ordinary constrained read-modify-write behavior when that behavior is safe.

Identifier Handling
-------------------

The generator converts non-C++ identifier characters to underscores, prefixes identifiers that begin with a digit, and disambiguates collisions with numeric suffixes. Cluster offsets and paths are preserved; compatibility names remain at peripheral scope, while structured views are available below ``<PERIPHERAL>::Clusters``. Register arrays retain their increment and ``dimIndex`` labels.

Generation rejects unknown access and side-effect values, unsupported register widths, fields outside their register, overlapping fields, invalid reset values, inconsistent array dimensions, and conflicting-width register aliases. Same-address views share host storage. Numeric write ranges are recovered directly from the XML to compensate for ``cmsis-svd`` versions that parse those bounds as booleans.

Generated metadata includes field descriptions and bit ranges, enum names and values, write constraints, cluster paths, array dimensions, alternate-register relationships, and configured atomic aliases. The curated ``test/fixtures/generator.svd`` fixture covers these generator-specific behaviors independently of the external SVD corpus.

.. mermaid::

   flowchart TB
     Peripheral --> Register
     Peripheral --> Cluster
     Cluster --> NestedRegister[Register or register array]
     Register --> Fields
     NestedRegister --> Fields
     Fields --> Access[Access and side-effect policy]
     Fields --> Constraint[Write constraint]
     Fields --> EnumValues[Enumerated values]
     Register --> Alias[Alternate and atomic aliases]
     NestedRegister --> Dim[Dimension and index labels]