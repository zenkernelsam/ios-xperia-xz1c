// -[DLWQuicSocket bindSocket:toInterface:error:] @ 0x1000400a0
bool __cdecl -[DLWQuicSocket bindSocket:toInterface:error:](
        DLWQuicSocket *self,
        SEL a2,
        int a3,
        unsigned int a4,
        id *a5)
{
  int v8; // w1
  int v9; // w2
  const __CFString *v11; // x21
  socklen_t v12; // [xsp+0h] [xbp-40h] BYREF
  unsigned int v13; // [xsp+4h] [xbp-3Ch] BYREF
  sockaddr v14; // [xsp+8h] [xbp-38h] BYREF

  v13 = a4;
  if ( !a4 )
    return 1;
  v12 = 16;
  if ( getsockname(a3, &v14, &v12) == -1 )
  {
    if ( a5 )
    {
      v11 = CFSTR("Error in getsockname() function");
LABEL_15:
      *a5 = objc_autorelease(objc_retainAutoreleasedReturnValue(-[DLWQuicSocket errorWithErrno:reason:](self, "errorWithErrno:reason:", (unsigned int)*__error(), v11)));
    }
  }
  else
  {
    if ( v14.sa_family == 30 )
      v8 = 41;
    else
      v8 = 0;
    if ( v14.sa_family == 30 )
      v9 = 125;
    else
      v9 = 25;
    if ( setsockopt(a3, v8, v9, &v13, 4u) != -1 )
      return 1;
    if ( a5 )
    {
      v11 = CFSTR("Error in bind() function");
      goto LABEL_15;
    }
  }
  return 0;
}
