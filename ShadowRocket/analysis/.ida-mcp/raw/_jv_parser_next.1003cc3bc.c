// _jv_parser_next @ 0x1003cc3bc
__int64 __fastcall jv_parser_next(__int64 *a1)
{
  __int64 v2; // x20
  __int64 v5; // x0
  __int64 v6; // x1
  __int64 v7; // x1
  int v8; // w9
  __int64 v9; // x8
  __int64 v10; // x9
  __int64 v11; // x23
  int v12; // w8
  const char *v13; // x20
  char v15; // w9
  int v17; // w25
  _BYTE *v18; // x0
  __int64 v19; // x8
  unsigned __int64 v20; // x25
  unsigned __int8 *v21; // x20
  unsigned __int8 *v22; // x26
  unsigned int v23; // w8
  unsigned int v24; // t1
  char *v25; // x21
  __int64 v26; // x10
  unsigned __int64 v27; // x8
  int v28; // w11
  int v29; // w12
  __int64 v30; // x10
  unsigned int v31; // w9
  int v32; // w12
  int v33; // w13
  __int64 v34; // x0
  __int64 v36; // x0
  __int64 v37; // x0
  __int64 v38; // x0
  __int64 v39; // x1
  int v40; // w8
  const char *v41; // x1
  const char *v42; // x1
  int kind; // w0
  __int128 v44; // kr00_16
  __int64 v45; // x1
  unsigned __int64 v46; // x20
  _QWORD *v47; // x1
  _QWORD *v48; // x21
  __int64 v49; // x0
  _QWORD *v50; // x1
  unsigned __int64 v51; // x0
  _QWORD *v52; // x1
  __int64 v53; // x1
  __int64 v54; // x1
  _QWORD *v55; // x21
  __int128 v56; // [xsp+20h] [xbp-60h] BYREF

  if ( *((_DWORD *)a1 + 5) || !*a1 )
    return jv_invalid();
  if ( *((_DWORD *)a1 + 6) == 255 )
  {
    if ( (*((_BYTE *)a1 + 28) & 1) == 0 )
    {
      v5 = jv_string("Malformed BOM");
      return jv_invalid_with_msg(v5, v6);
    }
    *((_DWORD *)a1 + 50) = 3;
    sub_1003CCCD8(a1);
  }
  *(_QWORD *)&v56 = jv_invalid();
  *((_QWORD *)&v56 + 1) = v7;
  if ( (*((_BYTE *)a1 + 28) & 2) != 0 && (unsigned int)sub_1003CCD80(a1, &v56) )
    return v56;
  while ( 1 )
  {
    v8 = *((_DWORD *)a1 + 2);
    v9 = *((int *)a1 + 3);
    if ( (int)v9 >= v8 )
    {
      if ( *((_DWORD *)a1 + 4) )
      {
        if ( (_DWORD)v9 != v8 )
          sub_1005245D4();
        return jv_invalid();
      }
      *((_DWORD *)a1 + 5) = 1;
      if ( (_DWORD)v9 != v8 )
        sub_1005245FC();
      jv_free(v56, *((_QWORD **)&v56 + 1));
      v40 = *((_DWORD *)a1 + 50);
      if ( v40 )
      {
        if ( v40 == 3 )
        {
          v41 = "Unfinished abandoned text at EOF at line %d, column %d";
          return sub_1003CCE88(a1, v41);
        }
        v42 = "Unfinished string at EOF at line %d, column %d";
LABEL_146:
        v2 = sub_1003CCE88(a1, v42);
        sub_1003CCCD8(a1);
        *((_DWORD *)a1 + 50) = 3;
        return v2;
      }
      if ( sub_1003CCF20(a1) )
      {
        v42 = "%s at EOF at line %d, column %d";
        goto LABEL_146;
      }
      if ( (*((_BYTE *)a1 + 28) & 2) != 0 )
      {
        if ( !*((_DWORD *)a1 + 11) )
        {
          if ( (unsigned int)jv_get_kind(a1[11]) )
          {
            v46 = jv_array();
            v48 = v47;
            v49 = jv_copy(a1[6], (_DWORD *)a1[7]);
            v51 = jv_array_append(v46, v48, v49, v50);
            *(_QWORD *)&v56 = jv_array_append(v51, v52, a1[11], (_QWORD *)a1[12]);
            *((_QWORD *)&v56 + 1) = v53;
LABEL_183:
            a1[11] = jv_invalid();
            a1[12] = v54;
            if ( (*((_BYTE *)a1 + 28) & 1) == 0 )
              return v56;
            v55 = (_QWORD *)*((_QWORD *)&v56 + 1);
            v2 = v56;
            if ( (*((_BYTE *)a1 + 204) & 1) != 0 || (unsigned int)jv_get_kind(v56) != 4 )
              return v2;
            jv_free(v2, v55);
            v41 = "Potentially truncated top-level numeric value at EOF at line %d, column %d";
            return sub_1003CCE88(a1, v41);
          }
LABEL_182:
          v56 = *(_OWORD *)(a1 + 11);
          goto LABEL_183;
        }
      }
      else if ( !*((_DWORD *)a1 + 10) )
      {
        goto LABEL_182;
      }
      v42 = "Unfinished JSON term at EOF at line %d, column %d";
      goto LABEL_146;
    }
    v10 = *a1;
    *((_DWORD *)a1 + 3) = v9 + 1;
    v11 = *(unsigned __int8 *)(v10 + v9);
    v12 = *((_DWORD *)a1 + 50);
    if ( v12 != 3 )
      break;
    if ( (_DWORD)v11 == 10 )
    {
      v13 = 0;
      a1[15] = (unsigned int)(*((_DWORD *)a1 + 30) + 1);
    }
    else
    {
      ++*((_DWORD *)a1 + 31);
      if ( (_DWORD)v11 != 30 )
        goto LABEL_115;
      v13 = 0;
      *((_DWORD *)a1 + 50) = 0;
    }
LABEL_124:
    v25 = (char *)v13;
    if ( v13 )
      goto LABEL_154;
  }
  ++*((_DWORD *)a1 + 31);
  if ( (_DWORD)v11 == 10 )
  {
    a1[15] = (unsigned int)(*((_DWORD *)a1 + 30) + 1);
    goto LABEL_25;
  }
  if ( (_DWORD)v11 != 30 || (*((_DWORD *)a1 + 7) & 1) == 0 )
  {
LABEL_25:
    v15 = *((_BYTE *)a1 + 204);
    *((_BYTE *)a1 + 204) = v15 & 0xFE;
    if ( v12 )
    {
      if ( (_DWORD)v11 != 34 || v12 != 1 )
      {
        sub_1003CD29C(a1, (unsigned int)(char)v11);
        if ( (_DWORD)v11 == 92 && *((_DWORD *)a1 + 50) == 1 )
        {
          v13 = 0;
          *((_DWORD *)a1 + 50) = 2;
        }
        else
        {
          v13 = 0;
          *((_DWORD *)a1 + 50) = 1;
        }
        goto LABEL_124;
      }
      v18 = (_BYTE *)a1[13];
      v19 = *((int *)a1 + 28);
      if ( (int)v19 < 1 )
      {
        v21 = (unsigned __int8 *)a1[13];
LABEL_110:
        v38 = jv_string_sized(v18, (unsigned int)((_DWORD)v21 - (_DWORD)v18));
        v36 = sub_1003CDF40(a1, v38, v39);
        if ( v36 )
          goto LABEL_150;
        *((_DWORD *)a1 + 28) = 0;
        *((_DWORD *)a1 + 50) = 0;
        if ( (*((_BYTE *)a1 + 28) & 2) != 0 )
        {
          if ( (unsigned int)sub_1003CCD80(a1, &v56) )
            return v56;
        }
        else if ( (unsigned int)sub_1003CD240(a1, &v56) )
        {
          return v56;
        }
LABEL_115:
        v13 = 0;
        goto LABEL_124;
      }
      v20 = (unsigned __int64)&v18[v19];
      v21 = (unsigned __int8 *)a1[13];
      v22 = v21;
      while ( 1 )
      {
        v24 = *v22++;
        v23 = v24;
        if ( v24 != 92 )
        {
          if ( v23 < 0x20 )
          {
            v25 = "Invalid string: control characters from U+0000 through U+001F must be escaped";
            goto LABEL_154;
          }
          goto LABEL_81;
        }
        if ( (unsigned __int64)v22 >= v20 )
        {
          v25 = "Expected escape character at end of string";
          goto LABEL_154;
        }
        v22 = v18 + 2;
        v23 = (unsigned __int8)v18[1];
        v25 = "Invalid escape";
        if ( v23 <= 0x65 )
        {
          if ( v23 - 34 > 0x3A || ((1LL << ((unsigned __int8)v23 - 34)) & 0x400000000002001LL) == 0 )
          {
            if ( v23 != 98 )
              goto LABEL_154;
            LOBYTE(v23) = 8;
          }
          goto LABEL_81;
        }
        if ( (unsigned __int8)v18[1] <= 0x71u )
        {
          if ( v23 == 102 )
          {
            LOBYTE(v23) = 12;
          }
          else
          {
            if ( v23 != 110 )
              goto LABEL_154;
            LOBYTE(v23) = 10;
          }
          goto LABEL_81;
        }
        if ( v23 == 114 )
          break;
        if ( v23 == 116 )
        {
          LOBYTE(v23) = 9;
LABEL_81:
          *v21++ = v23;
          goto LABEL_82;
        }
        if ( v23 != 117 )
          goto LABEL_154;
        if ( (unsigned __int64)(v18 + 6) > v20 )
        {
          v25 = "Invalid \\uXXXX escape";
          goto LABEL_154;
        }
        v26 = 0;
        LODWORD(v27) = 0;
        do
        {
          v28 = (char)v22[v26];
          if ( (unsigned int)(v28 - 48) >= 0xA )
          {
            if ( (unsigned int)(v28 - 97) >= 6 )
            {
              if ( (unsigned int)(v28 - 65) > 5 )
                goto LABEL_130;
              v29 = -55;
            }
            else
            {
              v29 = -87;
            }
          }
          else
          {
            v29 = -48;
          }
          v27 = (v29 + v28) | (unsigned int)(16 * v27);
          ++v26;
        }
        while ( (_DWORD)v26 != 4 );
        if ( (v27 & 0x80000000) != 0 )
        {
LABEL_130:
          v25 = "Invalid characters in \\uXXXX escape";
          goto LABEL_154;
        }
        if ( (v27 & 0x7FFFFC00) == 0xD800 )
        {
          v22 = v18 + 12;
          if ( (unsigned __int64)(v18 + 12) > v20 || v18[6] != 92 || v18[7] != 117 )
            goto LABEL_142;
          v30 = 0;
          v31 = 0;
          do
          {
            v32 = (char)v18[v30 + 8];
            if ( (unsigned int)(v32 - 48) >= 0xA )
            {
              if ( (unsigned int)(v32 - 97) >= 6 )
              {
                if ( (unsigned int)(v32 - 65) > 5 )
                  goto LABEL_142;
                v33 = -55;
              }
              else
              {
                v33 = -87;
              }
            }
            else
            {
              v33 = -48;
            }
            v31 = (v33 + v32) | (16 * v31);
            ++v30;
          }
          while ( (_DWORD)v30 != 4 );
          if ( v31 >> 10 != 55 )
          {
LABEL_142:
            v25 = "Invalid \\uXXXX\\uXXXX surrogate pair escape";
            goto LABEL_154;
          }
          v27 = (v27 << 10) + v31 - 56613888;
        }
        else
        {
          v22 = v18 + 6;
        }
        if ( v27 >> 16 <= 0x10 )
          v34 = (unsigned int)v27;
        else
          v34 = 65533;
        v21 += (int)jvp_utf8_encode(v34, v21);
LABEL_82:
        v18 = v22;
        if ( (unsigned __int64)v22 >= v20 )
        {
          v18 = (_BYTE *)a1[13];
          goto LABEL_110;
        }
      }
      LOBYTE(v23) = 13;
      goto LABEL_81;
    }
    if ( (unsigned int)v11 <= 0x3A )
    {
      if ( ((1LL << v11) & 0x100002600LL) != 0 )
      {
        *((_BYTE *)a1 + 204) = v15 | 1;
        v17 = 1;
        goto LABEL_99;
      }
      if ( ((1LL << v11) & 0x400100000000000LL) != 0 )
        goto LABEL_98;
      if ( v11 == 34 )
      {
        v17 = 3;
        goto LABEL_99;
      }
    }
    if ( (unsigned int)(v11 - 91) > 0x22 || ((1LL << ((unsigned __int8)v11 - 91)) & 0x500000005LL) == 0 )
    {
      sub_1003CD29C(a1, (unsigned int)(char)v11);
      v13 = 0;
LABEL_120:
      if ( (*((_BYTE *)a1 + 28) & 2) != 0 )
      {
        if ( (unsigned int)sub_1003CCD80(a1, &v56) )
          return v56;
      }
      else if ( (unsigned int)sub_1003CD240(a1, &v56) )
      {
        return v56;
      }
      goto LABEL_124;
    }
LABEL_98:
    v17 = 2;
LABEL_99:
    v36 = sub_1003CCF20(a1);
    if ( v36 )
      goto LABEL_150;
    if ( (*((_BYTE *)a1 + 28) & 2) != 0 )
    {
      if ( (unsigned int)sub_1003CCD80(a1, &v56) )
        goto LABEL_102;
    }
    else if ( (unsigned int)sub_1003CD240(a1, &v56) )
    {
LABEL_102:
      v13 = "output produced";
      goto LABEL_105;
    }
    v13 = 0;
LABEL_105:
    if ( v17 != 1 )
    {
      if ( v17 == 2 )
      {
        if ( (*((_BYTE *)a1 + 28) & 2) != 0 )
          v37 = sub_1003CD314(a1, (unsigned int)(char)v11);
        else
          v37 = sub_1003CDAEC(a1, (unsigned int)(char)v11);
        v25 = (char *)v37;
        if ( v37 )
          goto LABEL_154;
      }
      else
      {
        *((_DWORD *)a1 + 50) = 1;
      }
    }
    goto LABEL_120;
  }
  if ( (*((_DWORD *)a1 + 7) & 2) == 0 )
  {
    if ( (*((_BYTE *)a1 + 204) & 1) == 0
      && (*((int *)a1 + 10) > 0 || *((int *)a1 + 28) > 0 || (unsigned int)jv_get_kind(a1[11]) == 4) )
    {
      goto LABEL_151;
    }
LABEL_149:
    v36 = sub_1003CCF20(a1);
    if ( v36 )
    {
LABEL_150:
      v25 = (char *)v36;
      goto LABEL_154;
    }
    if ( *((_DWORD *)a1 + 50) )
    {
LABEL_161:
      v44 = v56;
      if ( (unsigned int)jv_get_kind(v56) )
        sub_100524624();
      sub_1003CCCD8(a1);
      jv_free(v44, *((_QWORD **)&v44 + 1));
      *(_QWORD *)&v56 = jv_invalid();
      *((_QWORD *)&v56 + 1) = v45;
    }
    else if ( (*((_BYTE *)a1 + 28) & 2) != 0 )
    {
      if ( !(unsigned int)sub_1003CCD80(a1, &v56) )
        goto LABEL_161;
    }
    else if ( !(unsigned int)sub_1003CD240(a1, &v56) )
    {
      goto LABEL_161;
    }
    return v56;
  }
  kind = jv_get_kind(a1[11]);
  if ( *((int *)a1 + 11) <= 0 && (unsigned int)(kind - 5) < 0xFFFFFFFC )
    goto LABEL_149;
LABEL_151:
  if ( sub_1003CCF20(a1) )
  {
LABEL_152:
    v25 = "Truncated value";
    goto LABEL_154;
  }
  if ( (*((_BYTE *)a1 + 28) & 2) != 0 )
  {
    if ( *((_DWORD *)a1 + 11) )
      goto LABEL_152;
  }
  else if ( *((_DWORD *)a1 + 10) )
  {
    goto LABEL_152;
  }
  if ( (unsigned int)jv_get_kind(a1[11]) != 4 )
    goto LABEL_152;
  v25 = "Potentially truncated top-level numeric value";
LABEL_154:
  if ( v25 == "output produced" )
    return v56;
  jv_free(v56, *((_QWORD **)&v56 + 1));
  if ( (_DWORD)v11 != 30 && (*((_BYTE *)a1 + 28) & 1) != 0 )
  {
    *((_DWORD *)a1 + 50) = 3;
    v2 = sub_1003CCE88(
           a1,
           "%s at line %d, column %d (need RS to resync)",
           v25,
           *((_DWORD *)a1 + 30),
           *((_DWORD *)a1 + 31));
    sub_1003CCCD8(a1);
  }
  else
  {
    v2 = sub_1003CCE88(a1, "%s at line %d, column %d", v25, *((_DWORD *)a1 + 30), *((_DWORD *)a1 + 31));
    sub_1003CCCD8(a1);
    if ( (*((_BYTE *)a1 + 28) & 1) == 0 )
    {
      *a1 = 0;
      *((_DWORD *)a1 + 3) = 0;
    }
  }
  return v2;
}
