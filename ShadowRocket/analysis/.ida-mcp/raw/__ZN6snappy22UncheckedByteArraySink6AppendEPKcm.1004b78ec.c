// __ZN6snappy22UncheckedByteArraySink6AppendEPKcm @ 0x1004b78ec
char *__fastcall snappy::UncheckedByteArraySink::Append(snappy::UncheckedByteArraySink *this, char *a2, size_t __n)
{
  char *result; // x0

  result = (char *)*((_QWORD *)this + 1);
  if ( result != a2 )
  {
    memcpy(result, a2, __n);
    result = (char *)*((_QWORD *)this + 1);
  }
  *((_QWORD *)this + 1) = &result[__n];
  return result;
}
