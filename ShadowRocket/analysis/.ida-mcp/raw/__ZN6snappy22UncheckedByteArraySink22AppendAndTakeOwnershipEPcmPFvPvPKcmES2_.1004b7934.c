// __ZN6snappy22UncheckedByteArraySink22AppendAndTakeOwnershipEPcmPFvPvPKcmES2_ @ 0x1004b7934
char *__fastcall snappy::UncheckedByteArraySink::AppendAndTakeOwnership(
        snappy::UncheckedByteArraySink *this,
        char *a2,
        size_t __n,
        void (__fastcall *a4)(void *, const char *, unsigned __int64),
        void *a5)
{
  char *result; // x0

  result = (char *)*((_QWORD *)this + 1);
  if ( result != a2 )
  {
    memcpy(result, a2, __n);
    a4(a5, a2, __n);
    result = (char *)*((_QWORD *)this + 1);
  }
  *((_QWORD *)this + 1) = &result[__n];
  return result;
}
