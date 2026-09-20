// _wa_sudoku_settings_new @ 0x1004b8e00
_QWORD *__fastcall wa_sudoku_settings_new(const char *a1, const char *a2, const char *a3, char *a4)
{
  _QWORD *v8; // x19
  int v9; // w25
  const char *v10; // x24
  const char *v11; // x23
  const char *v12; // x22
  char *v13; // x25
  __int64 v14; // x1
  __int64 v15; // x2
  __int64 v16; // x3
  __int64 v17; // x4
  __int64 v18; // x5
  __int64 v19; // x6
  __int64 v20; // x7
  char *v21; // x24
  const char *v23; // x0
  __int64 v24; // x3
  __int64 v25; // x4
  __int64 v26; // x5
  __int64 v27; // x6
  __int64 v28; // x7
  int32x2_t v29; // d0
  _QWORD *v30; // x0
  _QWORD *v31; // x20
  __int64 v32; // x3
  __int64 v33; // x4
  __int64 v34; // x5
  __int64 v35; // x6
  __int64 v36; // x7
  int32x2_t v37; // d0
  _QWORD *v38; // x0
  __int128 v39; // [xsp+0h] [xbp-50h] BYREF
  __int128 v40; // [xsp+10h] [xbp-40h]
  __int128 v41; // [xsp+20h] [xbp-30h]
  __int128 v42; // [xsp+30h] [xbp-20h]
  __int128 v43; // [xsp+40h] [xbp-10h]

  v8 = calloc(1u, 0x38u);
  if ( a1 && *a1 && strcasecmp(a1, "chacha20-poly1305") )
  {
    if ( !strcasecmp(a1, "none") )
    {
      v9 = 1;
      if ( !a2 )
        goto LABEL_19;
    }
    else
    {
      if ( !strcasecmp(a1, "aes-128-gcm") )
        v9 = 2;
      else
        v9 = -1;
      if ( !a2 )
        goto LABEL_19;
    }
  }
  else
  {
    v9 = 0;
    if ( !a2 )
      goto LABEL_19;
  }
  if ( v8
    && (v9 & 0x80000000) == 0
    && *a2
    && (unsigned int)wa_sudoku_table_mode_parse(a3, (int *)&v39 + 3, (int *)&v39 + 2, (int *)&v39 + 1) )
  {
    v10 = (const char *)wa_sudoku_table_mode_name(HIDWORD(v39));
    v11 = wa_sudoku_table_layout_name(SDWORD2(v39));
    v12 = wa_sudoku_table_layout_name(SDWORD1(v39));
    *((_BYTE *)v8 + 52) = v9;
    v13 = strdup(a2);
    v8[1] = v13;
    v21 = strdup(v10);
    v8[2] = v21;
    if ( a4 )
    {
      if ( *a4 )
        a4 = strdup(a4);
      else
        a4 = 0;
    }
    v8[3] = a4;
    v23 = (const char *)wa_sudoku_client_aead_seed(
                          a2,
                          v14,
                          v15,
                          v16,
                          v17,
                          v18,
                          v19,
                          v20,
                          v39,
                          *((unsigned __int8 **)&v39 + 1),
                          v40,
                          v41,
                          v42,
                          v43);
    *v8 = v23;
    if ( !v13 )
      goto LABEL_29;
    if ( !v23 )
      goto LABEL_29;
    if ( !v21 )
      goto LABEL_29;
    v30 = wa_sudoku_table_new(
            v23,
            (__int64)v11,
            a4,
            v24,
            v25,
            v26,
            v27,
            v28,
            v39,
            *((__int64 *)&v39 + 1),
            v40,
            *((__int64 *)&v40 + 1),
            v41,
            SDWORD2(v41),
            SBYTE12(v41),
            v29,
            v42);
    v8[4] = v30;
    if ( !v30 )
      goto LABEL_29;
    v31 = v30;
    if ( !strcmp(v11, v12) )
    {
      v8[5] = v31;
    }
    else
    {
      v38 = wa_sudoku_table_new(
              (const char *)*v8,
              (__int64)v12,
              (_BYTE *)v8[3],
              v32,
              v33,
              v34,
              v35,
              v36,
              v39,
              *((__int64 *)&v39 + 1),
              v40,
              *((__int64 *)&v40 + 1),
              v41,
              SDWORD2(v41),
              SBYTE12(v41),
              v37,
              v42);
      v8[5] = v38;
      if ( !v38 )
      {
LABEL_29:
        wa_sudoku_settings_free(v8);
        return 0;
      }
    }
    *((_DWORD *)v8 + 12) = wa_sudoku_obfs_table_hint(
                             (const char *)*v8,
                             v8[2],
                             (const char *)v8[3],
                             v32,
                             v33,
                             v34,
                             v35,
                             v36,
                             v39,
                             v40,
                             v41,
                             SWORD2(v41),
                             SBYTE6(v41),
                             SBYTE7(v41),
                             *((__int64 *)&v41 + 1));
    *((_BYTE *)v8 + 53) = 0;
    return v8;
  }
LABEL_19:
  free(v8);
  return 0;
}
