// _luaO_pushvfstring @ 0x10042fac0
__int64 __fastcall luaO_pushvfstring(__int64 a1, char *__s, __int64 *a3)
{
  char *v3; // x24
  char *v5; // x0
  char *v6; // x20
  int v7; // w25
  __int64 v8; // x27
  __int64 v9; // x0
  unsigned int v10; // w8
  __int64 v11; // x8
  __int64 *v12; // x9
  __int64 v13; // x9
  __int64 v14; // x8
  __int64 *v15; // x9
  __int64 *v16; // x8
  char **v17; // x8
  char *v18; // x8
  char *v19; // x24
  size_t v20; // x0
  __int64 v21; // x27
  __int64 v22; // x0
  __int64 v23; // x24
  int v24; // w0
  char *v25; // x1
  __int64 *v26; // x9
  unsigned __int64 *v27; // x8
  size_t v28; // x2
  const void **v29; // x8
  __int64 v30; // x0
  __int64 v31; // x20
  size_t v32; // x0
  __int64 v33; // x0
  char __s1[8]; // [xsp+10h] [xbp-80h] BYREF
  __int64 v37; // [xsp+18h] [xbp-78h] BYREF

  v3 = __s;
  v5 = strchr(__s, 37);
  if ( v5 )
  {
    v6 = v5;
    v7 = 0;
    while ( 1 )
    {
      v8 = *(_QWORD *)(a1 + 16);
      if ( *(_QWORD *)(a1 + 48) - v8 <= 32 )
      {
        luaD_growstack(a1, 2);
        v8 = *(_QWORD *)(a1 + 16);
      }
      *(_QWORD *)(a1 + 16) = v8 + 16;
      v9 = luaS_newlstr(a1, v3, v6 - v3);
      *(_QWORD *)v8 = v9;
      *(_DWORD *)(v8 + 8) = *(unsigned __int8 *)(v9 + 8) | 0x40;
      v10 = (unsigned __int8)v6[1];
      if ( v10 > 0x63 )
        break;
      if ( (unsigned __int8)v6[1] <= 0x54u )
      {
        if ( v10 == 37 )
        {
          v23 = *(_QWORD *)(a1 + 16);
          *(_QWORD *)(a1 + 16) = v23 + 16;
          v24 = a1;
          v25 = "%";
          goto LABEL_32;
        }
        if ( v10 != 73 )
          goto LABEL_42;
        v11 = *(_QWORD *)(a1 + 16);
        *(_QWORD *)(a1 + 16) = v11 + 16;
        v12 = a3++;
        v13 = *v12;
LABEL_26:
        *(_QWORD *)v11 = v13;
        *(_DWORD *)(v11 + 8) = 19;
        goto LABEL_27;
      }
      if ( v10 == 85 )
      {
        v27 = (unsigned __int64 *)a3++;
        v28 = (int)luaO_utf8esc((__int64)__s1, *v27);
        v25 = (char *)&v37 - v28;
        v23 = *(_QWORD *)(a1 + 16);
        *(_QWORD *)(a1 + 16) = v23 + 16;
LABEL_30:
        v24 = a1;
        goto LABEL_33;
      }
      if ( v10 != 99 )
        goto LABEL_42;
      v16 = a3++;
      __s1[0] = *(_DWORD *)v16;
      if ( (luai_ctype_[(unsigned __int8)__s1[0] + 1] & 4) != 0 )
      {
        v23 = *(_QWORD *)(a1 + 16);
        *(_QWORD *)(a1 + 16) = v23 + 16;
        v25 = __s1;
        v24 = a1;
LABEL_32:
        v28 = 1;
LABEL_33:
        v30 = luaS_newlstr(v24, v25, v28);
        *(_QWORD *)v23 = v30;
        *(_DWORD *)(v23 + 8) = *(unsigned __int8 *)(v30 + 8) | 0x40;
        goto LABEL_34;
      }
      luaO_pushfstring(a1, "<\\%d>", (unsigned __int8)__s1[0]);
LABEL_34:
      v7 += 2;
      v3 = v6 + 2;
      v6 = strchr(v6 + 2, 37);
      if ( !v6 )
        goto LABEL_37;
    }
    if ( (unsigned __int8)v6[1] > 0x6Fu )
    {
      if ( v10 != 112 )
      {
        if ( v10 != 115 )
LABEL_42:
          luaG_runerror(a1, "invalid option '%%%c' to 'lua_pushfstring'", (unsigned int)(char)v10);
        v17 = (char **)a3++;
        v18 = *v17;
        if ( v18 )
          v19 = v18;
        else
          v19 = "(null)";
        v20 = strlen(v19);
        v21 = *(_QWORD *)(a1 + 16);
        *(_QWORD *)(a1 + 16) = v21 + 16;
        v22 = luaS_newlstr(a1, v19, v20);
        *(_QWORD *)v21 = v22;
        *(_DWORD *)(v21 + 8) = *(unsigned __int8 *)(v22 + 8) | 0x40;
        goto LABEL_34;
      }
      v29 = (const void **)a3++;
      v28 = __sprintf_chk(__s1, 0, 0x28u, "%p", *v29);
      v23 = *(_QWORD *)(a1 + 16);
      *(_QWORD *)(a1 + 16) = v23 + 16;
      v25 = __s1;
      goto LABEL_30;
    }
    if ( v10 == 100 )
    {
      v11 = *(_QWORD *)(a1 + 16);
      *(_QWORD *)(a1 + 16) = v11 + 16;
      v26 = a3++;
      v13 = *(int *)v26;
      goto LABEL_26;
    }
    if ( v10 != 102 )
      goto LABEL_42;
    v14 = *(_QWORD *)(a1 + 16);
    *(_QWORD *)(a1 + 16) = v14 + 16;
    v15 = a3++;
    *(_QWORD *)v14 = *v15;
    *(_DWORD *)(v14 + 8) = 3;
LABEL_27:
    luaO_tostring(a1, (double *)(*(_QWORD *)(a1 + 16) - 16LL));
    goto LABEL_34;
  }
  v7 = 0;
LABEL_37:
  v31 = *(_QWORD *)(a1 + 16);
  if ( *(_QWORD *)(a1 + 48) - v31 <= 16 )
  {
    luaD_growstack(a1, 1);
    v31 = *(_QWORD *)(a1 + 16);
  }
  v32 = strlen(v3);
  *(_QWORD *)(a1 + 16) = v31 + 16;
  v33 = luaS_newlstr(a1, v3, v32);
  *(_QWORD *)v31 = v33;
  *(_DWORD *)(v31 + 8) = *(unsigned __int8 *)(v33 + 8) | 0x40;
  if ( v7 )
    luaV_concat(a1, v7 | 1u);
  return *(_QWORD *)(*(_QWORD *)(a1 + 16) - 16LL) + 24LL;
}
