// -[DLWServerManager _calculateServers:hash0:hash1:] @ 0x10006d6a8
void __cdecl -[DLWServerManager _calculateServers:hash0:hash1:](
        DLWServerManager *self,
        SEL a2,
        id a3,
        unsigned __int64 *a4,
        unsigned __int64 *a5)
{
  id v7; // x21
  void *v8; // x0
  void *v9; // x22
  __int64 v10; // x23
  __int64 v11; // x24
  void *v12; // x25
  void *v13; // x0
  __int128 v14; // [xsp+0h] [xbp-110h] BYREF
  __int128 v15; // [xsp+10h] [xbp-100h]
  __int128 v16; // [xsp+20h] [xbp-F0h]
  __int128 v17; // [xsp+30h] [xbp-E0h]
  _BYTE v18[128]; // [xsp+48h] [xbp-C8h] BYREF

  v7 = objc_retain(a3);
  *a4 = 0;
  *a5 = 0;
  v14 = 0u;
  v15 = 0u;
  v16 = 0u;
  v17 = 0u;
  v8 = objc_msgSend(v7, "countByEnumeratingWithState:objects:count:", &v14, v18, 16);
  if ( v8 )
  {
    v9 = v8;
    v10 = 0;
    v11 = *(_QWORD *)v15;
    do
    {
      v12 = 0;
      do
      {
        if ( *(_QWORD *)v15 != v11 )
          objc_enumerationMutation(v7);
        v13 = *(void **)(*((_QWORD *)&v14 + 1) + 8LL * (_QWORD)v12);
        *a5 ^= v10;
        objc_msgSend(v13, "parseServerHash0:hash1:", a4, a5);
        ++v10;
        v12 = (char *)v12 + 1;
      }
      while ( v9 != v12 );
      v9 = objc_msgSend(v7, "countByEnumeratingWithState:objects:count:", &v14, v18, 16);
    }
    while ( v9 );
  }
  objc_release(v7);
}
