// -[DLWScriptHTTPMessage toBodyArray] @ 0x1001ae610
id __cdecl -[DLWScriptHTTPMessage toBodyArray](DLWScriptHTTPMessage *self, SEL a2)
{
  NSData *v3; // x21
  NSMutableArray *v4; // x20
  NSData *v5; // x22
  unsigned __int8 *v6; // x21
  NSData *v7; // x22
  NSUInteger v8; // x23
  unsigned __int64 v9; // x24
  NSNumber *v10; // x22
  NSData *v11; // x22
  NSUInteger v12; // x23

  v3 = objc_retainAutoreleasedReturnValue(-[DLWScriptHTTPMessage data](self, "data"));
  v4 = objc_retainAutoreleasedReturnValue(
         +[NSMutableArray arrayWithCapacity:](
           &OBJC_CLASS___NSMutableArray,
           "arrayWithCapacity:",
           -[NSData length](v3, "length")));
  objc_release(v3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptHTTPMessage data](self, "data"));
  v6 = -[NSData bytes](objc_retainAutorelease(v5), "bytes");
  objc_release(v5);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWScriptHTTPMessage data](self, "data"));
  v8 = -[NSData length](v7, "length");
  objc_release(v7);
  if ( v8 )
  {
    v9 = 0;
    do
    {
      v10 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedChar:](&OBJC_CLASS___NSNumber, "numberWithUnsignedChar:", v6[v9]));
      -[NSMutableArray addObject:](v4, "addObject:", v10);
      objc_release(v10);
      ++v9;
      v11 = objc_retainAutoreleasedReturnValue(-[DLWScriptHTTPMessage data](self, "data"));
      v12 = -[NSData length](v11, "length");
      objc_release(v11);
    }
    while ( v9 < v12 );
  }
  return objc_autoreleaseReturnValue(v4);
}
