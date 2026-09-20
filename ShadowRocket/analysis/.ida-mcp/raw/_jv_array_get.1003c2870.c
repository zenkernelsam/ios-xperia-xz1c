// _jv_array_get @ 0x1003c2870
__int64 __fastcall jv_array_get(unsigned __int8 a1, _QWORD *a2)
{
  __int64 v4; // x0
  __int64 v5; // x21

  if ( (a1 & 0xF) != 6 )
    sub_1005237F4();
  v4 = sub_1003C28E4();
  if ( v4 )
  {
    v5 = *(_QWORD *)v4;
    if ( (*(_QWORD *)v4 & 0x80) != 0 )
      ++**(_DWORD **)(v4 + 8);
  }
  else
  {
    v5 = 0;
  }
  jv_free(a1, a2);
  return v5;
}
