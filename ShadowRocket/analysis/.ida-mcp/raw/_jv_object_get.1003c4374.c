// _jv_object_get @ 0x1003c4374
__int64 __fastcall jv_object_get(__int64 a1, _QWORD *a2, unsigned __int8 a3, _QWORD *a4)
{
  unsigned __int8 v7; // w22
  __int64 v8; // x0
  __int64 v9; // x23

  if ( (a1 & 0xF) != 7 )
    sub_100523BF4();
  if ( (a3 & 0xF) != 5 )
    sub_100523C1C();
  v7 = a1;
  v8 = sub_1003C4418(a1, a2);
  if ( v8 )
  {
    v9 = *(_QWORD *)v8;
    if ( (*(_QWORD *)v8 & 0x80) != 0 )
      ++**(_DWORD **)(v8 + 8);
  }
  else
  {
    v9 = 0;
  }
  jv_free(v7, a2);
  jv_free(a3, a4);
  return v9;
}
