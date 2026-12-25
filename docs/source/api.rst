API Reference
=============

The ``sphinx-docs`` target runs Doxygen over the public headers in ``include/`` and writes XML under ``<build-directory>/docs/doxygen/xml/``. Breathe renders that XML in this Sphinx page. Doxygen is configured with ``EXTRACT_ALL=YES`` so public declarations are included even when they do not have Doxygen comments.

Register Types
--------------

``Register`` is the default-backend alias for ``BasicRegister``. Namespace-level generated register objects use ``PolicyRegister`` to retain register-level SVD policies; ``Peripheral<BaseAddress, Backend>`` models use ``BasicRegister`` with the selected backend and the same policies.

.. doxygenclass:: BasicRegister

The available members depend on the generated access and side-effect policies:

* ``operator()`` and ``read(field)`` perform ordinary, side-effect-free reads.
* ``readEnum(field)`` returns a decoded enum or the unknown raw value through ``std::expected``.
* ``readWithAction(field)`` and ``readAndClear(field)`` make read side effects explicit.
* ``writeRaw(value)`` performs one write without an implicit read.
* ``replace``, ``tryReplace``, ``set``, and ``trySet`` update typed fields.
* ``setBits``, ``clearBits``, and ``toggleBits`` use atomic aliases when configured and otherwise require safe read-modify-write semantics.
* ``clear(field)``, ``set(field)``, ``toggle(field)``, and ``writeModified(field, value)`` implement generated modified-write policies.
* ``modify(callable)`` performs a constrained read-modify-write transformation.
* ``reset()``, simulation-only ``peek()``, and ``setReadModifyHook()`` support deterministic host tests.

``RegisterArray`` is the default-backend alias for ``BasicRegisterArray``.

.. doxygenclass:: BasicRegisterArray
   :members:

.. doxygenclass:: RuntimeRegisterRef
   :members:

Backends
--------

.. doxygenstruct:: details::MmioBackend
   :members:

.. doxygenstruct:: details::SimulationBackend
   :members:

Field Types
-----------

.. doxygenstruct:: BitField
   :members:

.. doxygenstruct:: EnumeratedField
   :members:

Compile-Time Utilities
----------------------

.. doxygenstruct:: Element
   :members:

.. doxygenclass:: details::CompileTimeMapImpl
   :members:

SVD Metadata
------------

.. doxygenenum:: details::Access

.. doxygenenum:: details::ModifiedWriteValue

.. doxygenenum:: details::ReadAction

.. doxygenenum:: details::WriteConstraintKind

.. doxygenenum:: details::WriteError

.. doxygenenum:: details::ArrayIndexError

.. doxygenstruct:: details::WriteConstraint
   :members:

.. doxygenstruct:: details::EnumeratedValueInfo
   :members:

.. doxygenstruct:: details::FieldInfo
   :members:

.. doxygenstruct:: details::AtomicAliasInfo
   :members:

.. doxygenstruct:: details::RegisterInfo
   :members:

.. doxygenstruct:: details::RegisterArrayInfo
   :members:

.. doxygenstruct:: details::AddressBlockInfo
   :members:

.. doxygenstruct:: details::InterruptInfo
   :members:

.. doxygenstruct:: details::PeripheralInfo
   :members: