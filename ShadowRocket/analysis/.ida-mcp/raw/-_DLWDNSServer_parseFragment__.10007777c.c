// -[DLWDNSServer parseFragment:] @ 0x10007777c
void __cdecl -[DLWDNSServer parseFragment:](DLWDNSServer *self, SEL a2, id a3)
{
  void *v4; // x21
  NSMutableDictionary *v5; // x20
  void *v6; // x0
  void *v7; // x23
  const __CFString *v8; // x27
  __int64 v9; // x28
  void *i; // x22
  void *v11; // x25
  char *v12; // x0
  id v13; // x25
  const __CFString *v14; // x2
  char *v15; // x26
  const __CFString *v16; // x21
  void *v17; // x27
  void *v18; // x26
  id v19; // x27
  void *v20; // x0
  void *v21; // x0
  void *v22; // x22
  void *v23; // x23
  void *v24; // x22
  id obj; // [xsp+8h] [xbp-128h]
  __int128 v26; // [xsp+10h] [xbp-120h] BYREF
  __int128 v27; // [xsp+20h] [xbp-110h]
  __int128 v28; // [xsp+30h] [xbp-100h]
  __int128 v29; // [xsp+40h] [xbp-F0h]
  _BYTE v30[128]; // [xsp+50h] [xbp-E0h] BYREF

  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(a3, "componentsSeparatedByString:", CFSTR("&")));
  v5 = objc_retainAutoreleasedReturnValue(
         +[NSMutableDictionary dictionaryWithCapacity:](
           &OBJC_CLASS___NSMutableDictionary,
           "dictionaryWithCapacity:",
           objc_msgSend(v4, "count")));
  v26 = 0u;
  v27 = 0u;
  v28 = 0u;
  v29 = 0u;
  obj = objc_retain(v4);
  v6 = objc_msgSend(obj, "countByEnumeratingWithState:objects:count:", &v26, v30, 16);
  if ( v6 )
  {
    v7 = v6;
    v8 = CFSTR("=");
    v9 = *(_QWORD *)v27;
    do
    {
      for ( i = 0; i != v7; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v27 != v9 )
          objc_enumerationMutation(obj);
        v11 = *(void **)(*((_QWORD *)&v26 + 1) + 8LL * (_QWORD)i);
        v12 = (char *)objc_msgSend(v11, "rangeOfString:", v8);
        if ( v12 == (char *)0x7FFFFFFFFFFFFFFFLL )
        {
          v13 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer parseKeyOrValue:](self, "parseKeyOrValue:", v11));
          if ( (unsigned int)objc_msgSend(v13, "isEqualToString:", CFSTR("proxy")) )
            v14 = CFSTR("proxy");
          else
            v14 = CFSTR("true");
          -[NSMutableDictionary setObject:forKeyedSubscript:](v5, "setObject:forKeyedSubscript:", v14, v13);
        }
        else
        {
          v15 = v12;
          v16 = v8;
          v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "substringToIndex:", v12));
          v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "substringFromIndex:", v15 + 1));
          v13 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer parseKeyOrValue:](self, "parseKeyOrValue:", v17));
          objc_release(v17);
          v19 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer parseKeyOrValue:](self, "parseKeyOrValue:", v18));
          objc_release(v18);
          -[NSMutableDictionary setObject:forKeyedSubscript:](v5, "setObject:forKeyedSubscript:", v19, v13);
          v20 = v19;
          v8 = v16;
          objc_release(v20);
        }
        objc_release(v13);
      }
      v7 = objc_msgSend(obj, "countByEnumeratingWithState:objects:count:", &v26, v30, 16);
    }
    while ( v7 );
  }
  objc_release(obj);
  v21 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v5, "objectForKeyedSubscript:", CFSTR("p")));
  if ( v21 )
  {
    v22 = v21;
    v23 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v5, "objectForKeyedSubscript:", CFSTR("proxy")));
    objc_release(v23);
    objc_release(v22);
    if ( !v23 )
    {
      v24 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v5, "objectForKeyedSubscript:", CFSTR("p")));
      -[NSMutableDictionary setObject:forKeyedSubscript:](v5, "setObject:forKeyedSubscript:", v24, CFSTR("proxy"));
      objc_release(v24);
    }
  }
  -[DLWDNSServer setDict:](self, "setDict:", v5);
  objc_release(v5);
  objc_release(obj);
}
