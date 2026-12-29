#ifndef REFERENCE_STATIC_ASSERT_H
#define REFERENCE_STATIC_ASSERT_H

/* NOT_FROM_ORIGINAL_SOURCE: period-C spelling of the seed's layout checks.
 * VC7.1 has no _Static_assert; a negative array size fails the compile.
 * Each use names a unique typedef (file stem and seed line). */
#define REFERENCE_STATIC_ASSERT(name, condition) \
    typedef char reference_static_assert_##name[(condition) ? 1 : -1]

/* Line-named form for assertion macros without a name argument. Each header
 * passes its own prefix so equal line numbers in different headers differ. */
#define REFERENCE_STATIC_ASSERT_AT_(prefix, line, condition) \
    REFERENCE_STATIC_ASSERT(prefix##_##line, condition)
#define REFERENCE_STATIC_ASSERT_AT(prefix, line, condition) \
    REFERENCE_STATIC_ASSERT_AT_(prefix, line, condition)

/* Two-argument C11 form used by the engine seed; the message is dropped. */
#define REFERENCE_STATIC_ASSERT_MSG(prefix, line, condition, message) \
    REFERENCE_STATIC_ASSERT_AT(prefix, line, condition)

#endif
