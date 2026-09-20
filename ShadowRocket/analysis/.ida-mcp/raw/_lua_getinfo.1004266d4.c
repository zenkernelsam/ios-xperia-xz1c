// _lua_getinfo @ 0x1004266d4
__int64 __fastcall lua_getinfo(__int64 a1, char *a2, __int64 a3)
{
  char *v4; // x20
  __int64 *v6; // x8
  __int64 v7; // x9
  __int64 v8; // x10
  __int64 v9; // x25
  __int64 v10; // x9
  __int64 v11; // x23
  __int64 v12; // x21
  unsigned int v13; // w8
  __int64 v14; // x8
  const char *v15; // x8
  char *v16; // x1
  __int64 v17; // x9
  __int64 v18; // x8
  int v19; // w8
  char v20; // w8
  __int64 v21; // x8
  __int64 v22; // x9
  __int64 v23; // d0
  __int64 v24; // x9
  int v25; // w8
  unsigned int v26; // w9
  __int64 v27; // x10
  bool v28; // zf
  __int64 v29; // x8
  const char *v30; // x9
  const char *v31; // x10
  __int64 v32; // x9
  __int64 v33; // x10
  __int64 v34; // x0
  __int64 v35; // x9
  __int64 *v36; // x8
  __int64 v37; // x9
  __int64 v38; // x10
  __int64 v39; // x8
  __int64 v40; // x22
  __int64 v41; // x0
  __int64 v42; // x8
  __int64 v43; // x20
  __int64 v44; // x24
  _OWORD *v46; // [xsp+0h] [xbp-70h]
  char *__s; // [xsp+8h] [xbp-68h]
  _DWORD v48[4]; // [xsp+10h] [xbp-60h] BYREF

  v4 = a2;
  if ( *(_BYTE *)(a1 + 10) == 1 )
  {
    v6 = *(__int64 **)(a1 + 32);
    v7 = *v6;
    v8 = *(_QWORD *)(a1 + 56);
    *v6 = v8 + v6[7];
    v6[7] = v7 - v8;
  }
  if ( *a2 == 62 )
  {
    v9 = 0;
    v10 = *(_QWORD *)(a1 + 16) - 16LL;
    v4 = a2 + 1;
    *(_QWORD *)(a1 + 16) = v10;
  }
  else
  {
    v9 = *(_QWORD *)(a3 + 120);
    v10 = *(_QWORD *)v9;
  }
  v46 = (_OWORD *)v10;
  if ( (*(_DWORD *)(v10 + 8) & 0x1F) == 6 )
    v11 = *(_QWORD *)v10;
  else
    v11 = 0;
  __s = v4;
  v12 = 1;
  while ( 1 )
  {
    v13 = (unsigned __int8)*v4;
    if ( v13 <= 0x6B )
      break;
    if ( (unsigned __int8)*v4 > 0x73u )
    {
      if ( v13 == 116 )
      {
        if ( v9 )
          v20 = *(_BYTE *)(v9 + 66) & 0x20;
        else
          v20 = 0;
        *(_BYTE *)(a3 + 55) = v20;
      }
      else
      {
        if ( v13 != 117 )
          goto LABEL_29;
        if ( v11 )
        {
          *(_BYTE *)(a3 + 52) = *(_BYTE *)(v11 + 10);
          if ( *(_BYTE *)(v11 + 8) != 38 )
          {
            *(_BYTE *)(a3 + 54) = *(_BYTE *)(*(_QWORD *)(v11 + 24) + 11LL);
            *(_BYTE *)(a3 + 53) = *(_BYTE *)(*(_QWORD *)(v11 + 24) + 10LL);
            goto LABEL_51;
          }
        }
        else
        {
          *(_BYTE *)(a3 + 52) = 0;
        }
        *(_WORD *)(a3 + 53) = 256;
      }
    }
    else if ( v13 == 108 )
    {
      if ( v9
        && (*(_BYTE *)(v9 + 66) & 2) != 0
        && (v17 = *(_QWORD *)(**(_QWORD **)v9 + 24LL), (v18 = *(_QWORD *)(v17 + 72)) != 0) )
      {
        v19 = *(_DWORD *)(v18 + 4 * ((((*(_QWORD *)(v9 + 40) - *(_QWORD *)(v17 + 56)) << 30) - 0x100000000LL) >> 32));
      }
      else
      {
        v19 = -1;
      }
      *(_DWORD *)(a3 + 40) = v19;
    }
    else
    {
      if ( v13 != 110 )
        goto LABEL_29;
      if ( !v9 || (*(_BYTE *)(v9 + 66) & 0x20) != 0 || (v14 = *(_QWORD *)(v9 + 16), (*(_BYTE *)(v14 + 66) & 2) == 0) )
      {
LABEL_17:
        *(_QWORD *)(a3 + 8) = 0;
        *(_QWORD *)(a3 + 16) = "";
        goto LABEL_51;
      }
      if ( (*(_BYTE *)(v14 + 66) & 4) != 0 )
      {
        v30 = "?";
        v31 = "hook";
LABEL_84:
        *(_QWORD *)(a3 + 8) = v30;
        *(_QWORD *)(a3 + 16) = v31;
        goto LABEL_51;
      }
      v24 = *(_QWORD *)(*(_QWORD *)(**(_QWORD **)v14 + 24LL) + 56LL);
      v25 = *(_DWORD *)(v24 + 4LL * (int)(((unsigned __int64)(*(_QWORD *)(v14 + 40) - v24) >> 2) - 1)) & 0x3F;
      if ( (unsigned int)v25 <= 0x18 )
      {
        v26 = v25 - 13;
        v27 = (unsigned int)(v25 - 7);
        v28 = v25 == 8 || v25 == 10;
        v29 = v28;
        if ( v26 < 0xC )
          v29 = v27;
LABEL_83:
        v30 = (const char *)(*(_QWORD *)(*(_QWORD *)(a1 + 24) + 8 * v29 + 248) + 24LL);
        v31 = "metamethod";
        goto LABEL_84;
      }
      if ( v25 <= 31 )
      {
        v32 = 5;
        if ( v25 != 31 )
          v32 = 0;
        if ( v25 == 29 )
          v32 = 22;
        if ( v25 == 28 )
          v32 = 4;
        v33 = 19;
        if ( v25 != 26 )
          v33 = 0;
        if ( v25 == 25 )
          v33 = 18;
        if ( v25 <= 27 )
          v29 = v33;
        else
          v29 = v32;
        goto LABEL_83;
      }
      if ( v25 <= 35 )
      {
        v35 = 21;
        if ( v25 != 33 )
          v35 = 0;
        v28 = v25 == 32;
        v29 = 20;
        if ( !v28 )
          v29 = v35;
        goto LABEL_83;
      }
      if ( (unsigned int)(v25 - 36) >= 2 )
      {
        v31 = "for iterator";
        v30 = "for iterator";
        if ( v25 == 41 )
          goto LABEL_84;
        v29 = 0;
        goto LABEL_83;
      }
      v34 = sub_100427128();
      *(_QWORD *)(a3 + 16) = v34;
      if ( !v34 )
        goto LABEL_17;
    }
LABEL_51:
    ++v4;
  }
  if ( (unsigned __int8)*v4 > 0x52u )
  {
    if ( v13 != 83 )
    {
      if ( v13 == 102 )
        goto LABEL_51;
LABEL_29:
      v12 = 0;
      goto LABEL_51;
    }
    if ( v11 && *(_BYTE *)(v11 + 8) != 38 )
    {
      v21 = *(_QWORD *)(v11 + 24);
      v22 = *(_QWORD *)(v21 + 104);
      if ( v22 )
        v16 = (char *)(v22 + 24);
      else
        v16 = "=?";
      *(_QWORD *)(a3 + 32) = v16;
      v23 = *(_QWORD *)(v21 + 40);
      *(_QWORD *)(a3 + 44) = v23;
      v15 = "Lua";
      if ( !(_DWORD)v23 )
        v15 = "main";
    }
    else
    {
      *(_QWORD *)(a3 + 32) = "=[C]";
      *(_QWORD *)(a3 + 44) = -1;
      v15 = "C";
      v16 = "=[C]";
    }
    *(_QWORD *)(a3 + 24) = v15;
    luaO_chunkid(a3 + 56, v16);
    goto LABEL_51;
  }
  if ( v13 == 76 )
    goto LABEL_51;
  if ( *v4 )
    goto LABEL_29;
  if ( strchr(__s, 102) )
  {
    *(_OWORD *)*(_QWORD *)(a1 + 16) = *v46;
    *(_QWORD *)(a1 + 16) += 16LL;
  }
  if ( *(_BYTE *)(a1 + 10) == 1 )
  {
    v36 = *(__int64 **)(a1 + 32);
    v37 = *v36;
    v38 = *(_QWORD *)(a1 + 56);
    *v36 = v38 + v36[7];
    v36[7] = v37 - v38;
  }
  if ( strchr(__s, 76) )
  {
    if ( v11 && *(_BYTE *)(v11 + 8) != 38 )
    {
      v40 = *(_QWORD *)(*(_QWORD *)(v11 + 24) + 72LL);
      v41 = luaH_new(a1);
      v42 = *(_QWORD *)(a1 + 16);
      *(_QWORD *)v42 = v41;
      *(_DWORD *)(v42 + 8) = 69;
      *(_QWORD *)(a1 + 16) += 16LL;
      v48[0] = 1;
      v48[2] = 1;
      if ( *(int *)(*(_QWORD *)(v11 + 24) + 28LL) >= 1 )
      {
        v43 = v41;
        v44 = 0;
        do
          luaH_setint(a1, v43, *(int *)(v40 + 4 * v44++), v48);
        while ( v44 < *(int *)(*(_QWORD *)(v11 + 24) + 28LL) );
      }
    }
    else
    {
      v39 = *(_QWORD *)(a1 + 16);
      *(_DWORD *)(v39 + 8) = 0;
      *(_QWORD *)(a1 + 16) = v39 + 16;
    }
  }
  return v12;
}
