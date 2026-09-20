// -[DLWLogicalRule needIP] @ 0x100173b94
bool __cdecl -[DLWLogicalRule needIP](DLWLogicalRule *self, SEL a2)
{
  NSArray *v4; // x19
  void *v5; // x0
  void *v6; // x20
  __int64 v7; // x21
  void *v8; // x22
  __int128 v9; // [xsp+0h] [xbp-100h] BYREF
  __int128 v10; // [xsp+10h] [xbp-F0h]
  __int128 v11; // [xsp+20h] [xbp-E0h]
  __int128 v12; // [xsp+30h] [xbp-D0h]
  _BYTE v13[128]; // [xsp+48h] [xbp-B8h] BYREF

  if ( -[DLWLogicalRule isFinal](self, "isFinal") )
  {
    return -[DLWLogicalRule operator](self, "operator") == 9 || -[DLWLogicalRule operator](self, "operator") == 10;
  }
  else
  {
    v11 = 0u;
    v12 = 0u;
    v9 = 0u;
    v10 = 0u;
    v4 = objc_retainAutoreleasedReturnValue(-[DLWLogicalRule arguments](self, "arguments", 0));
    v5 = -[NSArray countByEnumeratingWithState:objects:count:](
           v4,
           "countByEnumeratingWithState:objects:count:",
           &v9,
           v13,
           16);
    if ( v5 )
    {
      v6 = v5;
      v7 = *(_QWORD *)v10;
      while ( 2 )
      {
        v8 = 0;
        do
        {
          if ( *(_QWORD *)v10 != v7 )
            objc_enumerationMutation(v4);
          if ( ((unsigned int)objc_msgSend(*(id *)(*((_QWORD *)&v9 + 1) + 8LL * (_QWORD)v8), "needIP") & 1) != 0 )
          {
            objc_release(v4);
            return 1;
          }
          v8 = (char *)v8 + 1;
        }
        while ( v6 != v8 );
        v6 = -[NSArray countByEnumeratingWithState:objects:count:](
               v4,
               "countByEnumeratingWithState:objects:count:",
               &v9,
               v13,
               16);
        if ( v6 )
          continue;
        break;
      }
    }
    objc_release(v4);
    return 0;
  }
}
