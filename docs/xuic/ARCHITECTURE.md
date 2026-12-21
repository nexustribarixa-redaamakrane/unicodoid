# XUIC - eXtensible Unicode International Components

XUIC is the Unicodoid counterpart of ICU (International Components for
Unicode): an ICU-shaped service layer for Unicodoid encoding systems. ICU-X is
the UCS-X binding of the same services.

The design follows ICU4C ("the true actual ICU") closely:

- the `UErrorCode` status model,
- opaque service handles with `open` / `use` / `close`,
- singleton instances plus parameterized instances,
- a pluggable service/factory registry,
- a property API (`u_getIntPropertyValue`-style),
- UnicodeSet-style set algebra,
- resource-bundle-style data access.

What XUIC adds is one axis: every service is parameterized by a
`unicodoid_system_t`, so a caller can obtain "ICU for my encoding system",
not only "ICU for Unicode". That is what makes it eXtensible.

## 1. Service families and the ICU originals

| ICU4C header | ICU service | XUIC counterpart |
| --- | --- | --- |
| `utypes.h` | status, version, bool/int types | `xuic_core` |
| `uchar.h` | character properties, case, names | `xuic_uchar` |
| `unorm2.h` | normalization | `xuic_unorm2` |
| `ucol.h` | collation | `xuic_ucol` |
| `ubrk.h` | break iteration | `xuic_ubrk` |
| `ucnv.h` | converter/transcoder | `xuic_ucnv` |
| `uset.h` | UnicodeSet algebra | `xuic_uset` |
| `ures.h` / `udata.h` | resource bundles | `xuic_ures` |
| `udat.h`, `unum.h`, `umsg.h`, `udatpg.h` | formatting | `xuic_udat`, `xuic_unum`, `xuic_umsg` |
| `uspoof.h` | spoof/security | `xuic_uspoof` |
| `uidna.h` | IDNA | `xuic_uidna` |
| `uregex.h` | regular expressions | `xuic_uregex` |
| `utrans.h` | transliteration | `xuic_utrans` |
| `ucal.h` | calendar/time zones | `xuic_ucal` |

Each family starts as a header in `clike/include/xuic/` and a C
implementation in `clike/src/xuic/`, with the same naming discipline as ICU
(`xuic_<service>_<verb>`).

## 2. The service model

```c
/* Status: ICU's UErrorCode shape. */
typedef enum xuic_status {
    XUIC_OK = 0,
    XUIC_WARN_...,          /* warnings are positive, as in ICU */
    XUIC_ERR_INVALID_ARG = -1,
    ...
} xuic_status_t;

/* A service instance is opaque to callers. */
typedef struct xuic_service xuic_service_t;
```

Every service:

- is opened with a system (and usually options/locale),
- is used through functions that take the handle and an `xuic_status_t*`,
- is closed exactly once,
- never calls the OS directly; all character data comes from the Unicodoid
  generated UCD and all allocation from `unicodoid_alloc.h`.

## 3. Extensibility

ICU lets applications register converters and data. XUIC generalizes that to
services:

```c
typedef enum xuic_service_kind {
    XUIC_SERVICE_PROPERTY, XUIC_SERVICE_NORMALIZER, XUIC_SERVICE_COLLATOR,
    XUIC_SERVICE_BREAK_ITERATOR, XUIC_SERVICE_CONVERTER, XUIC_SERVICE_SET
} xuic_service_kind_t;

typedef void* (*xuic_service_factory_t)(
    const unicodoid_system_t* system, const void* options, xuic_status_t* status);

xuic_status_t xuic_register_service(
    xuic_service_kind_t kind, const char* id, xuic_service_factory_t factory);
void* xuic_open_service(
    xuic_service_kind_t kind, const char* id,
    const unicodoid_system_t* system, const void* options, xuic_status_t* status);
```

The default factories are the SDK-backed ones; an application can register
its own for a custom system or a custom algorithm.

## 4. ICU-X in UCS-X

ICU-X binds XUIC to UCS-X systems (`UTF-G-8`, `UTF-E-16`, ...) and extends the
services where UCS-X has its own semantics:

- Properties: the UCS-X defaults of `ucsx_reports` / `ucsx_uax44` for values
  above U+10FFFF.
- Normalization: extended code points are inert starters.
- Collation: extended implicit weights from `ucsx_uts10`.
- Sets: arbitrary-precision ranges (`ucsx_uts61`).
- Converter: the nine UCS-X forms plus the UCS-M SDK systems.
- Text-level services that need values above 64 bits stay in the UCS-X
  arbitrary-precision layer; XUIC handles the 64-bit adapter range.

ICU-X lives in the ucs-x repository and depends on both Unicodoid and XUIC.

## 5. Phases

1. `xuic_core` + `xuic_uchar` + `xuic_unorm2` (properties, normalization).
2. `xuic_uset` + `xuic_ucnv` (sets, conversion).
3. `xuic_ucol` + `xuic_ubrk` (collation, break iteration).
4. `xuic_ures` + formatting (`xuic_unum`, `xuic_udat`, `xuic_umsg`).
5. Security/IDNA/regex/transliteration/calendar.
6. ICU-X binding and extended semantics in UCS-X.

Each phase ships with tests and documentation before the next begins.

## 6. Port coverage

The C implementation is the reference surface. The other language ports
cover every service family:

| Language | Location | Services ported | Verification |
| --- | --- | --- | --- |
| C | `clike/include/xuic`, `clike/src/xuic` | core (status, registry), uchar, unorm2, uset, ucnv, ucol, ubrk, ures, unum, udat, umsg, ucal, uregex, uidna, uspoof, utrans | `test_xuic` (161 checks) |
| C++ | `clike/cpp/include/xuic/xuic.hpp` | registry, uchar, unorm2, uset, ucnv, ucol, ubrk, ures, unum, udat, umsg, ucal, uregex, uidna, uspoof, utrans (RAII, move-only) | `test_xuic_cpp` |
| C# | `clike/csharp/Unicodoid/Xuic` | types, registry, uchar, unorm2, uset, ucnv, ucol, ubrk, ures, unum, udat, umsg, ucal, uregex, uidna, uspoof, utrans | `Unicodoid.Tests` |
| Rust | `rust/src/xuic.rs`, `rust/src/xuic/` | types, registry, uchar, unorm2, uset, ucnv, ucol, ubrk, ures, unum, udat, umsg, ucal, uregex, uidna, uspoof, utrans | `cargo check` (std and no_std), `cargo test` |

Ports follow each language's existing conventions (exceptions in C++, spans
and enums in C#, `Result` and `no_std` in Rust) and stay OS-agnostic.  Each
port wraps the language's own Unicodoid SDK algorithms rather than
reimplementing Unicode: the C++ port wraps the C XUIC API, while the C# and
Rust ports wrap their managed `Uax`/`Uts`/`Utr` modules.  The registry is
ported in every language: C++ wraps the process-wide C registry with an RAII
`Service` handle, while C# (`XuicRegistry`) and Rust (`Registry`) provide
native registries with the same semantics (replace on re-registration,
family defaults, reset and count).
