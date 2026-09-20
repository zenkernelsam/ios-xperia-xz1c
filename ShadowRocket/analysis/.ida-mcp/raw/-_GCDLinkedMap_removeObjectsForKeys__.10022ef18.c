// -[GCDLinkedMap removeObjectsForKeys:] @ 0x10022ef18
void __cdecl -[GCDLinkedMap removeObjectsForKeys:](GCDLinkedMap *self, SEL a2, id a3)
{
  id v4; // x19
  id v5; // x21
  void *v6; // x0
  void *v7; // x22
  __int64 v8; // x23
  void *v9; // x24
  __int128 v10; // [xsp+0h] [xbp-110h] BYREF
  __int128 v11; // [xsp+10h] [xbp-100h]
  __int128 v12; // [xsp+20h] [xbp-F0h]
  __int128 v13; // [xsp+30h] [xbp-E0h]
  _BYTE v14[128]; // [xsp+48h] [xbp-C8h] BYREF

  v4 = objc_retain(a3);
  if ( objc_msgSend(v4, "count") )
  {
    v12 = 0u;
    v13 = 0u;
    v10 = 0u;
    v11 = 0u;
    v5 = objc_retain(v4);
    v6 = objc_msgSend(v5, "countByEnumeratingWithState:objects:count:", &v10, v14, 16);
    if ( v6 )
    {
      v7 = v6;
      v8 = *(_QWORD *)v11;
      do
      {
        v9 = 0;
        do
        {
          if ( *(_QWORD *)v11 != v8 )
            objc_enumerationMutation(v5);
          -[GCDLinkedMap removeObjectForKey:](
            self,
            "removeObjectForKey:",
            *(_QWORD *)(*((_QWORD *)&v10 + 1) + 8LL * (_QWORD)v9),
            (_QWORD)v10);
          v9 = (char *)v9 + 1;
        }
        while ( v7 != v9 );
        v7 = objc_msgSend(v5, "countByEnumeratingWithState:objects:count:", &v10, v14, 16);
      }
      while ( v7 );
    }
    objc_release(v5);
  }
  objc_release(v4);
}
