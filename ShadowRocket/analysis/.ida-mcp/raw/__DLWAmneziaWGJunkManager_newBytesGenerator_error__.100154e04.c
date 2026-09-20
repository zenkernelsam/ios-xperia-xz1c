// +[DLWAmneziaWGJunkManager newBytesGenerator:error:] @ 0x100154e04
id __cdecl +[DLWAmneziaWGJunkManager newBytesGenerator:error:](id a1, SEL a2, id a3, id *a4)
{
  int v4; // w20
  id v5; // x19
  int v6; // w3
  int v7; // w4
  int v8; // w5
  int v9; // w6
  int v10; // w7
  void *v11; // x20
  void *v12; // x21
  NSMutableData *v13; // x21
  unsigned __int64 v14; // x22
  void *v15; // x23
  NSScanner *v16; // x24
  DLWBytesGenerator *v17; // x22
  char v19; // [xsp+Bh] [xbp-45h] BYREF
  int v20; // [xsp+Ch] [xbp-44h] BYREF

  v4 = (int)a4;
  v5 = objc_retain(a3);
  if ( ((unsigned int)objc_msgSend(v5, "hasPrefix:", CFSTR("0x")) & 1) != 0
    || ((unsigned int)objc_msgSend(v5, "hasPrefix:", CFSTR("0X")) & 1) != 0 )
  {
    v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "substringFromIndex:", 2));
    if ( ((unsigned int)objc_msgSend(v11, "length") & 1) != 0 )
    {
      v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(CFSTR("0"), "stringByAppendingString:", v11));
      objc_release(v11);
      v11 = v12;
    }
    v13 = objc_retainAutoreleasedReturnValue(
            +[NSMutableData dataWithCapacity:](
              &OBJC_CLASS___NSMutableData,
              "dataWithCapacity:",
              (unsigned __int64)objc_msgSend(v11, "length") >> 1));
    if ( objc_msgSend(v11, "length") )
    {
      v14 = 0;
      do
      {
        v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "substringWithRange:", v14, 2));
        v16 = objc_retainAutoreleasedReturnValue(+[NSScanner scannerWithString:](&OBJC_CLASS___NSScanner, "scannerWithString:", v15));
        -[NSScanner scanHexInt:](v16, "scanHexInt:", &v20);
        objc_release(v16);
        v19 = v20;
        -[NSMutableData appendBytes:length:](v13, "appendBytes:length:", &v19, 1);
        objc_release(v15);
        v14 += 2LL;
      }
      while ( v14 < (unsigned __int64)objc_msgSend(v11, "length") );
    }
    v17 = objc_alloc_init(&OBJC_CLASS___DLWBytesGenerator);
    -[DLWBytesGenerator setValue:](v17, "setValue:", v13);
    objc_release(v13);
    objc_release(v11);
  }
  else
  {
    sub_100153C48(v4, 30, CFSTR("not correct hex: %@"), v6, v7, v8, v9, v10, (char)v5);
    v17 = 0;
  }
  objc_release(v5);
  return v17;
}
