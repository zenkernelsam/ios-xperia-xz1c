// -[DLWLogicalRule matchDomain:] @ 0x100173cd0
bool __cdecl -[DLWLogicalRule matchDomain:](DLWLogicalRule *self, SEL a2, id a3)
{
  id v4; // x19
  DLWScriptItem *v5; // x20
  NSString *v6; // x23
  void *v7; // x20
  NSArray *v8; // x22
  void *v9; // x0
  void *v10; // x24
  __int64 v11; // x26
  void *i; // x27
  void *v13; // x25
  int v14; // w0
  NSString *v15; // x0
  id v16; // x24
  int v17; // w0
  unsigned __int8 v18; // w0
  __int128 v20; // [xsp+0h] [xbp-120h] BYREF
  __int128 v21; // [xsp+10h] [xbp-110h]
  __int128 v22; // [xsp+20h] [xbp-100h]
  __int128 v23; // [xsp+30h] [xbp-F0h]
  _BYTE v24[128]; // [xsp+48h] [xbp-D8h] BYREF

  v4 = objc_retain(a3);
  if ( !objc_msgSend(v4, "length")
    || (v5 = objc_retainAutoreleasedReturnValue(-[DLWLogicalRule script](self, "script")), objc_release(v5), v5) )
  {
    LOBYTE(v6) = 0;
    goto LABEL_51;
  }
  v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "lowercaseString"));
  if ( (unsigned int)-[DLWLogicalRule operator](self, "operator") - 20 >= 5
    && !-[DLWLogicalRule isFinal](self, "isFinal") )
  {
    LOBYTE(v6) = 0;
    goto LABEL_50;
  }
  if ( -[DLWLogicalRule operator](self, "operator") != 20
    && -[DLWLogicalRule operator](self, "operator") != 21
    && -[DLWLogicalRule operator](self, "operator") != 22
    && -[DLWLogicalRule operator](self, "operator") != 23
    && -[DLWLogicalRule operator](self, "operator") != 24 )
  {
    v15 = objc_retainAutoreleasedReturnValue(-[DLWLogicalRule argument](self, "argument"));
    v6 = v15;
    if ( v15 )
    {
      v8 = objc_retainAutoreleasedReturnValue(-[NSString lowercaseString](v15, "lowercaseString"));
    }
    else
    {
      v16 = objc_retainAutoreleasedReturnValue(-[DLWLogicalRule first](self, "first"));
      v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v16, "lowercaseString"));
      objc_release(v16);
    }
    objc_release(v6);
    v17 = -[DLWLogicalRule operator](self, "operator");
    LOBYTE(v6) = 0;
    if ( v17 <= 2 )
    {
      if ( !v17 )
      {
LABEL_45:
        v18 = (unsigned __int8)-[NSArray isEqualToString:](v8, "isEqualToString:", v7);
        goto LABEL_48;
      }
      if ( v17 == 1 )
      {
LABEL_47:
        v18 = (unsigned __int8)objc_msgSend(v7, "containsString:", v8);
        goto LABEL_48;
      }
      if ( v17 != 2 )
        goto LABEL_49;
    }
    else
    {
      if ( v17 <= 4 )
      {
        if ( v17 != 3 )
          goto LABEL_47;
        goto LABEL_45;
      }
      if ( v17 != 5 )
      {
        if ( v17 != 25 )
        {
LABEL_49:
          objc_release(v8);
          goto LABEL_50;
        }
        v18 = sub_100090B50(
                -[NSArray UTF8String](objc_retainAutorelease(v8), "UTF8String"),
                objc_msgSend(objc_retainAutorelease(v7), "UTF8String"));
LABEL_48:
        LOBYTE(v6) = v18;
        goto LABEL_49;
      }
    }
    v18 = (unsigned __int8)objc_msgSend(v7, "hasSuffix:", v8);
    goto LABEL_48;
  }
  v22 = 0u;
  v23 = 0u;
  v20 = 0u;
  v21 = 0u;
  v8 = objc_retainAutoreleasedReturnValue(-[DLWLogicalRule arguments](self, "arguments", 0));
  v9 = -[NSArray countByEnumeratingWithState:objects:count:](
         v8,
         "countByEnumeratingWithState:objects:count:",
         &v20,
         v24,
         16);
  if ( !v9 )
    goto LABEL_26;
  v10 = v9;
  v11 = *(_QWORD *)v21;
  while ( 2 )
  {
    for ( i = 0; i != v10; i = (char *)i + 1 )
    {
      if ( *(_QWORD *)v21 != v11 )
        objc_enumerationMutation(v8);
      v13 = *(void **)(*((_QWORD *)&v20 + 1) + 8LL * (_QWORD)i);
      v14 = -[DLWLogicalRule operator](self, "operator");
      LOBYTE(v6) = 0;
      if ( v14 > 22 )
      {
        if ( (unsigned int)(v14 - 23) >= 2 )
          goto LABEL_49;
LABEL_21:
        if ( ((unsigned int)objc_msgSend(v13, "matchDomain:", v7) & 1) != 0 )
        {
          LOBYTE(v6) = 1;
          goto LABEL_49;
        }
        continue;
      }
      if ( v14 != 20 )
      {
        if ( v14 != 21 )
        {
          if ( v14 == 22 )
            LODWORD(v6) = (unsigned int)objc_msgSend(v13, "matchDomain:", v7) ^ 1;
          goto LABEL_49;
        }
        goto LABEL_21;
      }
      if ( ((unsigned int)objc_msgSend(v13, "matchDomain:", v7) & 1) == 0 )
      {
        LOBYTE(v6) = 0;
        goto LABEL_49;
      }
    }
    v10 = -[NSArray countByEnumeratingWithState:objects:count:](
            v8,
            "countByEnumeratingWithState:objects:count:",
            &v20,
            v24,
            16);
    if ( v10 )
      continue;
    break;
  }
LABEL_26:
  objc_release(v8);
  LOBYTE(v6) = -[DLWLogicalRule operator](self, "operator") == 20;
LABEL_50:
  objc_release(v7);
LABEL_51:
  objc_release(v4);
  return (char)v6;
}
