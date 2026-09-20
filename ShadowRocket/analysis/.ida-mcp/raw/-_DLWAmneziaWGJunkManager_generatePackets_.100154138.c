// -[DLWAmneziaWGJunkManager generatePackets] @ 0x100154138
id __cdecl -[DLWAmneziaWGJunkManager generatePackets](DLWAmneziaWGJunkManager *self, SEL a2)
{
  NSMutableArray *v3; // x20
  NSMutableArray *v4; // x21
  void *v5; // x0
  void *v6; // x22
  __int64 v7; // x25
  void *v8; // x26
  void *v9; // x23
  unsigned __int64 v10; // x8
  signed __int64 defaultJunkCount; // x8
  unsigned __int64 v12; // x9
  __int128 v14; // [xsp+0h] [xbp-120h] BYREF
  __int128 v15; // [xsp+10h] [xbp-110h]
  __int128 v16; // [xsp+20h] [xbp-100h]
  __int128 v17; // [xsp+30h] [xbp-F0h]
  _BYTE v18[128]; // [xsp+48h] [xbp-D8h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(
         +[NSMutableArray arrayWithCapacity:](
           &OBJC_CLASS___NSMutableArray,
           "arrayWithCapacity:",
           -[NSMutableArray count](self->_tagGenerators, "count")));
  v14 = 0u;
  v15 = 0u;
  v16 = 0u;
  v17 = 0u;
  v4 = objc_retain(self->_tagGenerators);
  v5 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
         v4,
         "countByEnumeratingWithState:objects:count:",
         &v14,
         v18,
         16);
  if ( v5 )
  {
    v6 = v5;
    v7 = *(_QWORD *)v15;
    do
    {
      v8 = 0;
      do
      {
        if ( *(_QWORD *)v15 != v7 )
          objc_enumerationMutation(v4);
        v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(*(id *)(*((_QWORD *)&v14 + 1) + 8LL * (_QWORD)v8), "generatePacket", (_QWORD)v14));
        -[NSMutableArray addObject:](v3, "addObject:", v9);
        objc_release(v9);
        do
          v10 = __ldaxr((unsigned __int64 *)&qword_100801728);
        while ( __stlxr(v10 + 1, (unsigned __int64 *)&qword_100801728) );
        v8 = (char *)v8 + 1;
      }
      while ( v8 != v6 );
      v6 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
             v4,
             "countByEnumeratingWithState:objects:count:",
             &v14,
             v18,
             16);
    }
    while ( v6 );
  }
  objc_release(v4);
  defaultJunkCount = self->_defaultJunkCount;
  do
    v12 = __ldaxr((unsigned __int64 *)&qword_100801728);
  while ( __stlxr(v12 + defaultJunkCount, (unsigned __int64 *)&qword_100801728) );
  return objc_autoreleaseReturnValue(v3);
}
