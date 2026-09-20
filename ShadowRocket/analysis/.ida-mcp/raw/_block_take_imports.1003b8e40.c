// _block_take_imports @ 0x1003b8e40
__int64 __fastcall block_take_imports(__int64 **a1)
{
  __int64 v2; // x20
  __int64 v3; // x1
  __int64 v4; // x19
  __int64 *v5; // x22
  int v6; // w8
  __int64 *v7; // x9
  __int64 v8; // x0
  __int64 v9; // x1
  __int64 v10; // x1

  v2 = jv_array();
  v4 = v3;
  v5 = *a1;
  if ( *a1 )
  {
    if ( *((_DWORD *)v5 + 4) == 35 && *v5 && (unsigned int)(*(_DWORD *)(*v5 + 16) - 37) < 2 )
      sub_100522888();
    do
    {
      v6 = *((_DWORD *)v5 + 4);
      if ( (unsigned int)(v6 - 37) > 1 )
        break;
      v7 = (__int64 *)*v5;
      if ( *v5 )
      {
        v7[1] = 0;
        *a1 = v7;
        *v5 = 0;
      }
      else
      {
        *a1 = 0;
        a1[1] = 0;
        v6 = *((_DWORD *)v5 + 4);
      }
      if ( v6 == 37 )
      {
        v8 = jv_copy(v5[5], v5[6]);
        v2 = jv_array_append(v2, v4, v8, v9);
        v4 = v10;
      }
      sub_1003B8DC4(v5);
      v5 = *a1;
    }
    while ( *a1 );
  }
  return v2;
}
