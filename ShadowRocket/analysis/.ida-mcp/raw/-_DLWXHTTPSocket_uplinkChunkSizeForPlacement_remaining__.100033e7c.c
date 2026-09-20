// -[DLWXHTTPSocket uplinkChunkSizeForPlacement:remaining:] @ 0x100033e7c
unsigned int __cdecl -[DLWXHTTPSocket uplinkChunkSizeForPlacement:remaining:](
        DLWXHTTPSocket *self,
        SEL a2,
        id a3,
        unsigned __int64 a4)
{
  id v6; // x20
  DLWXHTTPConfig *v7; // x23
  DLWXHTTPRangeConfig *v8; // x24
  uint32_t v9; // w22
  DLWXHTTPConfig *v10; // x21
  DLWXHTTPRangeConfig *v11; // x23
  unsigned __int64 v12; // x8

  v6 = objc_retain(a3);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
  v8 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig uplinkChunkSize](v7, "uplinkChunkSize"));
  v9 = -[DLWXHTTPRangeConfig rand](v8, "rand");
  objc_release(v8);
  objc_release(v7);
  if ( !v9 )
  {
    if ( (unsigned int)objc_msgSend(v6, "isEqualToString:", CFSTR("cookie")) )
    {
      v9 = arc4random_uniform(0x401u) + 2048;
    }
    else if ( (unsigned int)objc_msgSend(v6, "isEqualToString:", CFSTR("header")) )
    {
      v9 = arc4random_uniform(0x3E9u) + 3000;
    }
    else
    {
      v10 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
      v11 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig scMaxEachPostBytes](v10, "scMaxEachPostBytes"));
      v9 = -[DLWXHTTPRangeConfig rand](v11, "rand");
      objc_release(v11);
      objc_release(v10);
    }
  }
  if ( v9 <= 0x40 )
    v12 = 64;
  else
    v12 = v9;
  if ( v12 < a4 )
    LODWORD(a4) = v12;
  objc_release(v6);
  return a4;
}
