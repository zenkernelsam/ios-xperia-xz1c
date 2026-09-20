// -[DLWTailscaleSocket resolvedExitNodeStableID] @ 0x100139ce4
id __cdecl -[DLWTailscaleSocket resolvedExitNodeStableID](DLWTailscaleSocket *self, SEL a2)
{
  NSString *v3; // x20
  NSUInteger v4; // x21
  NSString *netmap; // x0
  NSString *v6; // x20
  NSString *v7; // x22
  const char *v8; // x21
  __int64 v9; // x27
  char *v10; // x22
  __int64 v11; // x28
  char *v12; // x0
  char *v13; // x24
  NSString *v14; // x25
  int v15; // w24

  if ( !self->_tc )
    goto LABEL_18;
  v3 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket exitNode](self, "exitNode"));
  v4 = -[NSString length](v3, "length");
  objc_release(v3);
  if ( !v4 )
    goto LABEL_18;
  netmap = (NSString *)tailscale_client_get_netmap(self->_tc);
  if ( !netmap )
    return objc_autoreleaseReturnValue(netmap);
  v6 = netmap;
  v7 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket exitNode](self, "exitNode"));
  v8 = -[NSString UTF8String](objc_retainAutorelease(v7), "UTF8String");
  objc_release(v7);
  if ( !v8 || *((int *)v6 + 15726) < 1 )
  {
LABEL_18:
    netmap = 0;
    return objc_autoreleaseReturnValue(netmap);
  }
  v9 = 0;
  v10 = (char *)(v6 + 76);
  v11 = -608LL - (_QWORD)v6;
  while ( strcmp(v10 - 160, v8) && strcmp(v10, v8) )
  {
    v12 = strchr(v10, 46);
    if ( v12 )
      v13 = &v12[v11];
    else
      v13 = (char *)strlen(v10);
    v14 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket exitNode](self, "exitNode"));
    if ( v13 == (char *)-[NSString length](v14, "length") )
    {
      v15 = strncmp(v10, v8, (size_t)v13);
      objc_release(v14);
      if ( !v15 )
        break;
    }
    else
    {
      objc_release(v14);
    }
    netmap = 0;
    ++v9;
    v10 += 976;
    v11 -= 976;
    if ( v9 >= *((int *)v6 + 15726) )
      return objc_autoreleaseReturnValue(netmap);
  }
  netmap = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", v10 - 160));
  return objc_autoreleaseReturnValue(netmap);
}
