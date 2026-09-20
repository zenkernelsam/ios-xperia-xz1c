// -[DLWScriptItem parseWithMap:string:name:] @ 0x100004ffc
void __cdecl -[DLWScriptItem parseWithMap:string:name:](DLWScriptItem *self, SEL a2, id a3, id a4, id a5)
{
  id v8; // x19
  NSString *v9; // x22
  id v10; // x20
  void *v11; // x0
  unsigned __int64 v12; // x24
  __int64 v13; // x25
  unsigned int v14; // w0
  void *v15; // x21
  void *v16; // x26
  __int64 v17; // x8
  __int64 v18; // x22
  __int64 v19; // x27
  __int64 v20; // x26
  __int64 v21; // x28
  __int64 v22; // x19
  unsigned int v23; // w0
  unsigned int v24; // w21
  __int64 v25; // x2
  __int64 v26; // x8
  void *v27; // x21
  unsigned __int64 v28; // x25
  __int64 v29; // x22
  unsigned int v30; // w0
  void *v31; // x24
  __int64 v32; // x3
  const __CFString *v33; // x21
  void *v34; // x21
  void *v35; // x23
  NSString *v36; // x21
  void *v37; // x22
  void *v38; // x21
  DLWScriptItem *v39; // [xsp+18h] [xbp-78h]
  void *v40; // [xsp+20h] [xbp-70h]
  __int64 v41; // [xsp+28h] [xbp-68h]
  id v42; // [xsp+30h] [xbp-60h]
  NSString *v43; // [xsp+38h] [xbp-58h]

  v8 = objc_retain(a3);
  v9 = (NSString *)objc_retain(a4);
  v10 = objc_retain(a5);
  v11 = objc_msgSend(v10, "length");
  if ( !v11 )
  {
LABEL_8:
    v13 = 0;
    goto LABEL_62;
  }
  v12 = (unsigned __int64)v11;
  v13 = 0;
  while ( 1 )
  {
    v14 = (unsigned int)objc_msgSend(v10, "characterAtIndex:", v13);
    if ( v14 <= 0x7F )
    {
      if ( (_DefaultRuneLocale.__runetype[v14] & 0x4000) != 0 )
        break;
      goto LABEL_7;
    }
    if ( __maskrune(v14, 0x4000u) )
      break;
LABEL_7:
    if ( v12 == ++v13 )
      goto LABEL_8;
  }
  v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "substringToIndex:", v13));
  v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v15, "lowercaseString"));
  objc_release(v15);
  v42 = v16;
  v43 = v9;
  if ( !(unsigned int)objc_msgSend(v16, "isEqualToString:", CFSTR("cron")) )
  {
    if ( ((unsigned int)objc_msgSend(v16, "isEqualToString:", CFSTR("http-response")) & 1) == 0
      && ((unsigned int)objc_msgSend(v16, "isEqualToString:", CFSTR("http-request")) & 1) == 0
      && ((unsigned int)objc_msgSend(v16, "isEqualToString:", CFSTR("rule")) & 1) == 0
      && ((unsigned int)objc_msgSend(v16, "isEqualToString:", CFSTR("event")) & 1) == 0
      && !(unsigned int)objc_msgSend(v16, "isEqualToString:", CFSTR("dns"))
      || (objc_msgSend(v8, "setObject:forKeyedSubscript:", v16, CFSTR("type")), v28 = v13 + 1, v28 >= v12) )
    {
LABEL_50:
      v13 = 0;
      goto LABEL_61;
    }
    v29 = 0;
    v20 = 0x7FFFFFFFFFFFFFFFLL;
    v21 = 0x7FFFFFFFFFFFFFFFLL;
    while ( 1 )
    {
      v30 = (unsigned int)objc_msgSend(v10, "characterAtIndex:", v28);
      if ( v30 > 0x7F )
      {
        if ( !__maskrune(v30, 0x4000u) )
        {
LABEL_47:
          v29 = 0;
          if ( v20 == 0x7FFFFFFFFFFFFFFFLL )
            v20 = v28;
          goto LABEL_49;
        }
      }
      else if ( (_DefaultRuneLocale.__runetype[v30] & 0x4000) == 0 )
      {
        goto LABEL_47;
      }
      if ( !v29 )
        v21 = v28;
      if ( v20 != 0x7FFFFFFFFFFFFFFFLL )
      {
        v32 = v21 - v20;
        v33 = CFSTR("pattern");
LABEL_59:
        v31 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "substringWithRange:", v20, v32));
        objc_msgSend(v8, "setObject:forKeyedSubscript:", v31, v33);
        v13 = v21;
        goto LABEL_60;
      }
      v29 = 1;
      v20 = 0x7FFFFFFFFFFFFFFFLL;
