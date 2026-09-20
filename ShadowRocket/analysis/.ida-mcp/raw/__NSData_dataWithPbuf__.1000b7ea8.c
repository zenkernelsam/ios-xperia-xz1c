// +[NSData dataWithPbuf:] @ 0x1000b7ea8
NSData *__cdecl +[NSData dataWithPbuf:](id a1, SEL a2, pbuf *a3)
{
  size_t var2; // x20
  void *v5; // x21
  id v7; // x0
  void *var1; // x2
  __int64 var3; // x3
  _QWORD v10[5]; // [xsp+8h] [xbp-48h] BYREF

  if ( a3->var0 )
  {
    var2 = a3->var2;
    v5 = malloc(var2);
    pbuf_copy_partial(a3, v5, var2, 0);
    return objc_autoreleaseReturnValue(
             objc_retainAutoreleasedReturnValue(
               +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
                 &OBJC_CLASS___NSData,
                 "dataWithBytesNoCopy:length:freeWhenDone:",
                 v5,
                 a3->var2,
                 1)));
  }
  else
  {
    pbuf_ref(a3, a2);
    v7 = objc_alloc((Class)&OBJC_CLASS___NSData);
    var1 = a3->var1;
    var3 = a3->var3;
    v10[0] = _NSConcreteStackBlock;
    v10[1] = 3221225472LL;
    v10[2] = sub_1000B7F78;
    v10[3] = &unk_10071A9D0;
    v10[4] = a3;
    return (NSData *)objc_autoreleaseReturnValue(objc_msgSend(v7, "initWithBytesNoCopy:length:deallocator:", var1, var3, v10));
  }
}
