// -[DLWLogicalRule isAvailable] @ 0x100173960
bool __cdecl -[DLWLogicalRule isAvailable](DLWLogicalRule *self, SEL a2)
{
  NSArray *v2; // x21
  NSArray *v4; // x20
  unsigned int v5; // w22
  $E1AA1FE6C807B816405987096B52B123 *rfc5280; // x23
  bool v7; // w20
  NSArray *v8; // x19
  void *v9; // x0
  void *v10; // x20
  __int64 v11; // x21
  void *i; // x22
  __int128 v14; // [xsp+0h] [xbp-100h] BYREF
  __int128 v15; // [xsp+10h] [xbp-F0h]
  __int128 v16; // [xsp+20h] [xbp-E0h]
  __int128 v17; // [xsp+30h] [xbp-D0h]
  _BYTE v18[128]; // [xsp+48h] [xbp-B8h] BYREF

  if ( -[DLWLogicalRule operator](self, "operator") == 26 )
    return 0;
  v4 = objc_retainAutoreleasedReturnValue(-[DLWLogicalRule arguments](self, "arguments"));
  if ( !-[NSArray count](v4, "count") )
    goto LABEL_23;
  v5 = -[DLWLogicalRule operator](self, "operator");
  if ( v5 <= 0x13 )
  {
    v2 = objc_retainAutoreleasedReturnValue(-[DLWLogicalRule arguments](self, "arguments"));
    if ( (void *)-[NSArray count](v2, "count") != (void *)1 )
    {
      objc_release(v2);
LABEL_23:
      objc_release(v4);
      return 0;
    }
  }
  if ( -[DLWLogicalRule operator](self, "operator") == 14
    || -[DLWLogicalRule operator](self, "operator") == 15
    || -[DLWLogicalRule operator](self, "operator") == 16 )
  {
    rfc5280 = self->rfc5280;
    if ( v5 < 0x14 )
      objc_release(v2);
    objc_release(v4);
    if ( rfc5280 )
      goto LABEL_11;
    return 0;
  }
  if ( v5 <= 0x13 )
    objc_release(v2);
  objc_release(v4);
LABEL_11:
  if ( -[DLWLogicalRule isFinal](self, "isFinal") )
    return 1;
  v16 = 0u;
  v17 = 0u;
  v14 = 0u;
  v15 = 0u;
  v8 = objc_retainAutoreleasedReturnValue(-[DLWLogicalRule arguments](self, "arguments", 0));
  v9 = -[NSArray countByEnumeratingWithState:objects:count:](
         v8,
         "countByEnumeratingWithState:objects:count:",
         &v14,
         v18,
         16);
  if ( v9 )
  {
    v10 = v9;
    v11 = *(_QWORD *)v15;
    while ( 2 )
    {
      for ( i = 0; i != v10; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v15 != v11 )
          objc_enumerationMutation(v8);
        if ( !(unsigned int)objc_msgSend(*(id *)(*((_QWORD *)&v14 + 1) + 8LL * (_QWORD)i), "isAvailable") )
        {
          v7 = 0;
          goto LABEL_27;
        }
      }
      v10 = -[NSArray countByEnumeratingWithState:objects:count:](
              v8,
              "countByEnumeratingWithState:objects:count:",
              &v14,
              v18,
              16);
      if ( v10 )
        continue;
      break;
    }
  }
  v7 = 1;
LABEL_27:
  objc_release(v8);
  return v7;
}
