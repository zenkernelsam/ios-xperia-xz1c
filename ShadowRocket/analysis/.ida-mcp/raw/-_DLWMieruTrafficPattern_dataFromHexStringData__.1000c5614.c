// -[DLWMieruTrafficPattern dataFromHexStringData:] @ 0x1000c5614
id __cdecl -[DLWMieruTrafficPattern dataFromHexStringData:](DLWMieruTrafficPattern *self, SEL a2, id a3)
{
  id v4; // x19
  void *v5; // x20
  NSMutableData *v6; // x22
  unsigned __int64 v7; // x23
  void *v8; // x24
  unsigned __int64 v9; // x23
  void *v10; // x26
  unsigned int v11; // w25
  unsigned int v12; // w0
  NSMutableData *v13; // x24
  char v15; // [xsp+Fh] [xbp-41h] BYREF

  v4 = objc_retain(a3);
  v5 = objc_msgSend(objc_alloc((Class)&OBJC_CLASS___NSString), "initWithData:encoding:", v4, 4);
  if ( !objc_msgSend(v5, "length") || ((unsigned int)objc_msgSend(v5, "length") & 1) != 0 )
  {
    v13 = 0;
  }
  else
  {
    v6 = objc_retainAutoreleasedReturnValue(
           +[NSMutableData dataWithCapacity:](
             &OBJC_CLASS___NSMutableData,
             "dataWithCapacity:",
             (unsigned __int64)objc_msgSend(v5, "length") >> 1));
    if ( objc_msgSend(v5, "length") )
    {
      v7 = 0;
      while ( 1 )
      {
        v8 = objc_msgSend(v5, "characterAtIndex:", v7);
        v9 = v7 + 1;
        v10 = objc_msgSend(v5, "characterAtIndex:", v9);
        v11 = -[DLWMieruTrafficPattern hexNibbleValue:](self, "hexNibbleValue:", v8);
        v12 = -[DLWMieruTrafficPattern hexNibbleValue:](self, "hexNibbleValue:", v10);
        v13 = 0;
        if ( (v11 & 0x80000000) != 0 || (v12 & 0x80000000) != 0 )
          break;
        v15 = v12 | (16 * v11);
        -[NSMutableData appendBytes:length:](v6, "appendBytes:length:", &v15, 1);
        v7 = v9 + 1;
        if ( v7 >= (unsigned __int64)objc_msgSend(v5, "length") )
          goto LABEL_8;
      }
    }
    else
    {
LABEL_8:
      v13 = objc_retain(v6);
    }
    objc_release(v6);
  }
  objc_release(v5);
  objc_release(v4);
  return objc_autoreleaseReturnValue(v13);
}
