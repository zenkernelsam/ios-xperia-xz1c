// _onigenc_wb_is_break_position @ 0x1003f03d8
__int64 __fastcall onigenc_wb_is_break_position(
        __int64 a1,
        unsigned __int64 a2,
        unsigned __int64 a3,
        unsigned __int64 a4,
        __int64 a5)
{
  __int64 result; // x0
  unsigned __int64 prev_char_head; // x22
  __int64 v11; // x23
  __int64 v12; // x26
  unsigned int v13; // w24
  unsigned int v14; // w0
  unsigned int v15; // w23
  __int64 i; // x0
  __int64 v17; // x0
  __int64 v19; // x0
  __int64 v20; // x0
  unsigned int v21; // w0
  unsigned int v22; // w26
  int v25; // w8
  __int64 v27; // x0
  __int64 v28; // x0
  int v29; // w0
  unsigned int v30; // w8
  unsigned __int64 v31; // t2
  int v33; // w26
  __int64 v34; // x0
  __int64 v35; // x0
  int v36; // w0
  int v37; // w26
  char v39; // w8
  int v40; // w0
  bool v41; // w9
  char v42; // w8
  unsigned __int64 v43; // x22
  char v44; // w23
  __int64 v45; // x0
  int v46; // [xsp+8h] [xbp-58h] BYREF
  _BYTE v47[4]; // [xsp+Ch] [xbp-54h] BYREF

  result = 1;
  if ( a2 == a4 || a2 == a5 )
    return result;
  prev_char_head = a3;
  if ( !a3 )
  {
    prev_char_head = onigenc_get_prev_char_head(a1, a4, a2);
    if ( !prev_char_head )
      return 1;
  }
  v11 = (*(__int64 (__fastcall **)(unsigned __int64, __int64))(a1 + 32))(prev_char_head, a5);
  v12 = (*(__int64 (__fastcall **)(unsigned __int64, __int64))(a1 + 32))(a2, a5);
  v13 = sub_1003F099C(v11);
  v14 = sub_1003F099C(v12);
  if ( !(v13 | v14) )
    return 1;
  v15 = v14;
  if ( v13 == 2 && v14 == 9 )
    return 0;
  if ( v13 <= 0xD )
  {
    result = 1;
    if ( ((1 << v13) & 0x2204) != 0 )
      return result;
  }
  if ( v15 <= 0xD )
  {
    result = 1;
    if ( ((1 << v15) & 0x2204) != 0 )
      return result;
  }
  if ( v13 == 18 )
  {
    if ( onig_is_in_code_range(dword_100631794, v12) )
      return 0;
  }
  else if ( v13 == 17 && v15 == 17 )
  {
    return 0;
  }
  if ( v15 <= 0x12 && ((1 << v15) & 0x40050) != 0 )
    return 0;
  if ( v13 <= 0x12 && ((1 << v13) & 0x40050) != 0 )
  {
    for ( i = onigenc_get_prev_char_head(a1, a4, prev_char_head); i; i = onigenc_get_prev_char_head(
                                                                           a1,
                                                                           a4,
                                                                           prev_char_head) )
    {
      prev_char_head = i;
      v17 = (*(__int64 (**)(void))(a1 + 32))();
      v13 = sub_1003F099C(v17);
      if ( v13 > 0x12 || ((1 << v13) & 0x40050) == 0 )
        break;
    }
  }
  if ( v13 > 0x10 )
  {
LABEL_54:
    if ( v13 == 7 )
    {
      if ( v15 == 16 )
        return 0;
      if ( v15 == 3 )
        return !(unsigned int)sub_1003F0A74(a1, a2, a5, v47, &v46) || v46 != 7;
    }
    else if ( v13 == 3 && v15 == 7 )
    {
      v34 = onigenc_get_prev_char_head(a1, a4, prev_char_head);
      if ( !v34 )
      {
        v39 = 0;
        goto LABEL_101;
      }
      do
      {
        prev_char_head = v34;
        v35 = (*(__int64 (__fastcall **)(__int64, __int64))(a1 + 32))(v34, a5);
        v36 = sub_1003F099C(v35);
        v37 = v36;
        if ( v36 > 6 )
        {
          if ( v36 != 18 )
            break;
        }
        else if ( v36 != 4 && v36 != 6 )
        {
          goto LABEL_64;
        }
        v34 = onigenc_get_prev_char_head(a1, a4, prev_char_head);
      }
      while ( v34 );
      if ( v37 == 7 )
        return 0;
    }
    goto LABEL_64;
  }
  if ( ((1 << v13) & 0x11400) == 0 )
  {
    if ( ((1 << v13) & 0x82) != 0 && v15 <= 0x10 )
    {
      v25 = 1 << v15;
      if ( ((1 << v15) & 0x11400) != 0 )
      {
        if ( (unsigned int)sub_1003F0A74(a1, a2, a5, v47, &v46) )
        {
          result = 0;
          if ( v46 == 1 || v46 == 7 )
            return result;
        }
      }
      else
      {
LABEL_53:
        if ( (v25 & 0x82) != 0 )
          return 0;
      }
    }
    goto LABEL_54;
  }
  if ( v15 != 7 && v15 != 1 )
  {
LABEL_64:
    if ( v15 == 14 && v13 <= 0x10 )
    {
      if ( ((1 << v13) & 0x4082) != 0 )
        return 0;
      if ( ((1 << v13) & 0x11800) != 0 )
      {
        v27 = onigenc_get_prev_char_head(a1, a4, prev_char_head);
        if ( v27 )
        {
          while ( 1 )
          {
            prev_char_head = v27;
            v28 = (*(__int64 (__fastcall **)(__int64, __int64))(a1 + 32))(v27, a5);
            v29 = sub_1003F099C(v28);
            HIDWORD(v31) = v29 - 4;
            LODWORD(v31) = v29 - 4;
            v30 = v31 >> 1;
            if ( v30 >= 2 && v30 != 7 )
              break;
            v33 = v29;
            v27 = onigenc_get_prev_char_head(a1, a4, prev_char_head);
            if ( !v27 )
            {
              if ( v33 == 14 )
                return 0;
              goto LABEL_90;
            }
          }
          if ( v30 == 5 )
            return 0;
        }
      }
    }
    goto LABEL_90;
  }
  v19 = onigenc_get_prev_char_head(a1, a4, prev_char_head);
  if ( v19 )
  {
    while ( 1 )
    {
      prev_char_head = v19;
      v20 = (*(__int64 (**)(void))(a1 + 32))();
      v21 = sub_1003F099C(v20);
      if ( v21 > 0x12 )
        goto LABEL_54;
      v22 = v21;
      if ( ((1 << v21) & 0x40050) == 0 )
      {
        v25 = 1 << v21;
        goto LABEL_53;
      }
      v19 = onigenc_get_prev_char_head(a1, a4, prev_char_head);
      if ( !v19 )
      {
        if ( v22 == 1 || v22 == 7 )
          return 0;
        goto LABEL_54;
      }
    }
  }
LABEL_90:
  if ( v13 != 14 )
  {
    v41 = v13 == 8;
    v39 = 0;
    if ( v13 == 8 && v15 == 8 )
      return 0;
    goto LABEL_102;
  }
  v39 = 1;
  if ( v15 <= 0x10 )
  {
    if ( ((1 << v15) & 0x11800) == 0 )
    {
      v41 = 0;
      if ( ((1 << v15) & 0x82) != 0 )
        return 0;
      goto LABEL_102;
    }
    v40 = sub_1003F0A74(a1, a2, a5, v47, &v46);
    v39 = 1;
    if ( v40 )
    {
      v41 = 0;
      if ( v46 == 14 )
        return 0;
      goto LABEL_102;
    }
  }
LABEL_101:
  v41 = 0;
LABEL_102:
  if ( v13 == 1 )
    v41 = 1;
  v42 = (v13 != 7) & ~(v41 | v39);
  if ( v13 == 5 )
    v42 = 0;
  if ( (v42 & 1) == 0 && v15 == 5 )
    return 0;
  if ( v13 == 5 )
    return v15 > 0xE || ((1 << v15) & 0x4182) == 0;
  if ( v13 != 15 || v15 != 15 )
    return 1;
  result = onigenc_get_prev_char_head(a1, a4, prev_char_head);
  if ( result )
  {
    v43 = result;
    v44 = 0;
    do
    {
      v45 = (*(__int64 (__fastcall **)(unsigned __int64, __int64))(a1 + 32))(v43, a5);
      if ( (unsigned int)sub_1003F099C(v45) != 15 )
        break;
      ++v44;
      v43 = onigenc_get_prev_char_head(a1, a4, v43);
    }
    while ( v43 );
    return (v44 & 1) != 0;
  }
  return result;
}
