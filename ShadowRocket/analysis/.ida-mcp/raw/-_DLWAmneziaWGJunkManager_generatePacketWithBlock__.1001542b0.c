// -[DLWAmneziaWGJunkManager generatePacketWithBlock:] @ 0x1001542b0
void __cdecl -[DLWAmneziaWGJunkManager generatePacketWithBlock:](DLWAmneziaWGJunkManager *self, SEL a2, id a3)
{
  void (__fastcall **v4)(id, void *); // x19
  NSMutableArray *v5; // x21
  void *v6; // x0
  void *v7; // x22
  __int64 v8; // x25
  void *v9; // x26
  void *v10; // x23
  unsigned __int64 v11; // x8
  signed __int64 defaultJunkCount; // x8
  unsigned __int64 v13; // x9
  __int128 v14; // [xsp+0h] [xbp-120h] BYREF
  __int128 v15; // [xsp+10h] [xbp-110h]
  __int128 v16; // [xsp+20h] [xbp-100h]
  __int128 v17; // [xsp+30h] [xbp-F0h]
  _BYTE v18[128]; // [xsp+48h] [xbp-D8h] BYREF

  v4 = (void (__fastcall **)(id, void *))objc_retain(a3);
  v14 = 0u;
  v15 = 0u;
  v16 = 0u;
  v17 = 0u;
  v5 = objc_retain(self->_tagGenerators);
  v6 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
         v5,
         "countByEnumeratingWithState:objects:count:",
         &v14,
         v18,
         16);
  if ( v6 )
  {
    v7 = v6;
    v8 = *(_QWORD *)v15;
    do
    {
      v9 = 0;
      do
      {
        if ( *(_QWORD *)v15 != v8 )
          objc_enumerationMutation(v5);
        v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(*(id *)(*((_QWORD *)&v14 + 1) + 8LL * (_QWORD)v9), "generatePacket", (_QWORD)v14));
        v4[2](v4, v10);
        objc_release(v10);
        do
          v11 = __ldaxr((unsigned __int64 *)&qword_100801728);
        while ( __stlxr(v11 + 1, (unsigned __int64 *)&qword_100801728) );
        v9 = (char *)v9 + 1;
      }
      while ( v9 != v7 );
      v7 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
             v5,
             "countByEnumeratingWithState:objects:count:",
             &v14,
             v18,
             16);
    }
    while ( v7 );
  }
  objc_release(v5);
  defaultJunkCount = self->_defaultJunkCount;
  do
    v13 = __ldaxr((unsigned __int64 *)&qword_100801728);
  while ( __stlxr(v13 + defaultJunkCount, (unsigned __int64 *)&qword_100801728) );
  objc_release(v4);
}
