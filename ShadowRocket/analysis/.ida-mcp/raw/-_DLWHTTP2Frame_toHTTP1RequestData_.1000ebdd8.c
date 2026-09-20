// -[DLWHTTP2Frame toHTTP1RequestData] @ 0x1000ebdd8
id __cdecl -[DLWHTTP2Frame toHTTP1RequestData](DLWHTTP2Frame *self, SEL a2)
{
  NSArray *v2; // x23
  void *v3; // x0
  void *v4; // x24
  int v5; // w22
  __int64 v6; // x28
  void *i; // x27
  void *v8; // x19
  void *v9; // x20
  unsigned int v10; // w21
  __CFString *v11; // x1
  __CFString *v12; // x0
  void *v13; // x20
  unsigned int v14; // w21
  __CFString *v15; // x1
  void *v16; // x20
  unsigned int v17; // w21
  __CFString *v18; // x1
  NSArray *v19; // x24
  void *v20; // x0
  void *v21; // x25
  int v22; // w23
  __int64 v23; // x28
  void *j; // x21
  void *v25; // x22
  void *v26; // x19
  void *v27; // x20
  void *v28; // x22
  NSData *v29; // x19
  _BOOL4 v30; // w20
  NSData *v31; // x19
  void *v32; // x19
  void *v33; // x20
  NSData *v34; // x19
  NSUInteger v35; // x21
  NSData *v36; // x19
  int v37; // w21
  NSData *v38; // x19
  NSData *v39; // x19
  void *v40; // x19
  __CFString *v43; // [xsp+18h] [xbp-228h]
  __CFString *v44; // [xsp+20h] [xbp-220h]
  __CFString *v45; // [xsp+28h] [xbp-218h]
  __int64 v46; // [xsp+30h] [xbp-210h]
  id v47; // [xsp+38h] [xbp-208h]
  __int128 v48; // [xsp+40h] [xbp-200h] BYREF
  __int128 v49; // [xsp+50h] [xbp-1F0h]
  __int128 v50; // [xsp+60h] [xbp-1E0h]
  __int128 v51; // [xsp+70h] [xbp-1D0h]
  __int128 v52; // [xsp+80h] [xbp-1C0h] BYREF
  __int128 v53; // [xsp+90h] [xbp-1B0h]
  __int128 v54; // [xsp+A0h] [xbp-1A0h]
  __int128 v55; // [xsp+B0h] [xbp-190h]
  char __str[32]; // [xsp+C0h] [xbp-180h] BYREF
  _BYTE v57[128]; // [xsp+E0h] [xbp-160h] BYREF
  _BYTE v58[128]; // [xsp+160h] [xbp-E0h] BYREF

  v52 = 0u;
  v53 = 0u;
  v54 = 0u;
  v55 = 0u;
  v2 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2Frame headers](self, "headers"));
  v3 = -[NSArray countByEnumeratingWithState:objects:count:](
         v2,
         "countByEnumeratingWithState:objects:count:",
         &v52,
         v58,
         16);
  if ( !v3 )
  {
    v45 = CFSTR("GET");
    v43 = 0;
    v44 = CFSTR("/");
    goto LABEL_17;
  }
  v4 = v3;
  v5 = 0;
  v45 = CFSTR("GET");
  v6 = *(_QWORD *)v53;
  v43 = 0;
  v44 = CFSTR("/");
  do
  {
    for ( i = 0; i != v4; i = (char *)i + 1 )
    {
      if ( *(_QWORD *)v53 != v6 )
        objc_enumerationMutation(v2);
      v8 = *(void **)(*((_QWORD *)&v52 + 1) + 8LL * (_QWORD)i);
      v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "name"));
      v10 = (unsigned int)objc_msgSend(v9, "isEqualToString:", CFSTR(":method"));
      objc_release(v9);
      if ( v10 )
      {
        v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "value"));
        v12 = v45;
        v45 = v11;
      }
      else
      {
        v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "name"));
        v14 = (unsigned int)objc_msgSend(v13, "isEqualToString:", CFSTR(":path"));
        objc_release(v13);
        if ( v14 )
        {
          v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "value"));
          v12 = v44;
          v44 = v15;
        }
        else
        {
          v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "name"));
          v17 = (unsigned int)objc_msgSend(v16, "isEqualToString:", CFSTR(":authority"));
          objc_release(v16);
          if ( !v17 )
            continue;
          v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "value"));
          v12 = v43;
          v43 = v18;
        }
      }
      objc_release(v12);
      if ( ++v5 == 3 )
        goto LABEL_17;
    }
    v4 = -[NSArray countByEnumeratingWithState:objects:count:](
           v2,
           "countByEnumeratingWithState:objects:count:",
           &v52,
           v58,
           16);
  }
  while ( v4 );
