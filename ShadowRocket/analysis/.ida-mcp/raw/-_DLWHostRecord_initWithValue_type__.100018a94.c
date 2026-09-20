// -[DLWHostRecord initWithValue:type:] @ 0x100018a94
// local variable allocation has failed, the output may be wrong!
DLWHostRecord *__cdecl -[DLWHostRecord initWithValue:type:](DLWHostRecord *self, SEL a2, id a3, unsigned __int8 a4)
{
  __int64 v4; // x21
  id v6; // x19
  DLWHostRecord *v7; // x0
  DLWHostRecord *v8; // x20
  NSArray *v9; // x0
  NSArray *items; // x8
  NSArray *v11; // x0
  _BYTE v13[16]; // [xsp+4h] [xbp-5Ch] BYREF
  _BYTE v14[4]; // [xsp+14h] [xbp-4Ch] BYREF
  objc_super v15; // [xsp+18h] [xbp-48h] BYREF
  id v16; // [xsp+28h] [xbp-38h] BYREF
  id v17; // [xsp+30h] [xbp-30h] BYREF

  v4 = a4;
  v6 = objc_retain(a3);
  v15.receiver = self;
  v15.super_class = (Class)&OBJC_CLASS___DLWHostRecord;
  v7 = -[DLWHostRecord init](&v15, "init");
  v8 = v7;
  if ( !v7 )
    goto LABEL_12;
  -[DLWHostRecord setValue:](v7, "setValue:", v6);
  -[DLWHostRecord setType:](v8, "setType:", v4);
  if ( (v4 & 0xFFFFFFCF) == 1 )
  {
    if ( !(unsigned int)objc_msgSend(v6, "containsString:", CFSTR(",")) )
      goto LABEL_12;
    goto LABEL_8;
  }
  if ( (v4 & 0xFFFFFFCF) != 0 )
    goto LABEL_12;
  if ( (unsigned int)objc_msgSend(v6, "containsString:", CFSTR(",")) )
  {
LABEL_8:
    -[DLWHostRecord parseItems](v8, "parseItems");
    goto LABEL_12;
  }
  if ( inet_pton(2, (const char *)objc_msgSend(objc_retainAutorelease(v6), "UTF8String"), v14) == 1 )
  {
    v17 = v6;
    v9 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", &v17, 1));
    items = v8->_items;
    v8->_items = v9;
LABEL_11:
    objc_release(items);
    goto LABEL_12;
  }
  if ( inet_pton(30, (const char *)objc_msgSend(objc_retainAutorelease(v6), "UTF8String"), v13) == 1 )
  {
    v16 = v6;
    v11 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", &v16, 1));
    items = v8->_items6;
    v8->_items6 = v11;
    goto LABEL_11;
  }
LABEL_12:
  objc_release(v6);
  return v8;
}
