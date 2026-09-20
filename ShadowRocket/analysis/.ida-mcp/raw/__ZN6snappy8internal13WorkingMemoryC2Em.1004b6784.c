// __ZN6snappy8internal13WorkingMemoryC2Em @ 0x1004b6784
snappy::internal::WorkingMemory *__fastcall snappy::internal::WorkingMemory::WorkingMemory(
        snappy::internal::WorkingMemory *this,
        unsigned __int64 a2)
{
  __int64 v3; // x20
  __int64 v4; // x9
  __int64 v5; // x10
  __int64 v6; // x21
  size_t v7; // x0
  char *v8; // x0

  if ( a2 >= 0x10000 )
    v3 = 0x10000;
  else
    v3 = a2;
  v4 = 512;
  v5 = (unsigned int)(4 << (__clz(v3 - 1) ^ 0x1F));
  if ( a2 >= 0x100 )
    v4 = v5;
  if ( a2 <= 0x4000 )
    v6 = v4;
  else
    v6 = 0x8000;
  v7 = 2 * v3 + (unsigned int)v3 / 6uLL + v6 + 32;
  *((_QWORD *)this + 1) = v7;
  v8 = (char *)operator new(v7);
  *(_QWORD *)this = v8;
  *((_QWORD *)this + 2) = v8;
  *((_QWORD *)this + 3) = &v8[v6];
  *((_QWORD *)this + 4) = &v8[v6 + v3];
  return this;
}
