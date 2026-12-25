Core Concepts
=============

Generated Types
---------------

Each SVD peripheral becomes a header in the active build directory's ``generated/`` folder. A peripheral type exposes its registers as static objects, and each register owns generated field descriptor types. The generated metadata also records peripheral base addresses, register descriptions, interrupts, and address blocks.

The core public headers in ``include/`` provide ``Register``, ``RegisterArray``, ``BitField``, ``EnumeratedField``, backend policies, access markers, and compile-time metadata. Generated headers include these building blocks rather than duplicating their implementation.

Access Safety
-------------

The SVD access mode is encoded in each register and field type. ``READONLY`` objects permit reads, ``WRITEONLY`` objects permit writes, and ``READWRITE`` objects permit both. ``WRITEONCE`` and ``READWRITEONCE`` preserve the corresponding CMSIS-SVD access modes. Host simulation ignores writes after the first write to a write-once register until it is reset. Attempts to use an unavailable operation fail through constrained C++ interfaces during compilation.

For ordinary fields, use ``read(field)`` to retrieve an unshifted value and ``replace(field, value)`` to update only that field. ``tryReplace(field, value)`` checks SVD range and enumerated-value constraints, while ``replace<Field, Value>()`` performs the same check at compile time. Enumerated fields use ``set(field, Enum::Value)``, ``trySet(field, Enum::Value)``, and ``readEnum(field)``. ``readEnum`` returns ``std::expected`` so an undocumented hardware value remains observable as the error value.

Read-modify-write operations are available only when the register is readable and writable and neither the register nor any of its fields declares an incompatible side effect. This applies to ``|=``, ``&=``, ``^=``, ``setBits()``, ``clearBits()``, ``toggleBits()``, ``replace()``, ``write()``, and ``modify()``. Use ``writeRaw(value)`` when a write-only command register requires one direct bus write.

.. mermaid::

   flowchart TD
	   Request[Requested register operation] --> Kind{Operation kind}
	   Kind -->|Ordinary read| Readable{Readable and side-effect free?}
	   Readable -->|Yes| Read[Compile one register read]
	   Readable -->|No| RejectRead[Reject at compile time]
	   Kind -->|Read-modify-write| RmwSafe{Readable, writable, and policy safe?}
	   RmwSafe -->|Yes| Rmw[Compile one read and one write]
	   RmwSafe -->|No| RejectRmw[Reject at compile time]
	   Kind -->|Direct command| Writable{Writable?}
	   Writable -->|Yes| Raw[writeRaw or named command]
	   Writable -->|No| RejectWrite[Reject at compile time]

SVD Side Effects
----------------

SVD ``modifiedWriteValues`` and ``readAction`` metadata are preserved by generated descriptors and register types. Command-style fields expose ``clear()``, ``set()``, or ``toggle()`` for one-to and zero-to operations. Fields using ``modifiedWriteValues=modify`` use ``writeModified(field, value)``. Register-level modified-write policies are applied by ``writeRaw()`` in host simulation and remain a single write on hardware.

Use ``readWithAction(field)`` for fields that clear, set, or modify state when read. ``readAndClear(field)`` remains a constrained convenience operation for clear-on-read fields. Device-specific ``readAction=modify`` behavior has no universal CMSIS-SVD transformation, so host tests configure it with ``setReadModifyHook()``. Ordinary ``read()`` and ``operator()`` are unavailable when a read would have an SVD side effect.

.. mermaid::

   sequenceDiagram
	   participant App as Application
	   participant Register as PolicyRegister
	   participant Backend
	   participant State as Hardware or simulated state
	   App->>Register: readWithAction(field)
	   Register->>Backend: one read(address)
	   Backend->>State: load value
	   State-->>Backend: snapshot
	   Backend-->>Register: snapshot
	   alt Hardware backend
		   Note over State: Device applies the SVD side effect
	   else Simulation backend
		   Register->>Backend: apply clear, set, or modify hook
		   Backend->>State: update shared address state
	   end
	   Register-->>App: unshifted field value

Host Simulation and Hardware
----------------------------

For normal host builds, ``details::SimulationBackend`` stores values by address and register width. Register aliases therefore observe the same state, array elements can be addressed dynamically, and SVD read/write side effects are modeled. ``reset()`` restores one register, ``SimulationBackend::resetAll()`` clears all simulated state, and simulation-only ``peek()`` observes state without triggering a read action.

Cross compilation defines ``TYPESAFE_REGISTER_MMIO`` and selects ``details::MmioBackend``; registers then read and write their hardware address through volatile memory-mapped I/O. ``BasicRegister`` and ``BasicRegisterArray`` accept a custom backend for tracing or specialized tests, while the ``Register`` and ``RegisterArray`` aliases select the default backend.

Generated ``Peripheral<BaseAddress, Backend = details::DefaultRegisterBackend>`` models also accept a custom backend. The selection propagates through individual registers, arrays with compile-time or runtime indexing, nested clusters, and derived peripherals. Existing ``Peripheral<BaseAddress>`` uses and namespace-level register objects retain their default backend.

An application-supplied I2C or SPI backend must satisfy ``details::RegisterBackend`` and handle transport framing, byte order, address translation, and bus errors itself. The existing backend interface returns register values directly rather than bus-error results. SVD layout checks remain byte-oriented; a backend using scaled SVD offsets must translate them into the device's register indices.

Hardware accesses are observable operations. Do not remove, duplicate, cache, or reorder register reads and writes without understanding the device reference manual. ``volatile`` preserves the access operation; it does not provide thread synchronization or atomicity.

Register Arrays and Atomic Aliases
----------------------------------

``RegisterArray::at<Index>()`` retains compile-time bounds checking and a compile-time address. ``RegisterArray::at(index)`` returns ``std::expected<RuntimeRegisterRef, details::ArrayIndexError>`` for dynamic indexing. Generated ``dimIndex`` labels are emitted as a scoped enum and a string metadata table.

Some devices provide write-only SET, CLEAR, or TOGGLE aliases. When an explicit atomic-alias map is configured, ``setBits()``, ``clearBits()``, and ``toggleBits()`` issue one write to that alias instead of an interrupt-sensitive read-modify-write. ``alternateRegister`` is treated as an overlapping register view and is not assumed to be atomic.

.. mermaid::

   flowchart LR
	   Bits[setBits, clearBits, or toggleBits] --> Alias{Atomic alias configured?}
	   Alias -->|Yes| AliasWrite[One write to alias address]
	   Alias -->|No| Safe{Ordinary RMW safe?}
	   Safe -->|Yes| NormalRmw[Read primary address, then write]
	   Safe -->|No| CompileError[Operation unavailable]
	   AliasWrite --> Primary[Primary register state]
	   NormalRmw --> Primary
	   ViewA[Alternate register view] --> Shared[Shared address storage]
	   ViewB[Primary register view] --> Shared

Output
------

Set ``ENABLE_OUTPUT=ON`` to enable register-map dumps and formatted output. C++20 and newer builds use ``std::format``; explicit pre-C++20 compatibility configurations use ``{fmt}`` instead.