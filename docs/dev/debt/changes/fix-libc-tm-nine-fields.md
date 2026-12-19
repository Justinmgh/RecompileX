# libc

## add Functional

- [mktime, timelocal, timegm, localtime_s, localtime_r, gmtime_s, gmtime_r, strptime, strftime and wcsftime](../../../core/libs/prx/libc/src/Time.cpp) (libc) read and write only the nine `int` fields (36 bytes) of a caller's `struct tm`, as Dinkumware's `_Ttotm` fills them. Writing `tm_gmtoff` and `tm_zone` overran guest structures: one title keeps its stack guard right after a 36-byte `struct tm` passed to `mktime`, and another places two of them 36 bytes apart. The structures `localtime` and `gmtime` return keep both fields, and host code gets them from `LibcLocalTimeWithZone_nid_no_patch`. `strptime` parses `%z` without storing the offset. Not measured on a console.
