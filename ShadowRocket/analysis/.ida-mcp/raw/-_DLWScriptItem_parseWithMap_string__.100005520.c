// -[DLWScriptItem parseWithMap:string:] @ 0x100005520
void __cdecl -[DLWScriptItem parseWithMap:string:](DLWScriptItem *self, SEL a2, id a3, id a4)
{
  id v5; // x20
  char *v6; // x0
  char *v7; // x22
  char *v8; // x28
  char *v9; // x23
  char *v10; // x8
  char *v11; // x25
  unsigned int v12; // w0
  __uint32_t v13; // w0
  unsigned __int64 v14; // x26
  char *v15; // x23
  char *v16; // x19
  unsigned int v17; // w0
  unsigned int v18; // w24
  void *v19; // x24
  void *v20; // x23
  unsigned __int64 v21; // x24
  unsigned int v22; // w0
  unsigned int v23; // w25
  char *v24; // x25
  unsigned int v25; // w0
  unsigned int v26; // w26
  unsigned __int64 v27; // x8
  void *v28; // x22
  void *v29; // x24
  char *v30; // x24
  unsigned int v31; // w0
  id v32; // [xsp+8h] [xbp-58h]

  v32 = objc_retain(a3);
  v5 = objc_retain(a4);
  v6 = (char *)objc_msgSend(v5, "length");
  if ( !v6 )
    goto LABEL_58;
  v7 = v6;
  v8 = v6;
  do
  {
    v9 = v8 - 1;
    if ( (unsigned int)objc_msgSend(v5, "characterAtIndex:", v8 - 1) != 61 )
      goto LABEL_55;
    v10 = v8;
    do
    {
      v11 = v10 - 1;
      if ( v10 == (char *)1 )
      {
        v16 = 0;
        v14 = 0;
        goto LABEL_23;
      }
      v12 = (unsigned int)objc_msgSend(v5, "characterAtIndex:", v10 - 2);
      if ( v12 > 0x7F )
        v13 = __maskrune(v12, 0x4000u);
      else
        v13 = _DefaultRuneLocale.__runetype[v12] & 0x4000;
      v10 = v11;
    }
    while ( v13 );
    v14 = 0;
    v15 = v11;
    while ( 1 )
    {
      while ( 1 )
      {
        while ( 1 )
        {
          v16 = v15--;
          v17 = (unsigned int)objc_msgSend(v5, "characterAtIndex:", v15);
          v18 = v17;
          if ( v17 > 0x7F )
            break;
          if ( (_DefaultRuneLocale.__runetype[v17] & 0x4000) == 0 )
            goto LABEL_16;
LABEL_13:
          ++v14;
          if ( !v15 )
            goto LABEL_21;
        }
        if ( __maskrune(v17, 0x4000u) )
          goto LABEL_13;
LABEL_16:
        if ( v18 != 61 )
          break;
        v8 = v16;
        v11 = v15;
        if ( !v15 )
        {
LABEL_21:
          v16 = 0;
          goto LABEL_23;
        }
      }
      if ( v18 == 44 )
        break;
      v14 = 0;
      if ( !v15 )
        goto LABEL_21;
    }
    if ( v11 < v16 )
      break;
LABEL_23:
    if ( v11 - v16 <= v14 )
      break;
    v19 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "substringWithRange:", &v16[v14], v11 - v16 - v14));
    v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v19, "lowercaseString"));
    objc_release(v19);
    v21 = (unsigned __int64)v8;
    if ( v8 >= v7 )
      goto LABEL_33;
    while ( 2 )
    {
      v22 = (unsigned int)objc_msgSend(v5, "characterAtIndex:", v21);
      v23 = v22;
      if ( v22 > 0x7F )
      {
        if ( !__maskrune(v22, 0x4000u) )
          goto LABEL_29;
      }
      else if ( (_DefaultRuneLocale.__runetype[v22] & 0x4000) == 0 )
      {
LABEL_29:
        if ( v23 != 39 && v23 != 34 )
          goto LABEL_33;
      }
      if ( v7 != (char *)++v21 )
        continue;
      break;
    }
    v21 = (unsigned __int64)v7;
LABEL_33:
    if ( (unsigned __int64)(v7 - 1) > v21 )
    {
      while ( 2 )
      {
        v24 = v7 - 1;
        v25 = (unsigned int)objc_msgSend(v5, "characterAtIndex:", v7 - 1);
        v26 = v25;
        if ( v25 > 0x7F )
        {
          if ( !__maskrune(v25, 0x4000u) )
            goto LABEL_38;
        }
        else if ( (_DefaultRuneLocale.__runetype[v25] & 0x4000) == 0 )
        {
LABEL_38:
          if ( v26 > 0x2C || ((1LL << v26) & 0x108400000000LL) == 0 )
            break;
        }
        v27 = (unsigned __int64)(v7 - 2);
        --v7;
        if ( v27 <= v21 )
          goto LABEL_43;
        continue;
      }
    }
    v24 = v7;
LABEL_43:
    v28 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "substringWithRange:", v21, &v24[-v21]));
    if ( (unsigned int)objc_msgSend(v20, "isEqualToString:", CFSTR("type")) )
    {
      v29 = objc_retainAutoreleasedReturnValue(objc_msgSend(v28, "lowercaseString"));
      objc_msgSend(v32, "setObject:forKeyedSubscript:", v29, v20);
      objc_release(v29);
      if ( v16 )
      {
        do
        {
LABEL_47:
          v30 = v16 - 1;
          v31 = (unsigned int)objc_msgSend(v5, "characterAtIndex:", v16 - 1);
          if ( v31 != 34 && v31 != 44 )
          {
            if ( v31 > 0x7F )
            {
              if ( !__maskrune(v31, 0x4000u) )
                break;
            }
            else if ( (_DefaultRuneLocale.__runetype[v31] & 0x4000) == 0 )
            {
              break;
            }
          }
          --v16;
        }
        while ( v30 );
      }
    }
    else
    {
      objc_msgSend(v32, "setObject:forKeyedSubscript:", v28, v20);
      if ( v16 )
        goto LABEL_47;
    }
    objc_release(v28);
    objc_release(v20);
    v9 = v8 - 1;
    v7 = v16;
LABEL_55:
    v8 = v9;
  }
  while ( v9 );
LABEL_58:
  objc_release(v5);
  objc_release(v32);
}
