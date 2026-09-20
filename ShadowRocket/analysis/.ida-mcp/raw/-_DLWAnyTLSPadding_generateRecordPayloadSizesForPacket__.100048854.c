// -[DLWAnyTLSPadding generateRecordPayloadSizesForPacket:] @ 0x100048854
// local variable allocation has failed, the output may be wrong!
id __cdecl -[DLWAnyTLSPadding generateRecordPayloadSizesForPacket:](DLWAnyTLSPadding *self, SEL a2, unsigned int a3)
{
  __int64 v3; // x19
  NSDictionary *v4; // x20
  NSString *v5; // x21
  id v6; // x19
  void *v7; // x20
  void *v8; // x21
  id v9; // x22
  void *v10; // x0
  void *v11; // x24
  __int64 v12; // x19
  void *i; // x25
  void *v14; // x27
  void *v15; // x26
  void *v16; // x20
  void *v17; // x28
  void *v18; // x27
  void *v19; // x20
  __int64 v20; // x27
  __int64 v21; // x2
  NSNumber *v22; // x20
  id v23; // x22
  void *v25; // [xsp+10h] [xbp-130h]
  void *v26; // [xsp+18h] [xbp-128h]
  __int128 v27; // [xsp+20h] [xbp-120h] BYREF
  __int128 v28; // [xsp+30h] [xbp-110h]
  __int128 v29; // [xsp+40h] [xbp-100h]
  __int128 v30; // [xsp+50h] [xbp-F0h]
  _BYTE v31[128]; // [xsp+60h] [xbp-E0h] BYREF

  v3 = *(_QWORD *)&a3;
  v4 = objc_retainAutoreleasedReturnValue(-[DLWAnyTLSPadding scheme](self, "scheme"));
  v5 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%u"), v3));
  v6 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v4, "objectForKeyedSubscript:", v5));
  objc_release(v5);
  objc_release(v4);
  if ( v6 )
  {
    v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "componentsSeparatedByString:", CFSTR(",")));
    if ( objc_msgSend(v7, "count") )
    {
      v26 = v6;
      v8 = objc_retainAutoreleasedReturnValue(+[NSMutableArray array](&OBJC_CLASS___NSMutableArray, "array"));
      v27 = 0u;
      v28 = 0u;
      v29 = 0u;
      v30 = 0u;
      v25 = v7;
      v9 = objc_retain(v7);
      v10 = objc_msgSend(v9, "countByEnumeratingWithState:objects:count:", &v27, v31, 16);
      if ( !v10 )
        goto LABEL_21;
      v11 = v10;
      v12 = *(_QWORD *)v28;
      while ( 1 )
      {
        for ( i = 0; i != v11; i = (char *)i + 1 )
        {
          if ( *(_QWORD *)v28 != v12 )
            objc_enumerationMutation(v9);
          v14 = *(void **)(*((_QWORD *)&v27 + 1) + 8LL * (_QWORD)i);
          v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v14, "componentsSeparatedByString:", CFSTR("-")));
          if ( objc_msgSend(v15, "count") != (void *)2 )
          {
            if ( !(unsigned int)objc_msgSend(v14, "isEqualToString:", CFSTR("c")) )
              goto LABEL_19;
            v21 = 0xFFFFFFFFLL;
            goto LABEL_18;
          }
          v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v15, "objectAtIndexedSubscript:", 0));
          v17 = objc_msgSend(v16, "longLongValue");
          objc_release(v16);
          v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v15, "objectAtIndexedSubscript:", 1));
          v19 = objc_msgSend(v18, "longLongValue");
          objc_release(v18);
          if ( (__int64)v17 >= (__int64)v19 )
            v20 = (__int64)v19;
          else
            v20 = (__int64)v17;
          if ( v20 >= 1 )
          {
            if ( (__int64)v19 <= (__int64)v17 )
              v21 = v20;
            else
              v21 = arc4random_uniform((_DWORD)v19 - v20) + (unsigned int)v20;
LABEL_18:
            v22 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", v21));
            objc_msgSend(v8, "addObject:", v22);
            objc_release(v22);
          }
LABEL_19:
          objc_release(v15);
        }
        v11 = objc_msgSend(v9, "countByEnumeratingWithState:objects:count:", &v27, v31, 16);
        if ( !v11 )
        {
LABEL_21:
          objc_release(v9);
          v23 = objc_msgSend(v8, "copy");
          objc_release(v8);
          v7 = v25;
          v6 = v26;
          goto LABEL_24;
        }
      }
    }
    v23 = objc_retain(__NSArray0__);
LABEL_24:
    objc_release(v7);
  }
  else
  {
    v23 = objc_retain(__NSArray0__);
  }
  objc_release(v6);
  return objc_autoreleaseReturnValue(v23);
}