LABEL_17:
  objc_release(v2);
  v47 = objc_retainAutoreleasedReturnValue(+[NSMutableString string](&OBJC_CLASS___NSMutableString, "string"));
  objc_msgSend(v47, "appendFormat:", CFSTR("%@ %@ HTTP/1.1\r\n"), v45, v44);
  v50 = 0u;
  v51 = 0u;
  v48 = 0u;
  v49 = 0u;
  v19 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2Frame headers](self, "headers"));
  v20 = -[NSArray countByEnumeratingWithState:objects:count:](
          v19,
          "countByEnumeratingWithState:objects:count:",
          &v48,
          v57,
          16);
  if ( v20 )
  {
    v21 = v20;
    v46 = 0;
    v22 = 0;
    v23 = *(_QWORD *)v49;
    do
    {
      for ( j = 0; j != v21; j = (char *)j + 1 )
      {
        if ( *(_QWORD *)v49 != v23 )
          objc_enumerationMutation(v19);
        v25 = *(void **)(*((_QWORD *)&v48 + 1) + 8LL * (_QWORD)j);
        v26 = objc_retainAutoreleasedReturnValue(objc_msgSend(v25, "name"));
        if ( ((unsigned int)objc_msgSend(v26, "hasPrefix:", CFSTR(":")) & 1) == 0
          && objc_msgSend(v26, "caseInsensitiveCompare:", CFSTR("Connection")) )
        {
          if ( objc_msgSend(v26, "caseInsensitiveCompare:", CFSTR("Host")) )
          {
            if ( objc_msgSend(v26, "caseInsensitiveCompare:", CFSTR("Content-Length")) )
              v22 |= objc_msgSend(v26, "caseInsensitiveCompare:", CFSTR("Transfer-Encoding")) == 0;
            else
              LODWORD(v46) = 1;
          }
          else
          {
            BYTE4(v46) = 1;
          }
          v27 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "capitalizedString"));
          v28 = objc_retainAutoreleasedReturnValue(objc_msgSend(v25, "value"));
          objc_msgSend(v47, "appendFormat:", CFSTR("%@: %@\r\n"), v27, v28);
          objc_release(v28);
          objc_release(v27);
        }
        objc_release(v26);
      }
      v21 = -[NSArray countByEnumeratingWithState:objects:count:](
              v19,
              "countByEnumeratingWithState:objects:count:",
              &v48,
              v57,
              16);
    }
    while ( v21 );
  }
  else
  {
    v46 = 0;
    v22 = 0;
  }
  objc_release(v19);
  if ( (v46 & 0x100000000LL) == 0 && v43 )
    objc_msgSend(v47, "appendFormat:", CFSTR("Host: %@\r\n"), v43);
  objc_msgSend(v47, "appendString:", CFSTR("Connection: keep-alive\r\n"));
  if ( -[DLWHTTP2Frame hasFlag:](self, "hasFlag:", 1) )
  {
    v29 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2Frame data](self, "data"));
    v30 = -[NSData length](v29, "length") == 0;
    objc_release(v29);
    if ( ((v30 | (unsigned int)v46 | v22) & 1) == 0 )
    {
      v31 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2Frame data](self, "data"));
      objc_msgSend(v47, "appendFormat:", CFSTR("Content-Length: %lu\r\n"), -[NSData length](v31, "length"));
      objc_release(v31);
    }
  }
  else if ( (((unsigned int)v46 | v22) & 1) == 0 )
  {
    objc_msgSend(v47, "appendString:", CFSTR("Transfer-Encoding: chunked\r\n"));
    -[DLWHTTP2Frame setIsChunked:](self, "setIsChunked:", 1);
  }
  objc_msgSend(v47, "appendString:", CFSTR("\r\n"));
  v32 = objc_retainAutoreleasedReturnValue(objc_msgSend(v47, "dataUsingEncoding:", 4));
  v33 = objc_msgSend(v32, "mutableCopy");
  objc_release(v32);
  v34 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2Frame data](self, "data"));
  v35 = -[NSData length](v34, "length");
  objc_release(v34);
  if ( v35 )
  {
    if ( -[DLWHTTP2Frame isChunked](self, "isChunked") )
    {
      v36 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2Frame data](self, "data"));
      v37 = snprintf(__str, 0x20u, "%lx\r\n", -[NSData length](v36, "length"));
      objc_release(v36);
      objc_msgSend(v33, "appendBytes:length:", __str, v37);
      v38 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2Frame data](self, "data"));
      objc_msgSend(v33, "appendData:", v38);
      objc_release(v38);
      objc_msgSend(v33, "appendBytes:length:", "\r\n", 2);
    }
    else
    {
      v39 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2Frame data](self, "data"));
      objc_msgSend(v33, "appendData:", v39);
      objc_release(v39);
    }
    -[DLWHTTP2Frame setData:](self, "setData:", 0);
  }
  if ( -[DLWHTTP2Frame isChunked](self, "isChunked") && -[DLWHTTP2Frame hasFlag:](self, "hasFlag:", 1) )
    objc_msgSend(v33, "appendBytes:length:", "0\r\n\r\n", 5);
  v40 = objc_msgSend(v33, "copy");
  objc_release(v33);
  objc_release(v47);
  objc_release(v43);
  objc_release(v44);
  objc_release(v45);
  return objc_autoreleaseReturnValue(v40);
}
