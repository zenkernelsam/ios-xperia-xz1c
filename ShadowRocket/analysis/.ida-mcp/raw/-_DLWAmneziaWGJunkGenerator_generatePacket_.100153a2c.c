// -[DLWAmneziaWGJunkGenerator generatePacket] @ 0x100153a2c
id __cdecl -[DLWAmneziaWGJunkGenerator generatePacket](DLWAmneziaWGJunkGenerator *self, SEL a2)
{
  NSMutableData *v3; // x19
  NSMutableArray *v4; // x20
  void *v5; // x0
  void *v6; // x21
  __int64 v7; // x23
  void *v8; // x24
  void *v9; // x22
  __int128 v11; // [xsp+0h] [xbp-110h] BYREF
  __int128 v12; // [xsp+10h] [xbp-100h]
  __int128 v13; // [xsp+20h] [xbp-F0h]
  __int128 v14; // [xsp+30h] [xbp-E0h]
  _BYTE v15[128]; // [xsp+48h] [xbp-C8h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithCapacity:](&OBJC_CLASS___NSMutableData, "dataWithCapacity:", self->_packetSize));
  v11 = 0u;
  v12 = 0u;
  v13 = 0u;
  v14 = 0u;
  v4 = objc_retain(self->_generators);
  v5 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
         v4,
         "countByEnumeratingWithState:objects:count:",
         &v11,
         v15,
         16);
  if ( v5 )
  {
    v6 = v5;
    v7 = *(_QWORD *)v12;
    do
    {
      v8 = 0;
      do
      {
        if ( *(_QWORD *)v12 != v7 )
          objc_enumerationMutation(v4);
        v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(*(id *)(*((_QWORD *)&v11 + 1) + 8LL * (_QWORD)v8), "generate", (_QWORD)v11));
        -[NSMutableData appendData:](v3, "appendData:", v9);
        objc_release(v9);
        v8 = (char *)v8 + 1;
      }
      while ( v6 != v8 );
      v6 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
             v4,
             "countByEnumeratingWithState:objects:count:",
             &v11,
             v15,
             16);
    }
    while ( v6 );
  }
  objc_release(v4);
  return objc_autoreleaseReturnValue(v3);
}
