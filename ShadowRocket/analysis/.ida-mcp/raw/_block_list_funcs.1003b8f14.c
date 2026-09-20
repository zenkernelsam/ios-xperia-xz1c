// _block_list_funcs @ 0x1003b8f14
__int64 __fastcall block_list_funcs(__int64 *a1, __int64 a2, int a3)
{
  __int64 v5; // x22
  __int64 v6; // x1
  __int64 i; // x21
  _BYTE *v8; // x8
  __int64 v9; // x24
  __int64 v10; // x1
  __int64 v11; // x25
  __int64 v12; // x0
  __int64 v13; // x1
  __int64 v14; // x1

  v5 = jv_object();
  for ( i = v6; a1; a1 = (__int64 *)*a1 )
  {
    if ( (unsigned int)(*((_DWORD *)a1 + 4) - 33) <= 1 )
    {
      v8 = (_BYTE *)a1[11];
      if ( v8 )
      {
        if ( !a3 || *v8 != 95 )
        {
          v9 = jv_string_fmt("%s/%i", (const char *)a1[11], *((_DWORD *)a1 + 26));
          v11 = v10;
          v12 = jv_null();
          v5 = jv_object_set(v5, i, v9, v11, v12, v13);
          i = v14;
        }
      }
    }
  }
  return jv_keys_unsorted(v5, i);
}
