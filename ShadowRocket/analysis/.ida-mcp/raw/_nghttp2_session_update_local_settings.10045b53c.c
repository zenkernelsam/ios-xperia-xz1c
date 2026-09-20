// _nghttp2_session_update_local_settings @ 0x10045b53c size=0x1d8
__int64 __fastcall nghttp2_session_update_local_settings(_DWORD *a1, __int64 a2, __int64 a3)
{
  __int64 v3; // x19
  unsigned int v6; // w23
  __int64 v7; // x11
  unsigned int v8; // w8
  char v9; // w12
  int v10; // w22
  int *v11; // x13
  int v12; // w14
  __int64 result; // x0
  int v14; // w8
  _DWORD *i; // x16
  int v16; // w17
  _DWORD *v17; // x0
  _DWORD *v18; // [xsp+0h] [xbp-40h] BYREF
  int v19; // [xsp+8h] [xbp-38h]
  int v20; // [xsp+Ch] [xbp-34h]

  if ( !a3 )
    return 0;
  v3 = a3;
  v6 = 0;
  v7 = 0;
  v8 = -1;
  v9 = 1;
  v10 = -1;
LABEL_3:
  v11 = (int *)(a2 + 4 + 8 * v7++);
  do
  {
    v12 = *(v11 - 1);
    if ( v12 == 4 )
    {
      v10 = *v11;
    }
    else if ( v12 == 1 )
    {
      v9 = 0;
      v6 = *v11;
      if ( v8 >= *v11 )
        v8 = *v11;
      if ( v7 == a3 )
      {
LABEL_15:
        if ( v8 >= v6 || (result = nghttp2_hd_inflate_change_table_size(a1 + 476, v8), !(_DWORD)result) )
        {
          result = nghttp2_hd_inflate_change_table_size(a1 + 476, v6);
          if ( !(_DWORD)result )
            goto LABEL_18;
        }
        return result;
      }
      goto LABEL_3;
    }
    ++v7;
    v11 += 2;
  }
  while ( v7 - a3 != 1 );
  if ( (v9 & 1) == 0 )
    goto LABEL_15;
LABEL_18:
  if ( v10 == -1
    || (v14 = a1[676],
        v18 = a1,
        v19 = v10,
        v20 = v14,
        result = nghttp2_map_each(a1, sub_10045F69C, &v18),
        !(_DWORD)result) )
  {
    for ( i = (_DWORD *)(a2 + 4); ; i += 2 )
    {
      v16 = *(i - 1);
      if ( v16 <= 4 )
      {
        if ( v16 > 2 )
        {
          v17 = a1 + 675;
          if ( v16 != 3 )
            v17 = a1 + 676;
        }
        else
        {
          v17 = a1 + 673;
          if ( v16 != 1 )
          {
            v17 = a1 + 674;
            if ( v16 != 2 )
              goto LABEL_36;
          }
        }
        goto LABEL_35;
      }
      if ( v16 <= 7 )
        break;
      v17 = a1 + 679;
      if ( v16 == 8 )
        goto LABEL_35;
      if ( v16 == 9 )
      {
        v17 = a1 + 680;
LABEL_35:
        *v17 = *i;
      }
LABEL_36:
      if ( !--v3 )
        return 0;
    }
    v17 = a1 + 677;
    if ( v16 != 5 )
    {
      v17 = a1 + 678;
      if ( v16 != 6 )
        goto LABEL_36;
    }
    goto LABEL_35;
  }
  return result;
}