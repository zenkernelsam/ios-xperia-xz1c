// -[DLWServer moveServer:] @ 0x100060808
void __cdecl -[DLWServer moveServer:](DLWServer *self, SEL a2, id a3)
{
  id v4; // x19
  void *v5; // x21
  void *v6; // x0
  void *v7; // x22
  __int64 v8; // x25
  void *i; // x26
  __int64 v10; // x23
  void *v11; // x24
  void *v12; // x0
  __int128 v13; // [xsp+0h] [xbp-120h] BYREF
  __int128 v14; // [xsp+10h] [xbp-110h]
  __int128 v15; // [xsp+20h] [xbp-100h]
  __int128 v16; // [xsp+30h] [xbp-F0h]
  _BYTE v17[128]; // [xsp+48h] [xbp-D8h] BYREF

  v4 = objc_retain(a3);
  v13 = 0u;
  v14 = 0u;
  v15 = 0u;
  v16 = 0u;
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend((id)objc_opt_class(self), "properties", 0));
  v6 = objc_msgSend(v5, "countByEnumeratingWithState:objects:count:", &v13, v17, 16);
  if ( v6 )
  {
    v7 = v6;
    v8 = *(_QWORD *)v14;
    do
    {
      for ( i = 0; i != v7; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v14 != v8 )
          objc_enumerationMutation(v5);
        v10 = *(_QWORD *)(*((_QWORD *)&v13 + 1) + 8LL * (_QWORD)i);
        v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "valueForKey:", v10));
        if ( v11 )
          -[DLWServer safeSetValue:forKey:](self, "safeSetValue:forKey:", v11, v10);
        objc_release(v11);
      }
      v7 = objc_msgSend(v5, "countByEnumeratingWithState:objects:count:", &v13, v17, 16);
    }
    while ( v7 );
  }
  objc_release(v5);
  v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "valueForKey:", CFSTR("udp")));
  if ( v12 )
  {
    objc_release(v12);
  }
  else if ( -[DLWServer supportsUdp](self, "supportsUdp") )
  {
    -[DLWServer setUdp:](self, "setUdp:", 1);
  }
  objc_release(v4);
}
