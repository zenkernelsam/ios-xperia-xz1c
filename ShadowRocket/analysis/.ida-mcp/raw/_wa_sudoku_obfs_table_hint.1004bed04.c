// _wa_sudoku_obfs_table_hint @ 0x1004bed04
__int64 __fastcall wa_sudoku_obfs_table_hint(
        const char *a1,
        __int64 a2,
        const char *a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8,
        __int128 a9,
        __int128 a10,
        int a11,
        __int16 a12,
        char a13,
        char a14,
        __int64 a15)
{
  __int64 v17; // x22
  __int64 v18; // x23
  const char *v19; // x20
  const char *v20; // x22
  const char *v21; // x23
  size_t v22; // x24
  size_t v23; // x8
  __int64 v24; // x19
  CC_LONG len[4]; // [xsp+0h] [xbp-80h] BYREF
  __int128 data; // [xsp+10h] [xbp-70h]
  char v28; // [xsp+27h] [xbp-59h] BYREF
  unsigned int md[8]; // [xsp+28h] [xbp-58h] BYREF

  v28 = 0;
  sub_1004BAD74(a2, md, len);
  v17 = *(_QWORD *)len;
  if ( *(_QWORD *)len && (v18 = *(_QWORD *)md, !(unsigned int)sub_1004B8D20(*(_QWORD *)md, *(_QWORD *)len, "entropy")) )
  {
    v19 = "prefer_entropy";
    if ( !(unsigned int)sub_1004B8D20(v18, v17, "prefer_entropy") )
    {
      v19 = "prefer_ascii";
      if ( !(unsigned int)sub_1004B8D20(v18, v17, "ascii") && !(unsigned int)sub_1004B8D20(v18, v17, "prefer_ascii") )
      {
        v19 = "up_ascii_down_entropy";
        if ( !(unsigned int)sub_1004B8D20(v18, v17, "up_ascii_down_entropy")
          && !(unsigned int)sub_1004B8D20(v18, v17, "up_prefer_ascii_down_prefer_entropy") )
        {
          v19 = "up_entropy_down_ascii";
          if ( !(unsigned int)sub_1004B8D20(v18, v17, "up_entropy_down_ascii")
            && !(unsigned int)sub_1004B8D20(v18, v17, "up_prefer_entropy_down_prefer_ascii") )
          {
            v19 = "prefer_entropy";
          }
        }
      }
    }
  }
  else
  {
    v19 = "prefer_entropy";
  }
  *(_OWORD *)len = 0u;
  data = 0u;
  if ( !a3 )
  {
    v21 = "";
    v20 = "";
    goto LABEL_14;
  }
  v20 = "";
  if ( !*a3 )
  {
    v21 = "";
    if ( !a1 )
      goto LABEL_27;
    goto LABEL_15;
  }
  v21 = a3;
  if ( strcmp(v19, "prefer_entropy") )
  {
    v21 = !strcmp(v19, "up_entropy_down_ascii") ? a3 : "";
    if ( strcmp(v19, "up_ascii_down_entropy") )
    {
LABEL_14:
      if ( !a1 )
        goto LABEL_27;
      goto LABEL_15;
    }
  }
  v20 = a3;
  if ( !a1 )
  {
LABEL_27:
    v22 = 128;
    if ( !a3 )
      goto LABEL_28;
    goto LABEL_16;
  }
LABEL_15:
  v22 = strlen(a1) + 128;
  if ( !a3 )
  {
LABEL_28:
    v23 = 0;
    goto LABEL_29;
  }
LABEL_16:
  v23 = 2 * strlen(a3);
LABEL_29:
  if ( (unsigned int)sudoku_buf_alloc(len, v23 + v22)
    && (unsigned int)sub_1004BF014(len, "sudoku-table-hint")
    && sudoku_buf_cat(len, &v28, 1)
    && (unsigned int)sub_1004BF014(len, a1)
    && sudoku_buf_cat(len, &v28, 1)
    && (unsigned int)sub_1004BF014(len, v19)
    && sudoku_buf_cat(len, &v28, 1)
    && (unsigned int)sub_1004BF070(len, v21)
    && sudoku_buf_cat(len, &v28, 1)
    && (unsigned int)sub_1004BF070(len, v20) )
  {
    CC_SHA256((const void *)data, len[0], (unsigned __int8 *)md);
    v24 = bswap32(md[0]);
    sub_1004B8158(len);
    sodium_memzero((__int64)md, 0x20u);
  }
  else
  {
    sub_1004B8158(len);
    return 0;
  }
  return v24;
}
