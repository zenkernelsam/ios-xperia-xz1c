// -[DLWHostRecord parseIPItems:flags:] @ 0x100019134
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWHostRecord parseIPItems:flags:](DLWHostRecord *self, SEL a2, id a3, unsigned __int8 a4)
{
  __int64 v4; // x19
  id v6; // x23
  NSMutableArray *v7; // x21
  NSMutableArray *v8; // x22
  id v9; // x23
  void *v10; // x0
  void *v11; // x24
  __int64 v12; // x26
  void *i; // x27
  void *v14; // x25
  id v15; // x0
  int v16; // w8
  NSMutableArray *v17; // x0
  int v18; // w8
  NSArray *v19; // x0
  NSArray *items; // x8
  NSArray *v21; // x0
  NSArray *items6; // x8
  __int128 v23; // [xsp+0h] [xbp-130h] BYREF
  __int128 v24; // [xsp+10h] [xbp-120h]
  __int128 v25; // [xsp+20h] [xbp-110h]
  __int128 v26; // [xsp+30h] [xbp-100h]
  _BYTE v27[16]; // [xsp+44h] [xbp-ECh] BYREF
  _BYTE v28[4]; // [xsp+54h] [xbp-DCh] BYREF
  _BYTE v29[128]; // [xsp+58h] [xbp-D8h] BYREF

  v4 = a4;
  v6 = objc_retain(a3);
  v7 = objc_retainAutoreleasedReturnValue(+[NSMutableArray arrayWithCapacity:](&OBJC_CLASS___NSMutableArray, "arrayWithCapacity:", 1));
  v8 = objc_retainAutoreleasedReturnValue(+[NSMutableArray arrayWithCapacity:](&OBJC_CLASS___NSMutableArray, "arrayWithCapacity:", 1));
  v23 = 0u;
  v24 = 0u;
  v25 = 0u;
  v26 = 0u;
  v9 = objc_retain(v6);
  v10 = objc_msgSend(v9, "countByEnumeratingWithState:objects:count:", &v23, v29, 16);
  if ( v10 )
  {
    v11 = v10;
    v12 = *(_QWORD *)v24;
    do
    {
      for ( i = 0; i != v11; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v24 != v12 )
          objc_enumerationMutation(v9);
        v14 = *(void **)(*((_QWORD *)&v23 + 1) + 8LL * (_QWORD)i);
        v15 = objc_retainAutorelease(v14);
        v16 = inet_pton(2, (const char *)objc_msgSend(v15, "UTF8String", (_QWORD)v23), v28);
        v17 = v8;
        if ( v16 != 1 )
        {
          v18 = inet_pton(30, (const char *)objc_msgSend(objc_retainAutorelease(v14), "UTF8String"), v27);
          v17 = v7;
          if ( v18 != 1 )
            continue;
        }
        -[NSMutableArray addObject:](v17, "addObject:", v14);
      }
      v11 = objc_msgSend(v9, "countByEnumeratingWithState:objects:count:", &v23, v29, 16);
    }
    while ( v11 );
  }
  objc_release(v9);
  if ( -[NSMutableArray count](v8, "count") )
  {
    v19 = (NSArray *)-[NSMutableArray copy](v8, "copy");
    items = self->_items;
    self->_items = v19;
    objc_release(items);
    -[DLWHostRecord setType:](self, "setType:", v4);
  }
  if ( -[NSMutableArray count](v7, "count", (_QWORD)v23) )
  {
    v21 = (NSArray *)-[NSMutableArray copy](v7, "copy");
    items6 = self->_items6;
    self->_items6 = v21;
    objc_release(items6);
    -[DLWHostRecord setType:](self, "setType:", v4);
  }
  if ( !self->_items && !self->_items6 && !-[DLWHostRecord isPtr](self, "isPtr") )
    -[DLWHostRecord setType:](self, "setType:", (unsigned int)v4 | 4);
  objc_release(v8);
  objc_release(v7);
  objc_release(v9);
}
