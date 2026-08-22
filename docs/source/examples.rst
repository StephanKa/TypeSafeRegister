Examples
========

STMicro
-------

The STMicro example generates peripheral headers for the configured STM32 device. Its ``main.cpp`` demonstrates a field read, an explicit single write to a write-only command register, and a register map dump:

.. code-block:: cpp

   details::print("CRC::DR.read():{}\\n", CRC::DR.read(CRC::DR_Fields::DR));
   DCMI::ICR.writeRaw(DCMI::ICR_Fields::ERR_ISC | DCMI::ICR_Fields::FRAME_ISC);
   DCMI::CR.dump();

Nordic
------

The Nordic example follows the same generated-header pattern for the nRF9160 SVD by default. It reads the ``TIMER0_S`` bit mode and dumps the ``SHORTS`` register map.

Both examples run their own configured generator as a dependency before compilation. For ARM builds, their post-build steps copy generated headers and produce installable binary artifacts.

Usage Rules
-----------

Use a generated field descriptor from the same register: the library statically rejects cross-register fields. Pass field values unshifted to ``replace``, ``tryReplace``, and ``write``. Prefer typed ``readEnum`` and ``trySet`` for enumerated fields, and named commands such as ``clear`` for SVD write-one-to-clear or zero-to-clear fields.

Do not use ``|=``, ``&=``, or ``^=`` on a write-only register. These operators require a hardware read and are intentionally unavailable. Use ``writeRaw`` for one direct command write. Treat ``dump`` as a development aid; it is available only when ``ENABLE_OUTPUT`` is enabled.