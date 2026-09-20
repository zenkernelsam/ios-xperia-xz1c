// -[DLWHTTP2FrameCodec frameFromNghttp2Frame:] @ 0x1000ecc38
id __cdecl -[DLWHTTP2FrameCodec frameFromNghttp2Frame:](
        DLWHTTP2FrameCodec *self,
        SEL a2,
        const $E9916A51CF0681E14BB08491987E406C *a3)
{
  DLWHTTP2Frame *v5; // x19
  NSNumber *v6; // x20
  void *v7; // x0
  void *v8; // x21
  void *v9; // x23
  NSArray *v10; // x23
  id v11; // x22
  void *v12; // x23
  unsigned int v13; // w24
  void *v14; // x24
  NSNumber *v15; // x23

  v5 = objc_retainAutoreleasedReturnValue(
         +[DLWHTTP2Frame frameWithType:streamId:](
           &OBJC_CLASS___DLWHTTP2Frame,
           "frameWithType:streamId:",
           a3->var0.var2,
           (unsigned int)a3->var0.var1));
  -[DLWHTTP2Frame setFlags:](v5, "setFlags:", a3->var0.var3);
  if ( a3->var0.var2 == 1 )
  {
    if ( a3->var2.var5 == 3 )
      -[DLWHTTP2Frame setIsTrailer:](v5, "setIsTrailer:", 1);
    v6 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", (unsigned int)a3->var0.var1));
    v7 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](self->_pendingHeaders, "objectForKeyedSubscript:", v6));
    v8 = v7;
    if ( v7 )
    {
      v9 = objc_msgSend(v7, "copy");
      -[DLWHTTP2Frame setHeaders:](v5, "setHeaders:", v9);
      objc_release(v9);
      -[NSMutableDictionary removeObjectForKey:](self->_pendingHeaders, "removeObjectForKey:", v6);
    }
    v10 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2Frame headers](v5, "headers"));
    v11 = objc_retainAutoreleasedReturnValue(-[NSArray firstObject](v10, "firstObject"));
    objc_release(v10);
    if ( v11 )
    {
      v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "name"));
      v13 = (unsigned int)objc_msgSend(v12, "isEqualToString:", CFSTR(":status"));
      objc_release(v12);
      if ( v13 )
      {
        v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "value"));
        v15 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", objc_msgSend(v14, "intValue")));
        -[DLWHTTP2Frame setStatusCode:](v5, "setStatusCode:", v15);
        objc_release(v15);
        objc_release(v14);
      }
    }
    objc_release(v11);
    objc_release(v8);
    objc_release(v6);
  }
  return objc_autoreleaseReturnValue(v5);
}
