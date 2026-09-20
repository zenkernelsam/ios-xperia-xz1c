// _jv_array_append @ 0x1003c2be8
__int64 __fastcall jv_array_append(unsigned __int64 a1, _QWORD *a2, __int64 a3, _QWORD *a4)
{
  unsigned int v8; // w2

  if ( (a1 & 0x80) != 0 )
    ++*(_DWORD *)a2;
  v8 = jv_array_length(a1, a2);
  return jv_array_set(a1, (__int64)a2, v8, a3, a4);
}
