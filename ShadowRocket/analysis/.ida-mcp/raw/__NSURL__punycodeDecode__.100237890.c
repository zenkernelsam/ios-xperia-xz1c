// +[NSURL _punycodeDecode:] @ 0x100237890
id __cdecl +[NSURL _punycodeDecode:](id a1, SEL a2, id a3)
{
  id v3; // x19
  char *v4; // x0
  char *v5; // x21
  _BYTE *v6; // x20
  unsigned __int64 v7; // x22
  char *v8; // x0
  __int64 v9; // x1
  char *v10; // x24
  __int64 v11; // x23
  char *v12; // x8
  char *v13; // x26
  _DWORD *v14; // x0
  _DWORD *v15; // x21
  __int64 v16; // x25
  unsigned int v17; // w0
  unsigned __int64 v18; // x25
  unsigned int v19; // w28
  unsigned int v20; // w27
  unsigned __int64 v21; // x26
  unsigned int v22; // w0
  __int64 v23; // x8
  unsigned int v24; // w9
  unsigned __int64 v25; // x8
  unsigned __int64 v26; // x23
  int v27; // w26
  unsigned __int64 v28; // x8
  int v29; // w0
  unsigned __int64 v30; // x9
  unsigned __int64 v31; // x23
  int *v32; // x25
  id v33; // x22
  void *v34; // x21
  void *v35; // x0
  id v36; // x20
  char *v38; // [xsp+0h] [xbp-70h]
  unsigned __int64 v39; // [xsp+8h] [xbp-68h]
  char *v40; // [xsp+10h] [xbp-60h]
  int v41; // [xsp+1Ch] [xbp-54h]

  v3 = objc_retain(a3);
  v4 = (char *)objc_msgSend(v3, "length");
  v5 = v4 - 4;
  if ( (unsigned __int64)v4 < 4 )
    goto LABEL_49;
  v6 = v4;
  if ( objc_msgSend(v3, "compare:options:range:", CFSTR("xn--"), 1, 0, 4)
    || ((unsigned int)objc_msgSend(v3, "canBeConvertedToEncoding:", 1) & 1) == 0 )
  {
    goto LABEL_49;
  }
  v7 = 4;
  v8 = (char *)objc_msgSend(v3, "rangeOfString:options:range:", CFSTR("-"), 4, 4, v5);
  v10 = v8 - 4;
  v11 = v9 ? (__int64)(v8 - 4) : 0LL;
  if ( v9 )
  {
    v7 = (unsigned __int64)&v8[v9];
    v12 = (char *)(v6 - &v8[v9]);
  }
  else
  {
    v12 = v5;
  }
  if ( !v12 )
    goto LABEL_49;
  v13 = &v12[v11];
  v14 = malloc(4LL * (_QWORD)&v12[v11]);
  if ( !v14 )
    goto LABEL_49;
  v15 = v14;
  if ( v11 )
  {
    v16 = 0;
    while ( 1 )
    {
      v17 = (unsigned int)objc_msgSend(v3, "characterAtIndex:", v16 + 4);
      if ( v17 >= 0x80 )
        goto LABEL_48;
      v15[v16++] = v17;
      if ( v11 == v16 )
        goto LABEL_18;
    }
  }
  v10 = 0;
LABEL_18:
  if ( v7 < (unsigned __int64)v6 )
  {
    v38 = v13;
    v18 = 0;
    v19 = 72;
    v41 = 128;
    v40 = v10;
LABEL_20:
    v20 = 36;
    v21 = 1;
    v39 = v18;
    while ( 1 )
    {
      v22 = (unsigned int)objc_msgSend(v3, "characterAtIndex:", v7, v38);
      if ( v22 > 0x7A )
        break;
      v23 = (unsigned int)word_1005C9500[v22];
      if ( (v23 & 0x80000000) != 0 || ~v18 / v21 < (unsigned int)v23 )
        break;
      v18 += v21 * v23;
      v24 = v20 - v19;
      if ( v20 >= v19 + 26 )
        v24 = 26;
      if ( v20 <= v19 )
        v24 = 1;
      if ( v24 > (unsigned int)v23 )
      {
        v10 = v40 + 1;
        v25 = (v18 - v39) >> 1;
        if ( !v39 )
          v25 = v18 / 0x2BC;
        v26 = v25 / (unsigned __int64)v10 + v25;
        if ( v26 < 0x1C8 )
        {
          v27 = 0;
          v29 = v41;
        }
        else
        {
          v27 = 0;
          v28 = v25 / (unsigned __int64)v10 + v25;
          v29 = v41;
          do
          {
            v26 = v28 / 0x23;
            v27 += 36;
            v30 = v28 >> 3;
            v28 /= 0x23u;
          }
          while ( v30 > 0x7CA );
        }
        if ( v18 / (unsigned __int64)v10 > (unsigned int)~v29 )
          break;
        v41 = v29 + v18 / (unsigned __int64)v10;
        if ( !(unsigned int)sub_1002377D4() || v40 >= v38 )
          break;
        ++v7;
        v19 = v27 + 4 * ((9 * (_WORD)v26) & 0x3FFFu) / (unsigned __int16)(v26 + 38);
        v31 = v18 % (unsigned __int64)v10;
        v32 = &v15[v18 % (unsigned __int64)v10];
        memmove(v32 + 1, &v15[v31], 4LL * (_QWORD)&v40[-v31]);
        *v32 = v41;
        v18 = v31 + 1;
        ++v40;
        if ( v7 < (unsigned __int64)v6 )
          goto LABEL_20;
        goto LABEL_43;
      }
      if ( is_mul_ok(36 - v24, v21) )
      {
        ++v7;
        v21 *= 36 - v24;
        v20 += 36;
        if ( v7 < (unsigned __int64)v6 )
          continue;
      }
      break;
    }
LABEL_48:
    free(v15);
LABEL_49:
    v36 = objc_retain(v3);
    goto LABEL_50;
  }
LABEL_43:
  v33 = objc_retainAutoreleasedReturnValue((id)sub_100237BF8(v15, v10));
  free(v15);
  if ( v33 )
  {
    v34 = objc_retainAutoreleasedReturnValue(objc_msgSend(v33, "precomposedStringWithCompatibilityMapping"));
    if ( objc_msgSend(v34, "compare:options:", v33, 2) )
      v35 = v3;
    else
      v35 = v34;
    v36 = objc_retain(v35);
    objc_release(v34);
  }
  else
  {
    v36 = objc_retain(v3);
  }
  objc_release(v33);
LABEL_50:
  objc_release(v3);
  return objc_autoreleaseReturnValue(v36);
}
