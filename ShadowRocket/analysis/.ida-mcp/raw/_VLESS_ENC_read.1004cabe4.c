// _VLESS_ENC_read @ 0x1004cabe4
size_t __fastcall VLESS_ENC_read(__int64 a1, void *a2, int a3)
{
  size_t v3; // x19
  __int64 contents; // x0
  size_t v8; // x8
  size_t v9; // x9
  unsigned __int64 v11; // [xsp+0h] [xbp-30h]
  const void *v12; // [xsp+8h] [xbp-28h]

  v3 = 0;
  if ( a1 && a2 && a3 >= 1 )
  {
    contents = VLESS_ENC_get_read_contents();
    if ( (int)contents < 1 )
    {
      return contents;
    }
    else
    {
      if ( v11 >= (unsigned int)a3 )
        v3 = (unsigned int)a3;
      else
        v3 = v11;
      memcpy(a2, v12, v3);
      if ( v3 )
      {
        v8 = *(_QWORD *)(a1 + 944);
        if ( v8 >= v3 )
          v9 = v3;
        else
          v9 = *(_QWORD *)(a1 + 944);
        *(_QWORD *)(a1 + 936) += v9;
        *(_QWORD *)(a1 + 944) = v8 - v9;
        if ( v8 <= v3 )
          *(_QWORD *)(a1 + 936) = 0;
      }
    }
  }
  return v3;
}
