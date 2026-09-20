// -[DLWAmneziaWGSettings initWithDictionary:] @ 0x1000c1ef4
DLWAmneziaWGSettings *__cdecl -[DLWAmneziaWGSettings initWithDictionary:](DLWAmneziaWGSettings *self, SEL a2, id a3)
{
  id v4; // x19
  __int64 v5; // x1
  DLWAmneziaWGSettings *v6; // x20
  void *v7; // x21
  DLWAmneziaWGSettings *v8; // x22
  id v9; // x21
  NSDictionary *v10; // x0
  NSDictionary *values; // x8
  void **v13; // [xsp+0h] [xbp-60h] BYREF
  __int64 v14; // [xsp+8h] [xbp-58h]
  __int64 (__fastcall *v15)(int, id); // [xsp+10h] [xbp-50h]
  void *v16; // [xsp+18h] [xbp-48h]
  id v17; // [xsp+20h] [xbp-40h]
  id v18; // [xsp+28h] [xbp-38h]
  objc_super v19; // [xsp+30h] [xbp-30h] BYREF

  v4 = objc_retain(a3);
  v19.receiver = self;
  v19.super_class = (Class)&OBJC_CLASS___DLWAmneziaWGSettings;
  v6 = -[DLWAmneziaWGSettings init](&v19, "init");
  if ( v6 )
  {
    v7 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableDictionary, v5);
    v13 = _NSConcreteStackBlock;
    v14 = 3254779904LL;
    v15 = sub_1000C1FF0;
    v16 = &unk_100718EE0;
    v8 = objc_retain(v6);
    v17 = v8;
    v18 = v7;
    v9 = objc_retain(v7);
    objc_msgSend(v4, "enumerateKeysAndObjectsUsingBlock:", &v13);
    v10 = (NSDictionary *)objc_msgSend(v9, "copy", v13, v14, v15, v16);
    values = v8->_values;
    v8->_values = v10;
    objc_release(values);
    objc_release(v18);
    objc_release(v17);
    objc_release(v9);
  }
  objc_release(v4);
  return v6;
}
