// -[DLWSnellBackend v6Mode] @ 0x1000e9920 size=0xf4
int __cdecl -[DLWSnellBackend v6Mode](DLWSnellBackend *self, SEL a2)
{
  DLWServer *v2; // x20
  NSString *v3; // x21
  __CFString *v4; // x0
  __CFString *v5; // x22
  __CFString *v6; // x19
  int v7; // w20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v3 = objc_retainAutoreleasedReturnValue(-[DLWServer mode](v2, "mode"));
  v4 = objc_retainAutoreleasedReturnValue(-[NSString lowercaseString](v3, "lowercaseString"));
  v5 = v4;
  if ( !v4 )
    v4 = &stru_100735290;
  v6 = objc_retain(v4);
  objc_release(v5);
  objc_release(v3);
  objc_release(v2);
  if ( ((unsigned int)-[__CFString isEqualToString:](v6, "isEqualToString:", CFSTR("unshaped")) & 1) != 0 )
  {
    v7 = 1;
  }
  else if ( ((unsigned int)-[__CFString isEqualToString:](v6, "isEqualToString:", CFSTR("unsafe-raw")) & 1) != 0 )
  {
    v7 = 2;
  }
  else
  {
    v7 = 2;
    if ( ((unsigned int)-[__CFString isEqualToString:](v6, "isEqualToString:", CFSTR("unsafe_raw")) & 1) == 0 )
    {
      if ( (unsigned int)-[__CFString isEqualToString:](v6, "isEqualToString:", CFSTR("raw")) )
        v7 = 2;
      else
        v7 = 0;
    }
  }
  objc_release(v6);
  return v7;
}