// -[DLWWireguardSocket parseReserved] @ 0x10002d480
void __cdecl -[DLWWireguardSocket parseReserved](DLWWireguardSocket *self, SEL a2)
{
  DLWServer *v3; // x21
  NSString *v4; // x19
  NSRegularExpression *v5; // x21
  NSArray *v6; // x23
  DLWAmneziaWGObfuscator *v7; // x0
  DLWAmneziaWGObfuscator *awg; // x8
  void *v9; // x0
  void *v10; // x24
  int v11; // w28
  int v12; // w27
  __int64 v13; // x21
  void *v14; // x22
  int v15; // w8
  unsigned __int64 v16; // x26
  char v17; // w23
  void *v18; // x0
  __int64 v19; // x1
  NSString *v20; // x25
  NSArray *v21; // [xsp+0h] [xbp-140h]
  NSRegularExpression *v22; // [xsp+8h] [xbp-138h]
  __int64 v23; // [xsp+10h] [xbp-130h]
  NSArray *obj; // [xsp+18h] [xbp-128h]
  __int128 v25; // [xsp+20h] [xbp-120h] BYREF
  __int128 v26; // [xsp+30h] [xbp-110h]
  __int128 v27; // [xsp+40h] [xbp-100h]
  __int128 v28; // [xsp+50h] [xbp-F0h]
  _BYTE v29[128]; // [xsp+60h] [xbp-E0h] BYREF

  self->reserved = 0;
  v3 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server"));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWServer reserved](v3, "reserved"));
  objc_release(v3);
  if ( -[NSString length](v4, "length") )
  {
    if ( -[NSString hasPrefix:](v4, "hasPrefix:", CFSTR("0x")) )
    {
      self->reserved = bswap32(strtoul(-[NSString UTF8String](objc_retainAutorelease(v4), "UTF8String"), 0, 16)) >> 8;
    }
    else
    {
      v5 = objc_retainAutoreleasedReturnValue(
             +[NSRegularExpression regularExpressionWithPattern:options:error:](
               &OBJC_CLASS___NSRegularExpression,
               "regularExpressionWithPattern:options:error:",
               CFSTR("\\d+"),
               0,
               0));
      v6 = objc_retainAutoreleasedReturnValue(
             -[NSRegularExpression matchesInString:options:range:](
               v5,
               "matchesInString:options:range:",
               v4,
               0,
               0,
               -[NSString length](v4, "length")));
      if ( (void *)-[NSArray count](v6, "count") == (void *)9 )
      {
        v7 = -[DLWAmneziaWGObfuscator initWithString:](
               objc_alloc(&OBJC_CLASS___DLWAmneziaWGObfuscator),
               "initWithString:",
               v4);
        awg = self->awg;
        self->awg = v7;
        objc_release(awg);
      }
      else
      {
        v22 = v5;
        v23 = 180;
        v27 = 0u;
        v28 = 0u;
        v25 = 0u;
        v26 = 0u;
        v21 = v6;
        obj = objc_retain(v6);
        v9 = -[NSArray countByEnumeratingWithState:objects:count:](
               obj,
               "countByEnumeratingWithState:objects:count:",
               &v25,
               v29,
               16);
        if ( v9 )
        {
          v10 = v9;
          v11 = 0;
          v12 = 0;
          v13 = *(_QWORD *)v26;
LABEL_8:
          v14 = 0;
          if ( v11 <= 2 )
            v15 = 2;
          else
            v15 = v11;
          v16 = (unsigned int)(v15 - v11);
          v17 = 8 * v11;
          while ( 1 )
          {
            if ( *(_QWORD *)v26 != v13 )
              objc_enumerationMutation(obj);
            v18 = objc_msgSend(*(id *)(*((_QWORD *)&v25 + 1) + 8LL * (_QWORD)v14), "range", v21, v22, v23);
            v20 = objc_retainAutoreleasedReturnValue(-[NSString substringWithRange:](v4, "substringWithRange:", v18, v19));
            v12 |= (unsigned __int8)-[NSString intValue](v20, "intValue") << v17;
            objc_release(v20);
            if ( (void *)v16 == v14 )
              break;
            ++v11;
            v14 = (char *)v14 + 1;
            v17 += 8;
            if ( v10 == v14 )
            {
              v10 = -[NSArray countByEnumeratingWithState:objects:count:](
                      obj,
                      "countByEnumeratingWithState:objects:count:",
                      &v25,
                      v29,
                      16);
              if ( v10 )
                goto LABEL_8;
              break;
            }
          }
        }
        else
        {
          v12 = 0;
        }
        objc_release(obj);
        v5 = v22;
        *(_DWORD *)((char *)&self->super.super.isa + v23) = v12;
        v6 = v21;
      }
      objc_release(v6);
      objc_release(v5);
    }
  }
  objc_release(v4);
}
