// -[DLWServer parsePort] @ 0x100067a80
void __cdecl -[DLWServer parsePort](DLWServer *self, SEL a2)
{
  NSDictionary *v3; // x21
  NSString *v4; // x20
  NSString *v5; // x21
  NSArray *v6; // x21
  NSArray *v7; // x21
  void *v8; // x0
  void *v9; // x23
  signed int v10; // w27
  __int64 v11; // x28
  void *i; // x19
  void *v13; // x25
  char *v14; // x0
  int v15; // w0
  __int64 v16; // x8
  char *v17; // x26
  void *v18; // x24
  void *v19; // x25
  int v20; // w26
  int v21; // w0
  bool v22; // zf
  __int64 v23; // x8
  id v24; // [xsp+0h] [xbp-130h]
  DLWServer *v25; // [xsp+8h] [xbp-128h]
  __int128 v26; // [xsp+10h] [xbp-120h] BYREF
  __int128 v27; // [xsp+20h] [xbp-110h]
  __int128 v28; // [xsp+30h] [xbp-100h]
  __int128 v29; // [xsp+40h] [xbp-F0h]
  _BYTE v30[128]; // [xsp+50h] [xbp-E0h] BYREF

  if ( !self->_port_range_ctx )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](self, "pluginParam"));
    v4 = (NSString *)objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v3, "objectForKeyedSubscript:", CFSTR("port")));
    objc_release(v3);
    if ( !-[NSString length](v4, "length") )
    {
      v5 = objc_retainAutoreleasedReturnValue(-[DLWServer port](self, "port"));
      objc_release(v4);
      v4 = v5;
    }
    v6 = objc_retainAutoreleasedReturnValue(-[NSString componentsSeparatedByString:](v4, "componentsSeparatedByString:", CFSTR(","), v4));
    self->_port_range_ctx = ($8FDA115C7D1F9B719A00C499D3F4E9D5 *)malloc(4 * -[NSArray count](v6, "count") + 4);
    v25 = self;
    self->_port_range_ctx->var0 = (unsigned int)-[NSArray count](v6, "count");
    v28 = 0u;
    v29 = 0u;
    v26 = 0u;
    v27 = 0u;
    v7 = objc_retain(v6);
    v8 = -[NSArray countByEnumeratingWithState:objects:count:](
           v7,
           "countByEnumeratingWithState:objects:count:",
           &v26,
           v30,
           16);
    if ( v8 )
    {
      v9 = v8;
      v10 = 0;
      v11 = *(_QWORD *)v27;
      do
      {
        for ( i = 0; i != v9; i = (char *)i + 1 )
        {
          if ( *(_QWORD *)v27 != v11 )
            objc_enumerationMutation(v7);
          v13 = *(void **)(*((_QWORD *)&v26 + 1) + 8LL * (_QWORD)i);
          v14 = (char *)objc_msgSend(v13, "rangeOfString:", CFSTR("-"));
          if ( v14 == (char *)0x7FFFFFFFFFFFFFFFLL )
          {
            v15 = (unsigned int)objc_msgSend(v13, "intValue");
            if ( v15 )
            {
              if ( v15 < 0x10000 )
              {
                v16 = (__int64)(v25->_port_range_ctx + v10++);
                *(_WORD *)(v16 + 4) = v15;
                *(_WORD *)(v16 + 6) = v15;
              }
            }
          }
          else
          {
            v17 = v14;
            v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "substringToIndex:", v14));
            v19 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "substringFromIndex:", v17 + 1));
            v20 = (unsigned int)objc_msgSend(v18, "intValue");
            v21 = (unsigned int)objc_msgSend(v19, "intValue");
            if ( v20 )
            {
              v22 = v20 >= 0x10000 || v21 == 0;
              if ( !v22 && v21 < 0x10000 )
              {
                v23 = (__int64)(v25->_port_range_ctx + v10++);
                *(_WORD *)(v23 + 4) = v20;
                *(_WORD *)(v23 + 6) = v21;
              }
            }
            objc_release(v19);
            objc_release(v18);
          }
        }
        v9 = -[NSArray countByEnumeratingWithState:objects:count:](
               v7,
               "countByEnumeratingWithState:objects:count:",
               &v26,
               v30,
               16);
      }
      while ( v9 );
    }
    else
    {
      v10 = 0;
    }
    objc_release(v7);
    v25->_port_range_ctx->var0 = v10;
    objc_release(v7);
    objc_release(v24);
  }
}