LABEL_49:
      if ( v12 == ++v28 )
        goto LABEL_50;
    }
  }
  objc_msgSend(v8, "setObject:forKeyedSubscript:", v16, CFSTR("type"));
  v17 = v13 + 1;
  if ( v13 + 1 >= v12 )
  {
    v13 = 0;
    v20 = 0x7FFFFFFFFFFFFFFFLL;
    v21 = 0x7FFFFFFFFFFFFFFFLL;
    goto LABEL_54;
  }
  v39 = self;
  v40 = v8;
  v18 = 0;
  v19 = 0;
  v20 = 0x7FFFFFFFFFFFFFFFLL;
  v21 = 0x7FFFFFFFFFFFFFFFLL;
  v41 = 0x7FFFFFFFFFFFFFFFLL;
  while ( 2 )
  {
    v22 = v13;
    v13 = v17;
    v23 = (unsigned int)objc_msgSend(v10, "characterAtIndex:", v17);
    v24 = v23;
    if ( v23 > 0x7F )
    {
      if ( !__maskrune(v23, 0x4000u) )
        goto LABEL_21;
LABEL_14:
      if ( !v18 )
        v21 = v13;
      if ( v19 )
        goto LABEL_52;
      v18 = 1;
LABEL_18:
      v17 = v13 + 1;
      if ( v12 == v13 + 1 )
      {
        v13 = 0;
LABEL_52:
        v8 = v40;
        goto LABEL_53;
      }
      continue;
    }
    break;
  }
  if ( (_DefaultRuneLocale.__runetype[v23] & 0x4000) != 0 )
    goto LABEL_14;
LABEL_21:
  if ( v24 == 34 )
  {
    v25 = v41;
    if ( v41 == 0x7FFFFFFFFFFFFFFFLL )
    {
      v18 = 0;
      v26 = v22 + 2;
      goto LABEL_31;
    }
LABEL_32:
    v19 = v13 - v25;
    v27 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "substringWithRange:"));
    objc_msgSend(v40, "setObject:forKeyedSubscript:", v27, CFSTR("cronexpr"));
    objc_release(v27);
    v18 = 0;
    goto LABEL_18;
  }
  if ( v24 == 39 )
  {
    v25 = v41;
    if ( v41 == 0x7FFFFFFFFFFFFFFFLL )
    {
      v18 = 0;
      v26 = v13 + 1;
LABEL_31:
      v41 = v26;
      goto LABEL_18;
    }
    goto LABEL_32;
  }
  if ( v24 != 61 )
  {
    v18 = 0;
    if ( v20 == 0x7FFFFFFFFFFFFFFFLL )
      v20 = v13;
    goto LABEL_18;
  }
  v38 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "substringWithRange:", v20, v21 - v20));
  v8 = v40;
  objc_msgSend(v40, "setObject:forKeyedSubscript:", v38, CFSTR("cronexpr"));
  objc_release(v38);
  v13 = v21;
LABEL_53:
  self = v39;
LABEL_54:
  v31 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "objectForKeyedSubscript:", CFSTR("cronexpr")));
  if ( v31 || v21 == 0x7FFFFFFFFFFFFFFFLL )
  {
LABEL_60:
    objc_release(v31);
    goto LABEL_61;
  }
  if ( v20 != 0x7FFFFFFFFFFFFFFFLL )
  {
    v32 = v21 - v20;
    v33 = CFSTR("cronexpr");
    goto LABEL_59;
  }
LABEL_61:
  objc_release(v42);
  v9 = v43;
LABEL_62:
  v34 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "objectForKeyedSubscript:", CFSTR("type")));
  objc_release(v34);
  if ( v34 )
  {
    v35 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "substringFromIndex:", v13));
    v36 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%@=%@"), v35, v9));
    objc_release(v9);
    objc_release(v35);
    -[DLWScriptItem parseWithMap:string:](self, "parseWithMap:string:", v8, v36);
    v37 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "objectForKeyedSubscript:", CFSTR("type")));
    objc_msgSend(v8, "setObject:forKeyedSubscript:", v37, CFSTR("name"));
    objc_release(v37);
    v9 = v36;
  }
  objc_release(v10);
  objc_release(v9);
  objc_release(v8);
}
