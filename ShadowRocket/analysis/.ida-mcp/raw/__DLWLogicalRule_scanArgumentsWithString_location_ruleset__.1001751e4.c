// +[DLWLogicalRule scanArgumentsWithString:location:ruleset:] @ 0x1001751e4
id __cdecl +[DLWLogicalRule scanArgumentsWithString:location:ruleset:](
        id a1,
        SEL a2,
        id a3,
        unsigned __int64 a4,
        bool a5)
{
  _BOOL4 v5; // w25
  id v8; // x23
  __int64 v9; // x1
  __int64 v10; // x19
  __int64 v11; // x20
  unsigned __int64 v12; // x21
  unsigned int v13; // w0
  unsigned __int64 v14; // x8
  __int64 v15; // x22
  unsigned __int64 v16; // x19
  unsigned int v17; // w0
  unsigned int v18; // w20
  unsigned __int64 v19; // x20
  unsigned int v20; // w0
  unsigned int v21; // w19
  __int64 v22; // x24
  __int64 v23; // x26
  unsigned int v24; // w19
  bool v25; // w25
  unsigned __int64 v26; // x28
  unsigned int v27; // w0
  unsigned int v28; // w22
  bool v29; // zf
  __uint32_t v30; // w0
  unsigned __int64 v31; // x2
  void *v32; // x19
  void *v33; // x20
  DLWLogicalRule *v34; // x21
  unsigned int v35; // w0
  DLWLogicalRule *v36; // x21
  NSArray *v37; // x22
  id v39; // [xsp+8h] [xbp-A8h]
  _BOOL4 v40; // [xsp+14h] [xbp-9Ch]
  id v41; // [xsp+18h] [xbp-98h]
  __int64 v42; // [xsp+20h] [xbp-90h]
  __int64 v43; // [xsp+28h] [xbp-88h]
  unsigned __int64 v44; // [xsp+30h] [xbp-80h]
  unsigned int v45; // [xsp+3Ch] [xbp-74h]
  unsigned __int64 v46; // [xsp+40h] [xbp-70h]
  bool v47; // [xsp+4Ch] [xbp-64h]
  void *v48; // [xsp+50h] [xbp-60h] BYREF

  v5 = a5;
  v8 = objc_retain(a3);
  v41 = (id)objc_opt_new(&OBJC_CLASS___NSMutableArray, v9);
  if ( (unsigned __int64)objc_msgSend(v8, "length") > a4 )
  {
    v10 = 0;
    v11 = 0;
    v12 = 0;
    v40 = v5;
    v39 = a1;
LABEL_3:
    v13 = (unsigned int)objc_msgSend(v8, "characterAtIndex:", a4);
    if ( v13 == 44 )
    {
      if ( v10 == 1 && v11 > 1 )
      {
        v12 = a4 + 1;
        v10 = 1;
      }
      goto LABEL_84;
    }
    if ( v13 != 41 )
    {
      if ( v10 )
        v14 = v12;
      else
        v14 = a4 + 1;
      if ( v13 == 40 )
      {
        v12 = v14;
        ++v11;
        ++v10;
      }
      goto LABEL_84;
    }
    if ( --v10 != 1 && v11 > 1 )
      goto LABEL_84;
    v42 = v11;
    v43 = v10;
    v15 = 0;
    if ( v12 < (unsigned __int64)objc_msgSend(v8, "length") )
    {
      v16 = v12;
      do
      {
        v17 = (unsigned int)objc_msgSend(v8, "characterAtIndex:", v16);
        v18 = v17;
        if ( v17 > 0x7F )
        {
          if ( !__maskrune(v17, 0x4000u) )
          {
LABEL_19:
            if ( v18 != 40 )
              break;
            ++v16;
            ++v15;
            v12 = v16;
            continue;
          }
        }
        else if ( (_DefaultRuneLocale.__runetype[v17] & 0x4000) == 0 )
        {
          goto LABEL_19;
        }
        ++v16;
      }
      while ( v16 < (unsigned __int64)objc_msgSend(v8, "length") );
    }
    v19 = a4;
    if ( a4 <= v12 )
      goto LABEL_32;
    v19 = a4;
    while ( 1 )
    {
      v20 = (unsigned int)objc_msgSend(v8, "characterAtIndex:", v19);
      v21 = v20;
      if ( v20 > 0x7F )
      {
        if ( !__maskrune(v20, 0x4000u) )
        {
LABEL_28:
          if ( v21 != 41 )
            goto LABEL_31;
          if ( !--v15 )
            goto LABEL_32;
        }
      }
      else if ( (_DefaultRuneLocale.__runetype[v20] & 0x4000) == 0 )
      {
        goto LABEL_28;
      }
      if ( --v19 <= v12 )
      {
LABEL_31:
        v19 = a4;
LABEL_32:
        if ( v12 < v19 )
        {
          v22 = 0;
          v23 = 0;
          v45 = 0;
          v24 = 0;
          v47 = 0;
          v25 = 0;
          v44 = v12;
          v46 = v12;
          v26 = v12;
          while ( 1 )
          {
            v27 = (unsigned int)objc_msgSend(v8, "characterAtIndex:", v26);
            v28 = v27;
            if ( v27 != 39 && v27 != 34 )
              break;
            if ( v24 )
            {
              if ( v45 != 0 || v47 || v27 != v24 )
                goto LABEL_44;
              if ( v25 )
              {
                if ( v23 )
                {
                  v19 = v26;
LABEL_71:
                  v5 = v40;
                  a1 = v39;
                  v31 = v46;
                  goto LABEL_72;
                }
                v47 = 0;
                v25 = 1;
                v45 = v24;
              }
              else
              {
                v25 = 0;
                v47 = 0;
                v24 = 0;
                v45 = 0;
              }
            }
            else
            {
              v12 += v25;
              v46 += !v25;
              v24 = v27;
            }
LABEL_64:
            if ( v19 == ++v26 )
              goto LABEL_71;
          }
          if ( v24 )
          {
            v47 = v27 == 92;
LABEL_44:
            v29 = !v25;
            v25 = v25;
            if ( v29 )
              ++v22;
            else
              ++v23;
            goto LABEL_64;
          }
          if ( v27 > 0x7F )
            v30 = __maskrune(v27, 0x4000u);
          else
            v30 = _DefaultRuneLocale.__runetype[v27] & 0x4000;
          v31 = v46;
          if ( v30 )
          {
            if ( !v25 )
            {
              v25 = 0;
              v24 = 0;
              if ( !v22 )
              {
                ++v46;
                ++v44;
              }
              goto LABEL_64;
            }
            if ( v23 )
            {
              v19 = v26;
              v5 = v40;
              a1 = v39;
              goto LABEL_72;
            }
            v24 = 0;
            ++v12;
            goto LABEL_63;
          }
          if ( v28 == 44 )
          {
            if ( !v25 )
            {
              v24 = 0;
              v12 = v26 + 1;
LABEL_63:
              v25 = 1;
              goto LABEL_64;
            }
          }
          else if ( !v25 )
          {
            v25 = 0;
            v24 = 0;
            ++v22;
            goto LABEL_64;
          }
          v24 = 0;
          ++v23;
          goto LABEL_63;
        }
        v23 = 0;
        v22 = 0;
        v31 = v12;
        v44 = v12;
LABEL_72:
        v32 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "substringWithRange:", v31, v22));
        if ( ((unsigned int)objc_msgSend(v32, "isEqualToString:", CFSTR("AND")) & 1) != 0
          || ((unsigned int)objc_msgSend(v32, "isEqualToString:", CFSTR("OR")) & 1) != 0
          || (unsigned int)objc_msgSend(v32, "isEqualToString:", CFSTR("NOT")) )
        {
          v33 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "substringWithRange:", v44, v19 - v44));
          if ( v5 )
          {
            v34 = objc_retainAutoreleasedReturnValue(objc_msgSend(a1, "scanArgumentsWithString:location:ruleset:", v33, 0, 1));
            if ( -[DLWLogicalRule count](v34, "count") )
              objc_msgSend(v41, "addObjectsFromArray:", v34);
LABEL_82:
            objc_release(v34);
LABEL_83:
            objc_release(v33);
            v12 = a4 + 1;
            objc_release(v32);
            v11 = v42;
            v10 = v43;
LABEL_84:
            if ( ++a4 >= (unsigned __int64)objc_msgSend(v8, "length") )
              break;
            goto LABEL_3;
          }
          v34 = objc_retainAutoreleasedReturnValue(objc_msgSend(a1, "ruleWithString:", v33));
          if ( !v34 )
            goto LABEL_82;
        }
        else
        {
          v33 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "substringWithRange:", v12, v23));
          if ( v5 )
          {
            if ( !objc_msgSend(v32, "caseInsensitiveCompare:", CFSTR("RULE-SET"))
              || !objc_msgSend(v32, "caseInsensitiveCompare:", CFSTR("DOMAIN-SET")) )
            {
              objc_msgSend(v41, "addObject:", v33);
            }
            goto LABEL_83;
          }
          v36 = objc_alloc(&OBJC_CLASS___DLWLogicalRule);
          v48 = v33;
          v37 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", &v48, 1));
          v34 = -[DLWLogicalRule initWithOperator:arguments:](v36, "initWithOperator:arguments:", v32, v37);
          objc_release(v37);
        }
        v35 = -[DLWLogicalRule operator](v34, "operator");
        if ( v35 <= 0x13 && ((1 << v35) & 0x808C0) != 0 )
          objc_msgSend(v41, "insertObject:atIndex:", v34, 0);
        else
          objc_msgSend(v41, "addObject:", v34);
        goto LABEL_82;
      }
    }
  }
  objc_release(v8);
  return objc_autoreleaseReturnValue(v41);
}
