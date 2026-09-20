// -[DLWHostRecord initWithValue:flag:] @ 0x100018854
DLWHostRecord *__cdecl -[DLWHostRecord initWithValue:flag:](DLWHostRecord *self, SEL a2, id a3, unsigned __int8 a4)
{
  int v4; // w19
  id v6; // x20
  DLWHostRecord *v7; // x0
  DLWHostRecord *v8; // x21
  DLWHostRecord *v9; // x0
  __int64 v10; // x2
  void *v11; // x0
  __int64 v12; // x2
  void *v13; // x22
  NSArray *v15; // x0
  NSArray *items; // x8
  NSArray *v17; // x0
  DLWHostRecord *v18; // x0
  __int64 v19; // x2
  _BYTE v20[16]; // [xsp+4h] [xbp-5Ch] BYREF
  _BYTE v21[4]; // [xsp+14h] [xbp-4Ch] BYREF
  objc_super v22; // [xsp+18h] [xbp-48h] BYREF
  id v23; // [xsp+28h] [xbp-38h] BYREF
  id v24; // [xsp+30h] [xbp-30h] BYREF

  v4 = a4;
  v6 = objc_retain(a3);
  v22.receiver = self;
  v22.super_class = (Class)&OBJC_CLASS___DLWHostRecord;
  v7 = -[DLWHostRecord init](&v22, "init");
  v8 = v7;
  if ( !v7 )
    goto LABEL_11;
  -[DLWHostRecord setValue:](v7, "setValue:", v6);
  if ( !(unsigned int)objc_msgSend(v6, "hasPrefix:", CFSTR("server:")) )
  {
    if ( (unsigned int)objc_msgSend(v6, "hasPrefix:", CFSTR("script:")) )
    {
      v9 = v8;
      v10 = 3;
      goto LABEL_6;
    }
    if ( (unsigned int)objc_msgSend(v6, "hasPrefix:", CFSTR("@")) )
    {
      -[DLWHostRecord setType:](v8, "setType:", 2);
      v11 = v6;
      v12 = 1;
      goto LABEL_7;
    }
    if ( (unsigned int)objc_msgSend(v6, "containsString:", CFSTR(",")) )
    {
      -[DLWHostRecord parseItems](v8, "parseItems");
      goto LABEL_8;
    }
    if ( inet_pton(2, (const char *)objc_msgSend(objc_retainAutorelease(v6), "UTF8String"), v21) == 1 )
    {
      v24 = v6;
      v15 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", &v24, 1));
      items = v8->_items;
      v8->_items = v15;
    }
    else
    {
      if ( inet_pton(30, (const char *)objc_msgSend(objc_retainAutorelease(v6), "UTF8String"), v20) != 1 )
      {
        v18 = v8;
        v19 = 1;
        goto LABEL_22;
      }
      v23 = v6;
      v17 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", &v23, 1));
      items = v8->_items6;
      v8->_items6 = v17;
    }
    objc_release(items);
    v18 = v8;
    v19 = 0;
LABEL_22:
    -[DLWHostRecord setType:](v18, "setType:", v19);
    goto LABEL_8;
  }
  v9 = v8;
  v10 = 2;
LABEL_6:
  -[DLWHostRecord setType:](v9, "setType:", v10);
  v11 = v6;
  v12 = 7;
LABEL_7:
  v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "substringFromIndex:", v12));
  -[DLWHostRecord setValue:](v8, "setValue:", v13);
  objc_release(v13);
LABEL_8:
  if ( v4 == 32 || v4 == 16 )
    -[DLWHostRecord setType:](v8, "setType:", (unsigned int)-[DLWHostRecord type](v8, "type") | v4);
LABEL_11:
  objc_release(v6);
  return v8;
}
