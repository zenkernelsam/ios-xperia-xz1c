// -[DLWServerFragment parseFragment:] @ 0x10005e320
void __cdecl -[DLWServerFragment parseFragment:](DLWServerFragment *self, SEL a2, id a3)
{
  NSScanner *v4; // x20
  __CFString *v5; // x21
  const __CFString *v6; // x2
  NSCharacterSet *v7; // x22
  unsigned int v8; // w23
  id v9; // [xsp+18h] [xbp-58h] BYREF
  unsigned int v10; // [xsp+24h] [xbp-4Ch] BYREF
  __int64 v11; // [xsp+28h] [xbp-48h] BYREF
  __int64 v12; // [xsp+30h] [xbp-40h] BYREF
  int v13; // [xsp+38h] [xbp-38h] BYREF
  int v14; // [xsp+3Ch] [xbp-34h] BYREF

  v4 = objc_retainAutoreleasedReturnValue(+[NSScanner scannerWithString:](&OBJC_CLASS___NSScanner, "scannerWithString:", a3));
  v14 = 1;
  v13 = 0;
  v11 = 0;
  v12 = 0;
  v10 = 1;
  if ( !-[NSScanner scanInt:](v4, "scanInt:", &v14)
    || !-[NSScanner scanString:intoString:](v4, "scanString:intoString:", CFSTR(","), 0) )
  {
    v14 = 1;
    -[NSScanner setScanLocation:](v4, "setScanLocation:", 0);
  }
  if ( -[NSScanner scanInt:](v4, "scanInt:", &v13)
    && -[NSScanner scanString:intoString:](v4, "scanString:intoString:", CFSTR("-"), 0)
    && -[NSScanner scanInt:](v4, "scanInt:", (char *)&v12 + 4)
    && -[NSScanner scanString:intoString:](v4, "scanString:intoString:", CFSTR(","), 0)
    && -[NSScanner scanInt:](v4, "scanInt:", &v12)
    && -[NSScanner scanString:intoString:](v4, "scanString:intoString:", CFSTR("-"), 0)
    && -[NSScanner scanInt:](v4, "scanInt:", (char *)&v11 + 4) )
  {
    v5 = 0;
    if ( -[NSScanner scanString:intoString:](v4, "scanString:intoString:", CFSTR(","), 0) )
    {
      if ( -[NSScanner scanInt:](v4, "scanInt:", &v11)
        && -[NSScanner scanString:intoString:](v4, "scanString:intoString:", CFSTR("-"), 0)
        && -[NSScanner scanInt:](v4, "scanInt:", &v10) )
      {
        v5 = objc_retainAutoreleasedReturnValue(
               +[NSString stringWithFormat:](
                 &OBJC_CLASS___NSString,
                 "stringWithFormat:",
                 CFSTR("%d-%d"),
                 (unsigned int)v11,
                 v10));
      }
      else
      {
        v7 = objc_retainAutoreleasedReturnValue(+[NSCharacterSet alphanumericCharacterSet](&OBJC_CLASS___NSCharacterSet, "alphanumericCharacterSet"));
        v9 = 0;
        v8 = -[NSScanner scanCharactersFromSet:intoString:](v4, "scanCharactersFromSet:intoString:", v7, &v9);
        v5 = (__CFString *)objc_retain(v9);
        objc_release(v7);
        if ( v8 && ((unsigned int)-[__CFString isEqualToString:](v5, "isEqualToString:", CFSTR("tlshello")) & 1) == 0 )
        {
          objc_release(v5);
          v5 = CFSTR("tlshello");
        }
      }
    }
  }
  else
  {
    v5 = 0;
    v14 = 0;
    v13 = 40;
    HIDWORD(v11) = 50;
    v12 = 0x3C0000001ELL;
  }
  -[DLWServerFragment setEnabled:](self, "setEnabled:", v14 == 1);
  -[DLWServerFragment setLengthMin:](self, "setLengthMin:", (unsigned __int16)v13);
  -[DLWServerFragment setLengthMax:](self, "setLengthMax:", WORD2(v12));
  -[DLWServerFragment setIntervalMin:](self, "setIntervalMin:", (unsigned __int16)v12);
  -[DLWServerFragment setIntervalMax:](self, "setIntervalMax:", WORD2(v11));
  -[DLWServerFragment setPacketsStart:](self, "setPacketsStart:", (unsigned __int16)v11);
  -[DLWServerFragment setPacketsEnd:](self, "setPacketsEnd:", (unsigned __int16)v10);
  if ( v5 )
    v6 = v5;
  else
    v6 = CFSTR("tlshello");
  -[DLWServerFragment setPackets:](self, "setPackets:", v6);
  objc_release(v4);
  objc_release(v5);
}
