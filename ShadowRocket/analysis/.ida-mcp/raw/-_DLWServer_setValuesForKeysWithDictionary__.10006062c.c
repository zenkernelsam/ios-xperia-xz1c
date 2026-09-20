// -[DLWServer setValuesForKeysWithDictionary:] @ 0x10006062c
void __cdecl -[DLWServer setValuesForKeysWithDictionary:](DLWServer *self, SEL a2, id a3)
{
  id v4; // x19
  void *v5; // x21
  void *v6; // x21
  void *v7; // x21
  void *v8; // x0
  void *v9; // x22
  __int64 v10; // x25
  void *i; // x26
  __int64 v12; // x23
  void *v13; // x24
  void *v14; // x0
  __int128 v15; // [xsp+0h] [xbp-120h] BYREF
  __int128 v16; // [xsp+10h] [xbp-110h]
  __int128 v17; // [xsp+20h] [xbp-100h]
  __int128 v18; // [xsp+30h] [xbp-F0h]
  _BYTE v19[128]; // [xsp+48h] [xbp-D8h] BYREF

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("file")));
  objc_release(v5);
  if ( v5 )
  {
    v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("file")));
    -[DLWServer setPath:](self, "setPath:", v6);
    objc_release(v6);
  }
  v17 = 0u;
  v18 = 0u;
  v15 = 0u;
  v16 = 0u;
  v7 = objc_retainAutoreleasedReturnValue(objc_msgSend((id)objc_opt_class(self), "properties", 0));
  v8 = objc_msgSend(v7, "countByEnumeratingWithState:objects:count:", &v15, v19, 16);
  if ( v8 )
  {
    v9 = v8;
    v10 = *(_QWORD *)v16;
    do
    {
      for ( i = 0; i != v9; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v16 != v10 )
          objc_enumerationMutation(v7);
        v12 = *(_QWORD *)(*((_QWORD *)&v15 + 1) + 8LL * (_QWORD)i);
        v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKey:", v12));
        if ( v13 )
          -[DLWServer safeSetValue:forKey:](self, "safeSetValue:forKey:", v13, v12);
        objc_release(v13);
      }
      v9 = objc_msgSend(v7, "countByEnumeratingWithState:objects:count:", &v15, v19, 16);
    }
    while ( v9 );
  }
  objc_release(v7);
  v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("udp")));
  if ( v14 )
  {
    objc_release(v14);
  }
  else if ( -[DLWServer supportsUdp](self, "supportsUdp") )
  {
    -[DLWServer setUdp:](self, "setUdp:", 1);
  }
  objc_release(v4);
}
