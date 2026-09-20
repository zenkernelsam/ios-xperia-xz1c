// _tailscale_build_local_endpoints @ 0x1003a6f90
__int64 __fastcall tailscale_build_local_endpoints(__int64 a1, unsigned int a2, void *a3, int a4)
{
  __int64 result; // x0
  __int64 v8; // x21
  unsigned __int64 v9; // x24
  unsigned __int64 v10; // x26
  __int64 v11; // x22
  unsigned int v12; // w8
  unsigned int v13; // w9
  bool v14; // zf
  bool v15; // zf
  char *v18; // x1
  _BYTE *v19; // x0
  int v20; // w8
  unsigned __int64 v23; // x9
  _QWORD *v24; // x8
  bool v25; // zf
  int v26; // w8
  int *v27; // x8
  int v28; // w14
  __int64 v29; // x9
  char *v31; // x8
  __int64 v32; // x20
  __int64 v33; // [xsp+8h] [xbp-7C8h]
  int v34; // [xsp+24h] [xbp-7ACh] BYREF
  __int64 v35; // [xsp+28h] [xbp-7A8h] BYREF
  __int128 v36; // [xsp+30h] [xbp-7A0h] BYREF
  _OWORD v37[15]; // [xsp+40h] [xbp-790h] BYREF
  int v38; // [xsp+130h] [xbp-6A0h]
  _BYTE __src[1560]; // [xsp+138h] [xbp-698h] BYREF
  __int128 v40; // [xsp+750h] [xbp-80h]

  result = 0;
  v35 = 0;
  v34 = 0;
  if ( (a2 & 0x80000000) != 0 || !a3 || a4 < 1 )
    return result;
  if ( !a1 && a2 )
    return 0;
  v8 = (unsigned int)a4 >= 0xD ? 13LL : (unsigned int)a4;
  bzero(a3, (unsigned int)(120 * v8));
  bzero(__src, 0x618u);
  v38 = 0;
  v36 = 0u;
  memset(v37, 0, sizeof(v37));
  if ( !a2 )
    return 0;
  v9 = 0;
  v10 = a2;
  do
  {
    v11 = a1 + 144 * v9;
    if ( *(_BYTE *)(v11 + 112) != 1 )
      goto LABEL_43;
    if ( *(_DWORD *)v11 == 2 )
    {
      if ( *(_OWORD *)(v11 + 8) == 0 )
        goto LABEL_43;
      if ( !(*(_QWORD *)(v11 + 8) | *(_QWORD *)(v11 + 16) ^ 0x100000000000000LL) )
        goto LABEL_43;
      v20 = *(unsigned __int8 *)(v11 + 8);
      if ( v20 == 255 || v20 == 254 && (*(_BYTE *)(v11 + 9) & 0xC0) == 0x80 )
        goto LABEL_43;
      if ( *(_DWORD *)(v11 + 8) == 1544649469 && *(unsigned __int16 *)(v11 + 12) == 57505 )
        goto LABEL_43;
      if ( (v20 & 0xFE) == 0xFC )
        goto LABEL_41;
      if ( *(_BYTE *)(v11 + 120) == 1 )
        v40 = *(_OWORD *)(v11 + 121);
      else
        v40 = *(unsigned __int64 *)(v11 + 8);
      v33 = (unsigned int)v34;
      if ( v34 <= 0 )
        goto LABEL_69;
      if ( (_QWORD)v36 != (_QWORD)v40 || *((_QWORD *)&v36 + 1) != *((_QWORD *)&v40 + 1) )
      {
        v23 = 0;
        v24 = (_QWORD *)((char *)v37 + 4);
        do
        {
          if ( (unsigned int)v34 - 1LL == v23 )
          {
            if ( v34 >= 13 )
              goto LABEL_43;
            goto LABEL_69;
          }
          v25 = *v24 == (_QWORD)v40 && v24[1] == *((_QWORD *)&v40 + 1);
          v24 = (_QWORD *)((char *)v24 + 20);
          ++v23;
        }
        while ( !v25 );
        if ( v23 < (unsigned int)v34 )
        {
          v26 = *((_DWORD *)v24 - 1);
          goto LABEL_64;
        }
        if ( v34 > 12 )
          goto LABEL_43;
LABEL_69:
        if ( (unsigned int)sub_1003A735C(a3, (char *)&v35 + 4, v8, a1 + 144 * v9) )
        {
          if ( *(_BYTE *)(v11 + 120) == 1 )
            v40 = *(_OWORD *)(v11 + 121);
          else
            v40 = *(unsigned __int64 *)(v11 + 8);
          v28 = v33;
          v27 = (int *)v37;
          v29 = v33;
          if ( (int)v33 >= 1 )
          {
            do
            {
              if ( *((_QWORD *)v27 - 2) == (_QWORD)v40 && *((_QWORD *)v27 - 1) == *((_QWORD *)&v40 + 1) )
              {
                v28 = *v27;
                goto LABEL_82;
              }
              v27 += 5;
              --v29;
            }
            while ( v29 );
            if ( (int)v33 > 12 )
              goto LABEL_43;
          }
          v31 = (char *)&v37[-1] + 20 * (int)v33;
          *(_OWORD *)v31 = v40;
          *((_DWORD *)v31 + 4) = 1;
          v27 = &v34;
LABEL_82:
          *v27 = v28 + 1;
        }
        goto LABEL_43;
      }
      v26 = v37[0];
LABEL_64:
      if ( v26 < 2 )
        goto LABEL_69;
    }
    else if ( *(_DWORD *)v11 == 1 )
    {
      v12 = *(_DWORD *)(v11 + 8);
      v13 = bswap32(v12);
      v14 = v13 >> 17 == 25353 || (v13 & 0xF0000000) == -536870912;
      v15 = v14 || v12 == 0;
      if ( !v15 && (v13 & 0xFF000000) != 2130706432 && (v13 >> 22 != 401 || (v13 & 0xFFFFFE00) == 1685281792) )
      {
        if ( (unsigned __int16)v12 == 65193 )
        {
LABEL_41:
          v19 = __src;
          v18 = (char *)&v35;
        }
        else
        {
          v18 = (char *)&v35 + 4;
          v19 = a3;
        }
        sub_1003A735C(v19, v18, v8, a1 + 144 * v9);
      }
    }
LABEL_43:
    ++v9;
    result = HIDWORD(v35);
  }
  while ( v9 < v10 && SHIDWORD(v35) < (int)v8 );
  if ( !HIDWORD(v35) )
  {
    v32 = (unsigned int)v35;
    if ( (int)v35 > 0 )
    {
      memcpy(a3, __src, 120LL * (unsigned int)v35);
      return v32;
    }
  }
  return result;
}
